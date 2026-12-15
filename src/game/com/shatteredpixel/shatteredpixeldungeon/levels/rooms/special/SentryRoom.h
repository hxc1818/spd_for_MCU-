// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SentryRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/SentryRoom.java (363 lines)
//
// WHAT THIS IS: the sentry room. A walled room with an animated Sentry NPC on
// a pedestal opposite the door, a row of statues across the middle, a safe
// treasure path, and a chest with a prize. The Sentry charges up while the
// hero stands in its line on EMPTY_SP floor and zaps for depth-scaled damage.
//
// PORTED:
//   * the size overrides (7) and the whole paint layout (all four door
//     sides, the centre re-draw do/while, statue rows, danger distance,
//     pedestals, the Sentry construction and the chest);
//   * canConnect(Point) with its "no door in the exact centre" checks;
//   * the nested Sentry: constructor (spriteClass + IMMOVABLE), act()'s
//     charge/zap state machine (hero-gated), onZapComplete()'s hit/damage
//     flow, attackSkill/defenseSkill/damage/add/reset/interact, and the
//     bundle round-trip of the two delays and the room.
//
// REPRESENTATION DECISIONS
//   * Sentry extends NPC (itself a Mob). `room` is Ref<standard::EmptyRoom>;
//     Java's `new EmptyRoom()` exists in this tree (generated standard rooms).
//   * Sentry's private Java fields are PUBLIC here: the outer class has no
//     access to a nested class's private members in C++ (Java's outer class
//     does), and the unit test reads them (compare Sheep::lifespan).
//   * canConnect(Point) is a C++ SHADOW, not an override: Room::canConnect is
//     non-virtual in the frozen base. Direct calls on a SentryRoom dispatch
//     here, exactly like Java's virtual dispatch.
//   * The bundle restore keeps Java's "missing key -> null" by checking
//     contains() first; the port's Bundle::get aborts on a missing key.
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp):
//   * Bestiary (hero-gated like NPC::act), Char::throwItems (a sentry has no
//     items, so Java's loop body is empty), SentrySprite/CharSprite charge/
//     zap/idle, Badges/Dungeon.fail/GLog in the hero-kill tail, and
//     MimicTooth-style trinket lookups are not involved here.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {

namespace standard {
class EmptyRoom;
}  // namespace standard

namespace special {

class SentryRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"SentryRoom";

	SentryRoom() = default;
	~SentryRoom() override = default;

	// Java: @Override public int minWidth() (:52-53) / minHeight() (:54)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:56-164)
	void paint(Level& level) override;

	// Java: @Override public boolean canConnect(Point p) (:209-222).
	// C++ SHADOW of the non-virtual Room::canConnect (see the header note).
	bool canConnect(const spd::game::com::watabou::utils::Point& p) const;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for SentryRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Java: public static class Sentry extends NPC (:224-361)
	class Sentry : public actors::mobs::npcs::NPC {
	public:
		// Java's instance initializer (:226-230).
		Sentry();
		~Sentry() override = default;

		// Java: private float initialChargeDelay; (:232) / private float
		// curChargeDelay; (:233). Public here, see the header note.
		float initialChargeDelay = 0.0f;
		float curChargeDelay = 0.0f;

		// Java: private EmptyRoom room; (:235). Public here, see the header.
		spd::Ref<standard::EmptyRoom> room;

		// Java: @Override protected boolean act() (:237-288)
		bool act() override;

		// Java: public void onZapComplete() (:290-301)
		void onZapComplete();

		// Java: @Override public CharSprite sprite() (:303-310)
		actors::sprites::CharSprite* sprite() override;

		// Java: @Override public int attackSkill(Char target) (:312-315)
		int32_t attackSkill(Char* target) override;

		// Java: @Override public int defenseSkill( Char enemy ) (:317-320)
		int32_t defenseSkill(Char* enemy) override;

		// Java: @Override public void damage( int dmg, Object src ) (:322-325)
		void damage(int32_t dmg, const Char::DamageSource& src) override;

		// Java: @Override public boolean add( Buff buff ) (:327-330)
		bool add(const spd::Ref<actors::buffs::Buff>& buff) override;

		// Java: @Override public boolean reset() (:332-335)
		bool reset() override;

		// Java: @Override public boolean interact(Char c) (:337-340)
		bool interact(Char* c) override;

		// Java: @Override public void storeInBundle(Bundle bundle) (:346-352)
		void storeInBundle(spd::Bundle& bundle) const override;
		// Java: @Override public void restoreFromBundle(Bundle bundle)
		// (:354-360)
		void restoreFromBundle(spd::Bundle& bundle) override;

		const char* javaClassName() const override;
	};
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
