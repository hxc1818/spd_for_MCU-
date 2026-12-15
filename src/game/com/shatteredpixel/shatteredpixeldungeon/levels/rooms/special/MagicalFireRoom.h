// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.MagicalFireRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   special/MagicalFireRoom.java (289 lines)
//
// WHAT THIS IS: the eternal-fire vault. A line of EternalFire splits the room
// between the entrance and the prize area; the prizes (one may be a honeypot)
// are dropped behind it and a Potion of Frost is added to the spawn list. The
// nested EternalFire blob spreads fire, is doused by water/frost/blizzard and
// makes its cells impassable.
//
// PORTED
//   * minWidth()/minHeight() = 7 (:52-54);
//   * paint() (:56-114): both fills, the REGULAR door, the fire line in both
//     orientations with its Blob.seed per cell, the behind-fire fill, the
//     honeypot draw, the prize placement retries and the frost potion;
//   * prize() (:116-130);
//   * canPlaceGrass() (:132-135) and canPlaceCharacter() (:137-154), the latter
//     with the fire-volume/adjacent checks over PathFinder.NEIGHBOURS4;
//   * the nested EternalFire (:156-287): evolve(), seed(), clear(),
//     fullyClear(), use(), tileDesc(), onBuildFlagMaps() and
//     onUpdateCellFlags(), registered as
//     "...MagicalFireRoom$EternalFire".
//
// REPRESENTATION DECISIONS
//   * Java's `getClass()` in isImmune(getClass()) is the blob's class name;
//     the port passes Char::DamageSource(javaClassName()), the established
//     -fno-rtti form (Fire.cpp does the same).
//   * Cross-blob casts (Freezing/Blizzard/Fire) are checked: the port asks
//     isInstanceOf() and refuses with ClassCastException, then shares the
//     object with static_pointer_cast (no RTTI).
//   * `GameScene.add(Blob.seed(...))` keeps the seed (a real level.blobs
//     update) and leaves the scene addition as a TODO: GameScene has no add().
//   * `emitter.pour(ElmoParticle.FACTORY, 0.02f)` is a TODO: BlobEmitter and
//     ElmoParticle are unported. Blob::use still stores the emitter.
//
// UNPORTED DEPENDENCIES: GameScene.add, ElmoParticle/BlobEmitter (visuals),
// Level::drop (loud stub), Generator selections naming unported classes, and
// the registry stub for EternalFire until central integration regenerates the
// class registry.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace levels {
namespace rooms {
namespace special {

class MagicalFireRoom : public SpecialRoom {
public:
	// Dotted Java name, shared with the save registry and the painters'
	// -fno-rtti instanceof checks.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
		"MagicalFireRoom";

	// Java: public static class EternalFire extends Blob (:156-287).
	class EternalFire : public actors::blobs::Blob {
	public:
		EternalFire() = default;
		~EternalFire() override = default;

		// Java: @Override public void seed(Level level, int cell, int amount)
		// (:242-245)
		void seed(Level& level, int32_t cell, int32_t amount) override;
		// Java: @Override public void clear(int cell) (:247-252)
		void clear(int32_t cell) override;
		// Java: @Override public void fullyClear() (:254-258)
		void fullyClear() override;
		// Java: @Override public void use( BlobEmitter emitter ) (:260-264)
		void use(effects::BlobEmitter* emitter) override;
		// Java: @Override public String tileDesc() (:266-269)
		spd::String tileDesc() override;
		// Java: @Override public void onBuildFlagMaps( Level l ) (:271-278)
		void onBuildFlagMaps(Level& l) override;
		// Java: @Override public void onUpdateCellFlags(Level l, int cell)
		// (:280-286)
		void onUpdateCellFlags(Level& l, int32_t cell) override;

		// -fno-rtti seams (see Blob.h).
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;

	protected:
		// Java: @Override protected void evolve() (:158-239)
		void evolve() override;
	};

	MagicalFireRoom() = default;
	~MagicalFireRoom() override = default;

	// Java: @Override public int minWidth() { return 7; } (:52-53)
	int minWidth() const override;
	// Java: public int minHeight() { return 7; } (:54)
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:56-114)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceGrass(Point p) (:132-135)
	bool canPlaceGrass(
		const spd::game::com::watabou::utils::Point& p) const override;
	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:137-154)
	bool canPlaceCharacter(
		const spd::game::com::watabou::utils::Point& p,
		Level& l) const override;

	// -fno-rtti type test: true for MagicalFireRoom, SpecialRoom and Room.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private static Item prize( Level level ) (:116-130)
	static spd::Ref<items::Item> prize(Level& level);
};

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
