// Shared fixtures for the Mob suite (tests/mobs/*.cpp).
//
// Header-only: spd_tests globs only test_*.cpp, so every helper must live in a
// header. All classes carry a test-only prefix and live in the real game
// namespaces (the port's convention, see tests/actors/test_char.cpp).
#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace testmobs {

// The concrete Mob every test drives. Exposes the Java-protected surface the
// way a Java test subclass would, and can record movement steps instead of
// calling the real Char::move (which needs the whole level/trap world).
class MobTestMob
	: public spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
	      mobs::Mob {
public:
	static constexpr const char* JAVA_NAME = "com.testmobs.MobTestMob";

	const char* javaClassName() const override { return JAVA_NAME; }

	// When true, move(int,bool) records the step and sets pos directly;
	// otherwise the real Mob::move runs (which walks Char::move and
	// Level::occupyCell -- fine on plain floor).
	bool recordMoves = false;
	std::vector<int32_t> moves;

	void move(int step, bool travelling) override {
		if (recordMoves) {
			moves.push_back(step);
			pos = step;
		} else {
			Mob::move(step, travelling);
		}
	}

	// Java-protected members a Java test subclass could reach.
	using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor::
		postpone;
	using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char::
		spend;
	using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char::
		spendConstant;

	// The path Mob.getCloser() keeps between calls (Char::path, protected).
	std::vector<int32_t> pathContents() const {
		std::vector<int32_t> out;
		for (int32_t cell : path) out.push_back(cell);
		return out;
	}
};

// A hero stand-in for Dungeon::heroChar(). Not named after the real Hero on
// purpose: tests exercise the Char-level hero reads only.
class TestHero
	: public spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
	      Char {
public:
	static constexpr const char* JAVA_NAME = "com.testmobs.TestHero";

	const char* javaClassName() const override { return JAVA_NAME; }
	bool act() override { return false; }

	bool surpriseAttack = true;
	bool canSurpriseAttack() override { return surpriseAttack; }
};

// A stand-in for any other char: configurable stealth and surprise attack.
class TestEnemy
	: public spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
	      Char {
public:
	static constexpr const char* JAVA_NAME = "com.testmobs.TestEnemy";

	const char* javaClassName() const override { return JAVA_NAME; }
	bool act() override { return false; }

	float stealthValue = 0.0f;
	bool surpriseAttack = true;

	float stealth() override { return stealthValue; }
	bool canSurpriseAttack() override { return surpriseAttack; }
};

namespace bufftest {

// A buff whose -fno-rtti identity is exactly `name`, so Char::buff(name) and
// Buff::isInstanceOf(name) answer like the real (unported) Java class would.
class NamedBuff
	: public spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
	      buffs::Buff {
public:
	explicit NamedBuff(const char* n) : name(n) {}

	const char* name;
	const char* javaClassName() const override { return name; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, name) == 0 || Buff::isInstanceOf(n);
	}
};

// Adds Java's per-instance `public int object` field (Charm/Dread/Terror...).
class ObjectBuff : public NamedBuff {
public:
	explicit ObjectBuff(const char* n) : NamedBuff(n) {}

	int32_t object = 0;
	int32_t buffObject() const override { return object; }
};

}  // namespace bufftest

// The one live hero pointer the provider below returns (tests set it).
inline TestHero*& heroSlot() {
	static TestHero* hero = nullptr;
	return hero;
}

inline spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char*
heroProvider() {
	return heroSlot();
}

}  // namespace testmobs
