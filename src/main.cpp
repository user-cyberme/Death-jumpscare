#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <filesystem>
#include <random>

using namespace geode::prelude;
namespace fs = std::filesystem;

// Priority: 1) path chosen in settings, 2) file in the mod's config folder,
// 3) file bundled in the mod's resources folder.
static std::optional<fs::path> resolveFile(char const* settingKey, char const* fileName) {
	auto mod = Mod::get();

	auto chosen = mod->getSettingValue<fs::path>(settingKey);
	if (!chosen.empty() && fs::exists(chosen)) return chosen;

	auto inConfig = mod->getConfigDir() / fileName;
	if (fs::exists(inConfig)) return inConfig;

	auto bundled = mod->getResourcesDir() / fileName;
	if (fs::exists(bundled)) return bundled;

	return std::nullopt;
}

static bool rollChance() {
	static std::mt19937 rng{std::random_device{}()};
	int chance = static_cast<int>(Mod::get()->getSettingValue<int64_t>("chance"));
	return std::uniform_int_distribution<int>(1, 100)(rng) <= chance;
}

static void showJumpscare() {
	auto scene = CCDirector::get()->getRunningScene();
	if (!scene) return;

	float duration = static_cast<float>(Mod::get()->getSettingValue<double>("duration"));
	float volume = static_cast<float>(Mod::get()->getSettingValue<double>("volume"));

	// Sound
	if (auto sound = resolveFile("jumpscare-sound", "jumpscare.mp3")) {
		FMODAudioEngine::sharedEngine()->playEffect(sound->string(), 1.f, 0.f, volume);
	}

	// Image
	auto image = resolveFile("jumpscare-image", "jumpscare.png");
	if (!image) return;

	auto sprite = CCSprite::create(image->string().c_str());
	if (!sprite) return;

	auto win = CCDirector::get()->getWinSize();
	auto size = sprite->getContentSize();
	float fill = std::max(win.width / size.width, win.height / size.height);

	sprite->setPosition(win / 2);
	sprite->setScale(fill * 0.7f);
	sprite->setZOrder(100000);

	sprite->runAction(CCSequence::create(
		CCSpawn::create(
			CCEaseBackOut::create(CCScaleTo::create(0.12f, fill)),
			nullptr
		),
		CCDelayTime::create(duration),
		CCFadeOut::create(0.15f),
		CCRemoveSelf::create(),
		nullptr
	));

	scene->addChild(sprite);
}

class $modify(JumpscarePlayLayer, PlayLayer) {
	void destroyPlayer(PlayerObject* player, GameObject* object) {
		// Ignore the anti-cheat spike and deaths that already happened.
		if (object == m_anticheatSpike || player->m_isDead) {
			PlayLayer::destroyPlayer(player, object);
			return;
		}

		PlayLayer::destroyPlayer(player, object);

		// Only fire if the player actually died (e.g. noclip mods skip this).
		if (player->m_isDead && rollChance()) {
			showJumpscare();
		}
	}
};
