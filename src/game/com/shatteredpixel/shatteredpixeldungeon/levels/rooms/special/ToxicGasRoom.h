// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ToxicGasRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/ToxicGasRoom.java (178 lines)
//
// WHAT THIS IS: the toxic gas room. A walled empty room with a central statue,
// pre-seeded ToxicGas on every empty cell ("as if gas has been spreading for a
// while"), a ring of ToxicVent traps each seeding a ToxicGasSeed blob, a
// skeleton with double gold far from the entrance and two chests with gold or
// a Trinket Catalyst, plus a Potion of Purity spawned elsewhere.
//
// PORTED: the size overrides, the full paint layout, the gas seeding, the trap
// loop, the eight-candidate gold placement and furthest-position search, the
// two chests, the potion spawn and the door type; canPlaceCharacter's gas test
// and canPlaceTrap's refusal; and both nested classes:
//   * ToxicGasSeed.evolve() -- the whole field-diffusion body;
//   * ToxicVent -- its initializer (black grill, hidden, inactive), desc() and
//     the empty activate().
//
// REPRESENTATION DECISIONS
//   * Level::setTrap(Trap, int) is not ported at this commit, so its Java body
//     is reproduced from Level's public members in setTrapAt().
//   * Java's `goldPositions.remove((Integer) furthestPos)` removes by VALUE;
//     the port's ArrayList<int> remove(int) is index-based (Java's Integer
//     overload is disabled for integral T), so the value removal is done by
//     indexOf + remove(index).
//   * ToxicGasSeed and ToxicVent are nested C++ classes with their own exact
//     JVM binary names and registrations.
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp): GameScene.add(Blob)'s
// sprite half (the level's blob map is already updated by Blob.seed), Notes
// landmarks in WellID-style blobs are not used here, Level::drop() is a loud
// stub (Item/Heap), and TrinketCatalyst is resolved by Java name through the
// registry.
#pragma once

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

class ToxicGasRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"ToxicGasRoom";

	ToxicGasRoom() = default;
	~ToxicGasRoom() override = default;

	// Java: @Override public int minWidth() (:44-45) / minHeight() (:46)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:48-111)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:113-120)
	bool canPlaceCharacter(
		const spd::game::com::watabou::utils::Point& p,
		Level& l) const override;
	// Java: @Override public boolean canPlaceTrap(Point p) (:122-125)
	bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for ToxicGasRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Java: public static class ToxicGasSeed extends Blob (:127-155)
	class ToxicGasSeed : public actors::blobs::Blob {
	public:
		ToxicGasSeed() = default;
		~ToxicGasSeed() override = default;

		const char* javaClassName() const override;

	protected:
		// Java: @Override protected void evolve() (:129-153)
		void evolve() override;
	};

	// Java: public static class ToxicVent extends Trap (:157-177)
	class ToxicVent : public traps::Trap {
	public:
		// Java's instance initializer (:159-165).
		ToxicVent();
		~ToxicVent() override = default;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

		// Java: @Override public String desc() (:167-170)
		spd::String desc() override;
		// Java: @Override public void activate() (:172-175) -- does nothing;
		// this trap is decoration and is always deactivated.
		void activate() override;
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
