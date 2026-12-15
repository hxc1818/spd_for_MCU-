// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.RitualSiteRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/RitualSiteRoom.java (193 lines)
//
// WHAT THIS IS: the Wandmaker's ritual site. A StandardRoom at least 10x10
// that walls off a row of cages along the top, alternates REGION_DECO and
// CUSTOM_DECO tables, drops the ritual marker in the centre, and places four
// CeremonialCandles around CeremonialCandle.ritualPos.
//
// PORTED:
//   * minWidth()/minHeight() max(super, 10);
//   * paint()'s door normalisation, the validTopRowCells bookkeeping (with
//     Java's unchecked 10-entry indexing reported as
//     ArrayIndexOutOfBoundsException), the cage row loop with its two-table
//     choice and exact Random draws, the spare-cage retry loop (Java's
//     post-decrement condition), the RitualMarker visual, the 3x3
//     CUSTOM_DECO_EMPTY fill, the four candles and ritualPos;
//   * canPlaceItem()/canPlaceCharacter()'s ritualPos distance >= 2 test;
//   * canConnect(Point)'s blocked wall cells;
//   * RitualMarker (5x5, border-image rule, name/desc, and its
//     restoreFromBundle pre-v4.0 save migration) and Table (1x2, name/desc).
//
// SHADOW NOTE: Room::canConnect(Point) is non-virtual in the ported Room
// (Room.h), so the override above is a C++ SHADOW, exactly like
// RotHeart::beckon (documented there). Called through RitualSiteRoom it is
// the Java override; called through Room& it is not.
//
// GUARDED: RitualMarker/Table create() need Assets textures and the noosa
// tilemap layer; the classes are ported and registered, but their inherited
// create() refuses while `texture` is null.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

class RitualSiteRoom : public standard::StandardRoom {
public:
	RitualSiteRoom();
	~RitualSiteRoom() override = default;

	// Java: @Override public int minWidth() (:42-45) / minHeight() (:47-50)
	int minWidth() const override;
	int minHeight() const override;

	// Java: public void paint(Level level) (:52-132)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l) (:134-137)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:139-142)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Java: @Override public boolean canConnect(Point p) (:144-151).
	// C++ SHADOW of the non-virtual Room::canConnect(Point).
	bool canConnect(const spd::game::com::watabou::utils::Point& p) const;

	const char* javaClassName() const override;

	// Java: public static class RitualMarker extends CustomTilemap
	// (:153-198)
	class RitualMarker : public tiles::CustomTilemap {
	public:
		RitualMarker();

		void restoreFromBundle(spd::Bundle& bundle) override;

		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x,
		                                                     int y);
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;
		const char* javaClassName() const override;
	};

	// Java: public static class Table extends CustomTilemap (:200-228)
	class Table : public tiles::CustomTilemap {
	public:
		Table();

		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;
		const char* javaClassName() const override;
	};
};

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
