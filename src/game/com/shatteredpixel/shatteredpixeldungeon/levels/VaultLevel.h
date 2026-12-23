// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   VaultLevel.java (710 lines)
//
// WHAT THIS IS: the dwarven vault, a CityLevel built from a fixed room script:
// one entrance, nine size-weighted VaultRooms, a token room, a simple enemy
// treasure room, seven tiered treasure rooms and the final room. It also owns
// the vault's loot generators (equipment and consumables), its mob rotation
// and its seal/unseal behaviour.
//
// PORTED
//   * initRooms() (:148-171) -- the whole room script, including the
//     VaultRoom.setupChances()/createRoom() loop, the treasure rotation and
//     the final room;
//   * builder() = GridBuilder (:184-187);
//   * painter() = CityPainter with setWater(0.15f, 12), setGrass(0.30f, 3)
//     and setTraps(nTraps(), ...) (:189-198). The anonymous
//     hiddenDoorChance() override cannot be represented: RegularPainter::
//     hiddenDoorChance is non-virtual in the C++ base;
//   * nTraps() = 0 (:200-203);
//   * activateTransition() = false -- walking onto a transition does nothing,
//     the crystal is required (:205-209);
//   * levelExplorePercent() (:173-182) -- the 1.25x per-seen-tile formula,
//     with Java's Math.min and its NaN behaviour when nothing is discoverable;
//   * seal()/unseal() (:649-677) -- seal() only sets `locked`, unseal() calls
//     the base then unlocks every VaultFinalRoom;
//   * createMobs() = empty -- mob creation is left to the rooms (:575-578);
//   * rollForChampion() = no-op (:565-568);
//   * addRespawner() = null (:602-604);
//   * build() (:130-146): the loot preamble (4x createEquipment(0), Dart,
//     5x createConsumabe(0), 3x Generator food) in Java's draw order;
//   * createItems() (:606-647): itemsToSpawn placement, the darkness torches
//     and the entrance-adjacent healing potion;
//   * the loot API: setupEquipment() (:220-234), setupEquipmentAtTier()
//     (:241-379), createEquipment() (:381-426), setupConsumables() (:431-483)
//     and createConsumabe() (:485-491);
//   * occupyCell() (:580-600): super, the Imp quest transition (beforeTransition,
//     InterlevelScene curTransition/mode, the scene switch) and the
//     VaultFinalRoom.processHeroStep() branch.
//
// OVERRIDE STATUS: seal()/unseal() (Level virtual since Wave 68) and
// occupyCell()/addRespawner() (virtual since Wave 69) are real overrides, so a
// call through Level& reaches them. createMob()/rollForChampion() are still
// C++ shadows: Level declares those non-virtual, so only direct calls on a
// VaultLevel see them (the same documented limitation as VaultRoom::sizeFactor
// hiding StandardRoom's).
//
// GUARDED (unported dependency, no silent skip)
//   * none left in this class. createMob() (:547-563) runs the T1/T2/T3
//     rotation in Java's draw order; unseal()'s music fade (:666-676) is wired
//     inline (there is no render thread in the port).
//
// RNG NOTE: Java's Collections.shuffle(List) uses an unseeded java.util.Random
// (not the game's generator, so Java itself is not reproducible there). The
// port pins the game's seeded Random instead, the Mob.cpp policy.
#pragma once

#include <array>
#include <set>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CityLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class VaultLevel : public CityLevel {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel";

	VaultLevel() = default;
	~VaultLevel() override = default;

	// Registry identity.
	const char* javaClassName() const override;

	// Java: @Override public void playLevelMusic() (:125-128)
	void playLevelMusic() override;

	// Java: @Override protected boolean build() (:130-146). PARTIAL.
	bool build() override;

	// Java: @Override public float levelExplorePercent(int depth)
	// (:173-182). Fully ported.
	float levelExplorePercent(int depth) override;

	// Java: @Override public boolean activateTransition(Hero,
	// LevelTransition) (:205-209) -- always false.
	bool activateTransition(
		spd::Ref<actors::hero::Hero> hero,
		spd::Ref<features::LevelTransition> transition) override;

	// Java: @Override protected void createMobs() (:575-578) -- empty.
	void createMobs() override;

	// Java: @Override protected void createItems() (:606-647). GUARDED.
	void createItems() override;

	// --- overrides of Level hooks ------------------------------------------
	// Java: @Override public void seal() (:649-656)
	void seal() override;
	// Java: @Override public void unseal() (:658-677)
	void unseal() override;
	// Java: @Override public void occupyCell(Char ch) (:580-600)
	void occupyCell(actors::Char& ch) override;
	// Java: @Override public Actor addRespawner() (:602-604) -- null.
	spd::Ref<actors::Actor> addRespawner() override;
	// Java: @Override public Mob createMob() (:547-563). PORTED: the class
	// rotation is kept by name and instantiated through the registry.
	// C++ SHADOW: Level::createMob is non-virtual.
	spd::Ref<actors::mobs::Mob> createMob();
	// Java: @Override public void rollForChampion(Mob m) (:565-568) -- no-op.
	// C++ SHADOW: Level::rollForChampion is non-virtual.
	void rollForChampion(spd::Ref<actors::mobs::Mob> m);

	// --- loot API, declared for the treasure rooms ---------------------------
	// Java: public void setupEquipment() (:220-234)
	void setupEquipment();
	// Java: public void setupEquipmentAtTier(int lootTier) (:241-379)
	void setupEquipmentAtTier(int lootTier);
	// Java: public Item createEquipment(int lootTier) (:381-426)
	spd::Ref<items::Item> createEquipment(int lootTier);
	// Java: public Item createConsumabe(int tier) (:485-491)
	spd::Ref<items::Item> createConsumabe(int tier);
	// Java: public Item findT2SolveItem() (:515-526)
	spd::Ref<items::Item> findT2SolveItem();
	// Java: public Item findT3SolveItem() (:498-508)
	spd::Ref<items::Item> findT3SolveItem();

	// Java: public static class VaultFlameTrap extends Trap (:679-708).
	// Decorative, always-inactive trap; setupTrap() seeds the
	// VaultFlameTraps blob and places the revealed trap.
	class VaultFlameTrap : public traps::Trap {
	public:
		// Java's instance initializer (:681-687).
		VaultFlameTrap();
		~VaultFlameTrap() override = default;

		// Java: @Override public void activate() (:690-692): does nothing.
		void activate() override;

		// Java: @Override public String desc() (:695-697).
		spd::String desc() override;

		// Java: public static void setupTrap(Level level, int cell,
		//         int initialCD, int afterTriggerCD, int triggers) (:699-706).
		static void setupTrap(Level& level, int cell, int initialCD,
		                      int afterTriggerCD, int triggers);

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

private:
	// Java (:545): private ArrayList<Class<?extends Mob>> mobsToSpawn = ...
	// The port keeps the dotted class names; VaultElemental is abstract and is
	// resolved through VaultElemental::random() at creation time, as in Java.
	std::vector<const char*> mobsToSpawn;

	// --- loot state (Java :211-218, :239, :429; levelgen-only, not bundled) --
	// Java: Item[][] equipmentLoot = new Item[4][];
	std::array<std::vector<spd::Ref<items::Item>>, 4> equipmentLoot;
	// Java: int higherTierIdx = 0; int lowerTierIdx = 0;
	int higherTierIdx = 0;
	int lowerTierIdx = 0;
	// Java: private HashSet<Class<? extends Item>> generatedClasses.
	// The port keeps each class's dotted Java name (no RTTI).
	std::set<std::string> generatedClasses;
	// Java: ArrayList<ArrayList<Item>> consumableLoot = new ArrayList<>();
	// Java's outer list starts empty and setupConsumables() fills four inner
	// lists; the fixed array is the same after that first call.
	std::array<std::vector<spd::Ref<items::Item>>, 4> consumableLoot;

	// Java: private void setupConsumables() (:431-483)
	void setupConsumables();

protected:
	// Java: @Override protected ArrayList<Room> initRooms() (:148-171)
	RoomList initRooms() override;

	// Java: @Override protected Builder builder() (:184-187)
	spd::Ref<builders::Builder> builder() override;

	// Java: @Override protected Painter painter() (:189-198)
	spd::Ref<painters::Painter> painter() override;

	// Java: @Override protected int nTraps() (:200-203) -- 0.
	int nTraps() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
