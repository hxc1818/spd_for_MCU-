// Shared fixtures for tests/buffs/*.cpp: a concrete Char, a concrete Level,
// and the buff doubles used to exercise name-based detach/immunity gates.
//
// Header-only and local to this suite directory (allowed by
// tools/check_includes.py). Nothing here is registered in the class registry:
// the doubles never appear in a save.
#pragma once

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {

// The production Char, with only the abstract act()/javaClassName() filled.
class BuffTestChar : public Char {
public:
    bool act() override { return false; }
    const char* javaClassName() const override {
        return "com.spdtest.BuffTestChar";
    }

    void addResistance(const char* name) { resistances.add(spd::String(name)); }
    void addImmunity(const char* name) { immunities.add(spd::String(name)); }
};

namespace buffs {

// Exact production names the gates query. Each double answers isInstanceOf for
// its real name (and its own test name), exactly like a ported subclass chain.
constexpr const char* kBurningName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
constexpr const char* kParalysisName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
constexpr const char* kFrostName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
constexpr const char* kChampionEnemyName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";

class BurningLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kBurningName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kBurningName) == 0 || Buff::isInstanceOf(n);
    }
};

class ParalysisLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kParalysisName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kParalysisName) == 0 || Buff::isInstanceOf(n);
    }
};

class FrostLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kFrostName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kFrostName) == 0 || Buff::isInstanceOf(n);
    }
};

class ChampionEnemyLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kChampionEnemyName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kChampionEnemyName) == 0 ||
               Buff::isInstanceOf(n);
    }
};

}  // namespace buffs

}  // namespace actors

namespace levels {

// The smallest concrete Level: a 5x5 map with default flags.
class BuffTestLevel : public Level {
public:
    const char* javaClassName() const override {
        return "com.spdtest.BuffTestLevel";
    }

protected:
    bool build() override {
        setSize(5, 5);
        return true;
    }
    void createMobs() override {}
    void createItems() override {}
};

}  // namespace levels

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
