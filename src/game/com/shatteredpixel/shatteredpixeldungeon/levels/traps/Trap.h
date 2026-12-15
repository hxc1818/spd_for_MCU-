// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   Trap.java (158 lines): the colour/shape constants, the public fields, the
//   set/reveal/hide/trigger/disarm lifecycle, the abstract activate(),
//   scalingDepth(), the name/desc text lookup, the save keys (pos, visible,
//   active) and the nested HazardAssistTracker FlavourBuff.
//
// REPRESENTATION DECISIONS
//   * Java's fluent `Trap set/reveal/hide(...)` return `this`; the port returns
//     Trap& (the Item& idiom).
//   * activate() is Java-abstract and stays PURE VIRTUAL. Trap is therefore
//     abstract exactly like Java, and the class registry has no entry for it
//     (the generator only registers concrete Bundlables). The one concrete
//     Bundlable in Trap.java is the nested HazardAssistTracker, and Trap.cpp
//     registers THAT under its JVM binary name.
//   * Messages.get(this, ...) needs the runtime class. With -fno-rtti the
//     object supplies its binary name through messageClass(), the same
//     MessageClass chain Buff.h uses. Concrete traps override it.
//   * Java's `public int color/shape/pos` and the boolean fields keep their
//     names and Java defaults.
//
// GUARDS FOR UNPORTED DEPENDENCIES
//   * trigger(): Sample/Assets.Sounds.TRAP is audio only -- a documented no-op.
//   * trigger(): Bestiary is unported. Its two calls update the hero's
//     journal, so with no hero there is no journal and they are skipped (the
//     hero-gated policy Mob::destroy documents); with a hero present the
//     update is real state and refuses loudly instead of vanishing.
//   * A null Dungeon.level is Java's NPE, raised as spd::throwJavaException.
//   * GameScene::updateMap() IS ported and is called for real by
//     reveal()/hide().
#pragma once

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// -fno-rtti stand-in for Java's Class object in Messages.get: only the binary
// name and the superclass link are needed (messages/Messages.h).
namespace messages {
struct MessageClass;
}  // namespace messages

namespace levels {
namespace traps {

class Trap : public spd::Bundlable {
public:
	// Java: trap colors (:38-46).
	static constexpr int RED = 0;
	static constexpr int ORANGE = 1;
	static constexpr int YELLOW = 2;
	static constexpr int GREEN = 3;
	static constexpr int TEAL = 4;
	static constexpr int VIOLET = 5;
	static constexpr int WHITE = 6;
	static constexpr int GREY = 7;
	static constexpr int BLACK = 8;

	// Java: trap shapes (:49-55).
	static constexpr int DOTS = 0;
	static constexpr int WAVES = 1;
	static constexpr int GRILL = 2;
	static constexpr int STARS = 3;
	static constexpr int DIAMOND = 4;
	static constexpr int CROSSHAIR = 5;
	static constexpr int LARGE_DOT = 6;

	// Java (:57-71).
	int color = 0;
	int shape = 0;

	int pos = 0;
	bool reclaimed = false;  // if this trap was spawned by reclaim trap

	bool visible = false;
	bool active = true;
	bool disarmedByActivation = true;

	bool canBeHidden = true;
	bool canBeSearched = true;

	// whether this trap should avoid being placed in enclosed areas like
	// hallways
	bool avoidsClosedSpaces = false;

	Trap() = default;
	~Trap() override = default;

	// Java (:73-92).
	virtual Trap& set(int pos);
	virtual Trap& reveal();
	virtual Trap& hide();

	// Java (:94-107): trigger() then the abstract activate().
	virtual void trigger();
	virtual void activate() = 0;

	// Java (:109-112).
	virtual void disarm();

	// Java (:114-119): depth the trap should use for its power. Protected,
	// like Java.
	virtual int scalingDepth();

	// Java (:121-132).
	virtual spd::String name();
	virtual spd::String desc();

	// Java (:138-152). The keys are exactly "pos", "visible", "active".
	void restoreFromBundle(spd::Bundle& bundle) override;
	void storeInBundle(spd::Bundle& bundle) const override;

	// -fno-rtti replacements for getClass()/instanceof (Buff.h idiom).
	const char* javaClassName() const override;
	virtual bool isInstanceOf(const char* javaClassName) const;
	virtual const messages::MessageClass* messageClass() const;

	// Java (:154-157): the buff that tracks hazards recently affecting a
	// character. It is a concrete Bundlable, so it is what the registry can
	// construct from this file.
	class HazardAssistTracker : public actors::buffs::FlavourBuff {
	public:
		static constexpr float DURATION = 50.0f;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
