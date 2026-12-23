// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   RegularLevel.java (927 lines)
//
// WHAT THIS IS: the level-generation pipeline above the room/builder/painter
// layer -- initRooms() (entrance + exit + standard + shop + special + secret),
// build() (shuffle, retry until the builder succeeds, paint), the mob/item
// creation passes, and the room-based respawn/drop-cell helpers.
//
// OWNERSHIP
//   Java's ArrayList<Room> is the owning room list. Rooms are identity objects
//   linked by the graph, so the port owns them as Ref<Room> (RoomList) and
//   hands raw Room* to the painter, which never outlives the list. The painter
//   shuffles that list (Java does), so the order is copied back afterwards.
//
// LOUD STUBS
//   * initRooms() wires EntranceRoom, ExitRoom, ShopRoom, SpecialRoom and
//     SecretRoom. The concrete special/secret rooms are not ported yet:
//     SpecialRoom.createRoom() aborts by Java name until a concrete room
//     registers a factory. EntranceRoom.createEntrance() and
//     ExitRoom.createExit() fall back to the base room while their variants
//     are unported.
//   * createMobs() is faithful up to Level.createMob(), which needs MobSpawner
//     and the mob tables (unported; Level::createMob aborts).
//   * createItems() is ported end to end, including lore pages and ebony
//     mimics. The ebony branch goes through a local EbonyMimicSpawn subclass
//     because the port's Mimic::spawnAt(Class, boolean) overload is private
//     (Java declares it public); its body is reproduced exactly.
//   * levelExplorePercent() is fully ported (heap/blob/mob/door/crystal-key
//     room accounting).
#pragma once

#include <cstdint>
#include <vector>

#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/Builder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class RegularLevel : public Level {
public:
	using RoomRef = spd::Ref<rooms::Room>;
	using RoomList = spd::ArrayList<RoomRef>;

	RegularLevel() = default;
	~RegularLevel() override = default;

	// Java: @Override protected boolean build() (:105-123)
	bool build() override;

	// SEAM: `level instanceof RegularLevel` (RockfallTrap.java:65). See
	// Level::asRegularLevel().
	RegularLevel* asRegularLevel() override { return this; }

	// Java: public ArrayList<Room> rooms() (:721-723)
	RoomList rooms() const;

	// Java: @Override public int mobLimit() (:206-218)
	int mobLimit() const override;

	// Java: @Override protected void createMobs() (:220-321)
	void createMobs() override;

	// Java: @Override public int randomRespawnCell(Char ch) (:323-351)
	int randomRespawnCell(actors::Char* ch) override;

	// Java: @Override public int randomDestination(Char ch) (:353-379)
	int randomDestination(actors::Char* ch) override;

	// Java: @Override protected void createItems() (:381-710)
	void createItems() override;

	// Java: @Override public int fallCell(boolean fallIntoPit) (:786-808)
	int fallCell(bool fallIntoPit) override;

	// Java: @Override public float levelExplorePercent(int depth) (:810-903)
	float levelExplorePercent(int depth) override;

	// Java: @Override public void storeInBundle(Bundle) (:905-909)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle) (:911-925)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public Room room(Class<? extends Room> type) (:730-738), reduced to
	// the binary name (no RTTI).
	RoomRef room(const char* javaClassName);
	// Java: public Room room(int pos) (:740-748)
	RoomRef room(int pos);

protected:
	// Java: protected ArrayList<Room> initRooms() (:125-167). Wires the
	// entrance/exit, standard, special and secret rooms; see the header note
	// for the still-unported concrete room families.
	virtual RoomList initRooms();

	// Java: protected int standardRooms(boolean forceMax) (:169-171) -- 0.
	virtual int standardRooms(bool forceMax);
	// Java: protected int specialRooms(boolean forceMax) (:173-175) -- 0.
	virtual int specialRooms(bool forceMax);

	// Java: protected Builder builder() (:177-190). Loop vs FigureEight, with
	// the exact RNG draws.
	virtual spd::Ref<builders::Builder> builder();

	// Java: protected abstract Painter painter() (:192)
	virtual spd::Ref<painters::Painter> painter() = 0;

	// Java: protected int nTraps() (:194-196)
	virtual int nTraps();
	// Java: protected Class<?>[] trapClasses() (:198-200)
	virtual std::vector<const spd::Class*> trapClasses();
	// Java: protected float[] trapChances() (:202-204)
	virtual std::vector<float> trapChances();

	// Java: protected Room randomRoom(Class<? extends Room> type) (:725-728).
	// Shuffles the room list (an RNG draw) then returns the first match.
	RoomRef randomRoom(const char* javaClassName);

	// Java: protected int randomDropCell() (:750-752)
	int randomDropCell();
	// Java: protected int randomDropCell(Class<? extends Room> roomType)
	// (:754-784)
	int randomDropCell(const char* roomTypeName);

	// Java: protected ArrayList<Room> rooms; (:98)
	RoomList rooms_;
	// Java: protected Builder builder; (:100)
	spd::Ref<builders::Builder> builder_;
	// Java: protected Room roomEntrance; protected Room roomExit; (:102-103)
	RoomRef roomEntrance;
	RoomRef roomExit;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
