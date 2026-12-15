// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.WeakFloorRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/WeakFloorRoom.java (129 lines)
//
// WHAT THIS IS: the weak-floor room. A chasm ring around a jagged EMPTY_SP
// clearing carved from the door, with a hidden well on the far edge. The well
// is a CustomTilemap visual (HiddenWell) plus a Blob (WellID) that marks the
// distant-well landmark and keeps the cell visible.
//
// PORTED: the whole paint layout (all four door sides, the per-row
// Random.IntRange draws, the well position draw, the chasm, the custom tile and
// the blob seed), WellID.evolve() and WellID.landmark().
//
// REPRESENTATION DECISIONS
//   * HiddenWell overrides CustomTilemap::create(), but the base method is NOT
//     virtual in this port: it is a C++ SHADOW, exactly like the other
//     non-virtual base methods the port documents. Calls through a
//     CustomTilemap& use the base; direct calls on a HiddenWell use this one.
//   * Messages.get(this, ...) needs the runtime class; with -fno-rtti the
//     object supplies it through messageClass(), the Buff.h/Trap.h idiom.
//   * WellID.landmark() returns the dotted enum constant name because
//     Notes.Landmark is unported (the Statue.cpp convention).
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp):
//   * Assets.Environment.WEAK_FLOOR -- HiddenWell's texture stays null, so
//     CustomTilemap::create() asserts; the Java map() call is kept after it.
//   * Notes.Landmark -- landmark() returns its dotted name instead of the enum.
//   * HiddenWell is a tilemap helper and is NOT registered in the save
//     registry (this wave's rule); WellID IS registered under its exact
//     Outer$Nested name.
#pragma once

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace messages {
struct MessageClass;
}  // namespace messages

namespace levels {
namespace rooms {
namespace special {

class WeakFloorRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"WeakFloorRoom";

	WeakFloorRoom() = default;
	~WeakFloorRoom() override = default;

	// Java: public void paint( Level level ) (:39-77)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
	// -fno-rtti type test: true for WeakFloorRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Java: public static class HiddenWell extends CustomTilemap (:79-103)
	class HiddenWell : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:81-84).
		HiddenWell();
		~HiddenWell() override = default;

		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:87-91). C++ SHADOW: the
		// base method is not virtual in this port (see the header note).
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create();

		// Java: @Override public String name(int tileX, int tileY) (:93-96)
		const char* name(int x, int y) override;
		// Java: @Override public String desc(int tileX, int tileY) (:98-101)
		const char* desc(int x, int y) override;

		const messages::MessageClass* messageClass() const;
	};

	// Java: public static class WellID extends Blob (:106-128)
	class WellID : public actors::blobs::Blob {
	public:
		WellID() = default;
		~WellID() override = default;

		const char* javaClassName() const override;

		// Java: @Override public Notes.Landmark landmark() (:108-112)
		const char* landmark() override;

	protected:
		// Java: @Override protected void evolve() (:114-127)
		void evolve() override;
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
