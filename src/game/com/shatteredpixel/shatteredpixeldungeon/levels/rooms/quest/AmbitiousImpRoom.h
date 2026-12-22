// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.AmbitiousImpRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/AmbitiousImpRoom.java (229 lines)
//
// WHAT THIS IS: the Imp's quest room, a fixed 9x9 SpecialRoom with a decorated
// carpet cross, the Imp NPC off the entrance side, a BRANCH_EXIT transition to
// the next branch and three nested CustomTilemap visuals (QuestEntrance,
// WallBanners, EntranceBarrier).
//
// PORTED:
//   * the 9x9 min/max width/height;
//   * paint()'s WALL_DECO/EMPTY fills, the eight decoration cells around the
//     centre, the Imp placement offset (Random.IntRange(-1,1) along the
//     entrance axis), the entrance drawInside + REGULAR door, the two carpet
//     cross fills, the BRANCH_EXIT LevelTransition and the EXIT cell -- in
//     Java's order;
//   * canPlaceCharacter/canPlaceItem/canPlaceTrap false, canPlaceGrass/
//     canPlaceWater distance >= 5;
//   * the three nested visual classes (constructed, registered, with the
//     level-derived WallBanners data computation preserved for RNG parity).
//
// GUARDED:
//   * `new Imp()` -- Imp is not ported (Wave 32A); it is resolved through the
//     runtime class registry and a missing entry refuses by Java name.
//   * `new Carpet()` -- tiles.custom.Carpet is not ported; the two carpet
//     visuals refuse at their Java lines (after the Imp line, so unreachable
//     until Imp lands).
//   * Every nested visual's create() needs Assets textures / the noosa
//     tilemap layer; the inherited create() refuses while `texture` is null.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

class AmbitiousImpRoom : public special::SpecialRoom {
public:
	AmbitiousImpRoom() = default;
	~AmbitiousImpRoom() override = default;

	// Java: @Override public int maxWidth() (:44-47), minWidth (:48-51),
	// maxHeight (:52-55), minHeight (:56-59)
	int maxWidth() const override;
	int minWidth() const override;
	int maxHeight() const override;
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:50-117)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:119-122)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;
	// Java: @Override public boolean canPlaceItem(Point p, Level l) (:124-127)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;
	// Java: @Override public boolean canPlaceTrap(Point p) (:129-132)
	bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const override;
	// Java: @Override public boolean canPlaceGrass(Point p) (:134-137)
	bool canPlaceGrass(const spd::game::com::watabou::utils::Point& p) const override;
	// Java: @Override public boolean canPlaceWater(Point p) (:139-142)
	bool canPlaceWater(const spd::game::com::watabou::utils::Point& p) const override;

	const char* javaClassName() const override;

	// Java: public static class QuestEntrance extends CustomTilemap (:144-181)
	class QuestEntrance : public tiles::CustomTilemap {
	public:
		QuestEntrance();
		const char* name(int x, int y) override;
		const char* desc(int x, int y) override;
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x,
		                                                     int y);
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create();
		const char* javaClassName() const override;
	};

	// Java: public static class WallBanners extends CustomTilemap (:183-244)
	class WallBanners : public tiles::CustomTilemap {
	public:
		WallBanners();
		// Java keeps the inherited pos overloads next to the override.
		using tiles::CustomTilemap::pos;
		void pos(int cell);
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create();
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x,
		                                                     int y);
		const char* javaClassName() const override;
	};

	// Java: public static class EntranceBarrier extends CustomTilemap
	// (:246-282)
	class EntranceBarrier : public tiles::CustomTilemap {
	public:
		EntranceBarrier();
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x,
		                                                     int y);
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
