// SPD-MCU -- Playable Shell bootstrap, implementation. GameMain.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/GameMain.h"

#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace {

// A tiny hand-built dungeon: a walled 16x12 room with one of each terrain the
// shell needs to show, and no mobs/items (the real generator needs unported
// classes). build() is the only level hook the demo runs; create() would abort
// on the first unported item.
class DemoLevel : public levels::Level {
public:
	bool build() override {
		setSize(16, 12);

		const int w = width();
		const int h = height();
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				const bool border = x == 0 || y == 0 || x == w - 1 || y == h - 1;
				map[static_cast<size_t>(y * w + x)] =
				    border ? levels::Terrain::WALL : levels::Terrain::EMPTY;
			}
		}

		// SPD 4.0.3 has no Terrain::FLOOR: plain floor is Terrain::EMPTY.
		const int centerX = w / 2;
		const int centerY = h / 2;
		map[static_cast<size_t>(1 * w + 1)] = levels::Terrain::ENTRANCE;
		map[static_cast<size_t>((h - 2) * w + (w - 2))] = levels::Terrain::EXIT;
		map[static_cast<size_t>((h - 2) * w + 4)] = levels::Terrain::WATER;
		map[static_cast<size_t>((h / 3) * w + (w / 3))] =
		    levels::Terrain::GRASS;
		map[static_cast<size_t>((centerY + 2) * w + centerX)] =
		    levels::Terrain::DOOR;

		buildFlagMaps();
		return true;
	}

	void createMobs() override {}
	void createItems() override {}

	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.DemoLevel";
	}
};

}  // namespace

void GameMain::wireDefaultScenes() {
	scenes::TitleScene::setPlaySceneFactory(&GameMain::startPlayableDemoScene);
	scenes::GameScene::setFallbackSceneFactory(&scenes::TitleScene::createScene);
}

spd::Ref<watabou::noosa::Scene> GameMain::startPlayableDemoScene() {
	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		auto level = spd::makeRef<DemoLevel>();
		level->build();

		// entrance() is 0 when the demo level has no transition; 0 is a wall,
		// so fall back to the middle of the room.
		int start = level->entrance();
		if (start < 0 || start >= level->length() ||
		    level->invalidHeroPos(start)) {
			start = (level->height() / 2) * level->width() + level->width() / 2;
		}

		auto hero = spd::makeRef<actors::hero::Hero>();
		hero->heroClass = actors::hero::HeroClass::WARRIOR;
		hero->pos = start;

		Dungeon::hero = hero;
		Dungeon::depth = 1;
		Dungeon::level = level;
	}

	return scenes::GameScene::createScene();
}

void GameMain::resetDemoState() {
	Dungeon::hero = nullptr;
	Dungeon::level = nullptr;
	Dungeon::depth = 0;
	scenes::TitleScene::setPlaySceneFactory(nullptr);
	scenes::GameScene::setFallbackSceneFactory(nullptr);
}

int GameMain::runHeadlessFrames(int maxFrames, int w, int h) {
	wireDefaultScenes();

	watabou::noosa::Game game(&scenes::TitleScene::createScene, w, h);
	game.create();

	int rendered = 0;
	while (rendered < maxFrames) {
		game.render();
		++rendered;
		if (game.quitRequested() || game.finished()) {
			break;
		}
	}

	game.destroy();
	return rendered;
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

extern "C" int spd_game_main(int argc, char** argv) {
	using spd::game::com::shatteredpixel::shatteredpixeldungeon::GameMain;

	bool framesSpecified = false;
	int frameCap = 0;
	for (int i = 1; i < argc; ++i) {
		if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
			char* end = nullptr;
			const long parsed = std::strtol(argv[i + 1], &end, 10);
			if (end != argv[i + 1] && parsed > 0 && parsed <= INT_MAX) {
				frameCap = static_cast<int>(parsed);
				framesSpecified = true;
			}
			++i;
		}
	}

	if (hal_init_all(HAL_DISPLAY_W, HAL_DISPLAY_H) != HAL_OK) {
		std::fprintf(stderr, "[spd_game_main] hal_init_all failed\n");
		return 1;
	}

	int maxFrames = 0;
	if (framesSpecified) {
		maxFrames = frameCap;
	} else if (std::strcmp(hal_backend_name(), "stub") == 0) {
		// Headless stub: one frame is enough to prove the shell boots, and
		// guarantees the loop terminates without a display.
		maxFrames = 1;
	} else {
		maxFrames = INT_MAX;  // run until the backend asks to quit
	}

	GameMain::runHeadlessFrames(maxFrames, HAL_DISPLAY_W, HAL_DISPLAY_H);

	hal_shutdown_all();
	GameMain::resetDemoState();
	return 0;
}
