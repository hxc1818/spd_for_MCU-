// Shared fixtures for the Hero suite (tests/hero/*.cpp).
//
// Header-only: spd_tests globs only test_*.cpp, so every helper must live in a
// header. All classes carry a test-only prefix and live in the real game
// namespaces (the port's convention, see tests/actors/test_char.cpp).
#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroAction.h"

namespace testhero {

// The concrete Hero the tests drive. Hero::search() is an unported loud stub,
// and Hero::speed() is a seam whose unported factors are guarded; this double
// answers both the way a headless world does (speed 1, search finds nothing)
// so act() -> actMove() -> getCloser() is exercisable.
class TestHero
	: public spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
	      hero::Hero {
public:
	static constexpr const char* JAVA_NAME = "com.testhero.TestHero";

	const char* javaClassName() const override { return JAVA_NAME; }

	float speedValue = 1.0f;
	bool searchResult = false;
	int searchCalls = 0;

	float speed() override { return speedValue; }
	bool search(bool intentional) override {
		(void)intentional;
		++searchCalls;
		return searchResult;
	}

	// When true, move(int,bool) records the step and sets pos directly,
	// instead of walking Char::move (which needs the whole level world).
	bool recordMoves = false;
	std::vector<int32_t> moves;

	void move(int step, bool travelling) override {
		if (recordMoves) {
			moves.push_back(step);
			pos = step;
		} else {
			Char::move(step, travelling);
		}
	}

	// The path Char::getCloser() keeps between calls (protected in Char).
	std::vector<int32_t> pathContents() const {
		std::vector<int32_t> out;
		for (int32_t cell : path) out.push_back(cell);
		return out;
	}
};

// The one live hero pointer the provider below returns (tests set it).
inline spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero*&
heroSlot() {
	static spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
		Hero* hero = nullptr;
	return hero;
}

inline spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char*
heroProvider() {
	return heroSlot();
}

// Every test starts from a blank world.
inline void resetWorld() {
	spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor::clear();
	spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon::level =
		nullptr;
	spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon::hero =
		nullptr;
	spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon::
		setHeroCharProvider(nullptr);
	heroSlot() = nullptr;
}

inline spd::Ref<TestLevel> makeOpenLevel(int w, int h) {
	auto level = spd::makeRef<TestLevel>();
	makeOpen(*level, w, h);
	spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon::level =
		level;
	return level;
}

}  // namespace testhero
