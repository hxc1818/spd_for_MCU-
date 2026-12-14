// Shared fixtures for the combat suite (tests/combat/*.cpp).
//
// Header-only: spd_tests globs only test_*.cpp, so every helper lives here.
// The classes are test doubles inside the real game namespaces (the port's
// convention, see tests/mobs/MobFixture.h).
#pragma once

#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace testcombat {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace levels = game::levels;
namespace utils = spd::game::com::watabou::utils;

// The smallest concrete Level: a w x h open floor.
class CombatTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.combat.CombatTestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int i = 0; i < w * h; i++) {
			map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A concrete Char with every combat input the golden vectors vary.
class CombatTestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.combat.CombatTestChar";
	}
	bool act() override { return false; }

	int32_t atkSkill = 0;
	int32_t defSkill = 0;
	int32_t dmgRollValue = 1;
	int32_t drBase = 0;
	// The last raw dr roll, so a golden test can check the draw too.
	int32_t lastDrRoll = 0;

	int32_t attackSkill(Char* target) override {
		(void)target;
		return atkSkill;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		return defSkill;
	}
	int32_t damageRoll() override { return dmgRollValue; }
	int32_t drRoll() override {
		// Same two draws as Char::drRoll (NormalIntRange always draws twice),
		// with the configurable upper bound the Java oracle uses.
		lastDrRoll = utils::Random::NormalIntRange(0, drBase);
		return lastDrRoll;
	}
};

// A buff whose -fno-rtti identity is exactly `name`, so Char::buff(name) and
// Buff::isInstanceOf(name) answer like the real (possibly unported) Java class.
class NamedBuff : public actors::buffs::Buff {
public:
	explicit NamedBuff(const char* n) : name(n) {}
	const char* name;
	const char* javaClassName() const override { return name; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, name) == 0 || Buff::isInstanceOf(n);
	}
};

// Resets the world to "no level, no hero, empty scheduler" and seeds the
// random generator exactly like the Java oracle: pushGenerator(seed) stores
// scrambleSeed(seed), the seed java.util.Random receives in GenCombatGolden.
inline void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	utils::Random::resetGenerators();
}

inline void seedRandom(int64_t seed) {
	utils::Random::resetGenerators();
	utils::Random::pushGenerator(seed);
}

// Installs an open 8x8 level as Dungeon.level (Char::attack reads heroFOV).
inline spd::Ref<CombatTestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<CombatTestLevel>();
	level->open(8, 8);
	game::Dungeon::level = level;
	return level;
}

// Float <-> raw bits, the golden file's representation.
inline int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

inline float fromBits(int32_t b) {
	float f;
	std::memcpy(&f, &b, sizeof(f));
	return f;
}

}  // namespace testcombat
