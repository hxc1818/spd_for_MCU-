// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel (SPN v4.0.3).
// See VaultLevel.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/VaultFlameTraps.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultElemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/GridBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CityPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultFinalRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultSimpleEnemyTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultTokensRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultTreasureRoom.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/noosa/audio/Music.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Music;
using rooms::Room;
using rooms::quest::vault::VaultEntranceRoom;
using rooms::quest::vault::VaultFinalRoom;
using rooms::quest::vault::VaultRoom;
using rooms::quest::vault::VaultSimpleEnemyTreasureRoom;
using rooms::quest::vault::VaultTokensRoom;
using rooms::quest::vault::treasure::VaultTreasureRoom;

namespace {

// The registration string must be spelled here (not through a constant):
// tools/gen_class_registry.py recognises registrations by their string
// literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel", VaultLevel);

// VaultFlameTrap.setupTrap() names the blob only through the registry, so this
// thunk keeps VaultFlameTraps.cpp (and its registration) in the link.
spd::Ref<actors::blobs::VaultFlameTraps> (*volatile const kLinkVaultFlameTraps)() =
	[]() { return spd::makeRef<actors::blobs::VaultFlameTraps>(); };

// Java: unseal()'s anonymous Callback (:666-676) -- end the music once the 5s
// fade-out completes.
class EndMusicCallback
    : public spd::game::com::watabou::utils::Callback {
public:
	void call() override { Music::instance().end(); }
};

const bool kRegisteredFlameTrap = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel$"
	"VaultFlameTrap",
	VaultLevel::VaultFlameTrap);

}  // namespace

const char* VaultLevel::javaClassName() const { return JAVA_CLASS_NAME; }

// Java: @Override public void playLevelMusic() (:125-128)
void VaultLevel::playLevelMusic() {
	Music::instance().play(Assets::Music::CITY_TENSE, true);
}

// Java: @Override protected boolean build() (:130-146)
bool VaultLevel::build() {
	itemsToSpawn.clear();

	// UNPORTED preamble (:134-143):
	//   4x addItemToSpawn(createEquipment(0));
	//   addItemToSpawn(new Dart());
	//   5x addItemToSpawn(createConsumabe(0));
	//   3x addItemToSpawn(Generator.randomUsingDefaults(Category.FOOD));
	// createEquipment/createConsumabe are guarded below; the preamble's RNG
	// draws are skipped with it.
	spd::javaLog(
		"VaultLevel::build(): UNPORTED loot preamble "
		"(createEquipment/createConsumabe/Dart/Generator food)");

	return RegularLevel::build();
}

// Java: @Override public float levelExplorePercent(int depth) (:173-182)
float VaultLevel::levelExplorePercent(int depth) {
	(void)depth;
	// Java indexes discoverable/visited directly; they are null until
	// cleanWalls() runs, so the port reports the NPE instead of reading UB.
	if (discoverable.size() != static_cast<size_t>(length()) ||
	    visited.size() != static_cast<size_t>(length())) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultLevel::levelExplorePercent(): discoverable/visited is null "
			"or stale (cleanWalls() has not run)");
	}
	// Each 1% of tiles seen = 1.25% explored. 80% seen = 100% explored.
	int seen = 0;
	int total = 0;
	for (int i = 0; i < length(); i++) {
		if (discoverable[static_cast<size_t>(i)] != 0) total++;
		if (visited[static_cast<size_t>(i)] != 0) seen++;
	}
	return spd::Math::min(
		1.0f,
		(static_cast<float>(seen) * 1.25f) / static_cast<float>(total));
}

// Java: @Override public boolean activateTransition(Hero hero,
// LevelTransition transition) { return false; } (:205-209)
bool VaultLevel::activateTransition(
	spd::Ref<actors::hero::Hero> hero,
	spd::Ref<features::LevelTransition> transition) {
	(void)hero;
	(void)transition;
	// walking onto transitions does nothing, need to use crystal
	return false;
}

// Java: @Override protected void createMobs() -- mob creation handled by
// individual rooms.
void VaultLevel::createMobs() {}

// Java: @Override protected void createItems() (:606-647). GUARDED.
void VaultLevel::createItems() {
	spd::javaLog(
		"VaultLevel::createItems(): UNPORTED "
		"(Level::drop/Heap, Challenges.DARKNESS, Torch, PotionOfHealing, "
		"randomDropCell adjacency loop)");
}

// Java: @Override public void seal() (:649-656).
void VaultLevel::seal() {
	if (!locked) {
		locked = true;
		// don't apply locked floor buff here
		// no need to restrict regen and the player IS able to leave
	}
}

// Java: @Override public void unseal() (:658-677).
void VaultLevel::unseal() {
	Level::unseal();
	for (const RoomRef& room : rooms_.vec()) {
		if (room != nullptr &&
		    room->isInstanceOf(VaultFinalRoom::JAVA_CLASS_NAME)) {
			static_cast<VaultFinalRoom*>(room.get())->unlock();
		}
	}
	// Java: Game.runOnRenderThread(...) (:666-676) fades the music out and
	// ends it. There is no render thread in the port, so the fade is armed
	// inline; Music::update() advances it.
	Music::instance().fadeOut(5.0f, spd::makeRef<EndMusicCallback>());
}

// Java: @Override public void occupyCell(Char ch) (:580-600).
void VaultLevel::occupyCell(actors::Char& ch) {
	Level::occupyCell(ch);
	// UNPORTED: the Imp quest branch (:584-593) and the VaultFinalRoom
	// processHeroStep branch (:594-599) -- Imp.Quest, InterlevelScene and the
	// concrete hero are not available here.
	spd::javaLog(
		"VaultLevel::occupyCell(): UNPORTED Imp quest transition and "
		"VaultFinalRoom step handling");
}

// Java: @Override public Actor addRespawner() { return null; } (:602-604)
spd::Ref<actors::Actor> VaultLevel::addRespawner() { return nullptr; }

// Java: @Override public Mob createMob() (:547-563). PORTED: the T1/T2/T3
// rotation, the extra oneOf picks, the shuffle and the VaultElemental branch
// run in Java's exact draw order.
spd::Ref<actors::mobs::Mob> VaultLevel::createMob() {
	// Java's T1Mobs/T2Mobs/T3Mobs (:528-543).
	static const char* const kT1Mobs[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		"VaultSkeleton",
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		"VaultDM100"};
	static const char* const kT2Mobs[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		"VaultShaman",
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		"VaultDM200",
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		"VaultGhoul"};
	static const char* const kT3Mobs[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		"VaultElemental",
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		"VaultGolem"};

	if (mobsToSpawn.empty()) {
		// rotation is 3 mobs at each tier
		for (const char* const name : kT1Mobs) {
			mobsToSpawn.push_back(name);
		}
		mobsToSpawn.push_back(Random::oneOf(kT1Mobs, 2));
		for (const char* const name : kT2Mobs) {
			mobsToSpawn.push_back(name);
		}
		for (const char* const name : kT3Mobs) {
			mobsToSpawn.push_back(name);
		}
		mobsToSpawn.push_back(Random::oneOf(kT3Mobs, 2));
		Random::shuffle(mobsToSpawn);
	}

	const char* name = mobsToSpawn.front();
	mobsToSpawn.erase(mobsToSpawn.begin());
	// Java: if (cls == VaultElemental.class) cls = VaultElemental.random();
	if (std::strcmp(name, kT3Mobs[0]) == 0) {
		name = actors::mobs::quest::vault::VaultElemental::random()->name;
	}

	spd::Bundlable* const raw = spd::newInstance(name);
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultLevel::createMob(): registry has no entry for %s", name);
	}
	return spd::Ref<actors::mobs::Mob>(
		static_cast<actors::mobs::Mob*>(raw));
}

// Java: @Override public void rollForChampion(Mob m) -- no champions here.
void VaultLevel::rollForChampion(spd::Ref<actors::mobs::Mob> m) { (void)m; }

// Java: public Item createEquipment(int lootTier) (:381-426). GUARDED.
spd::Ref<items::Item> VaultLevel::createEquipment(int lootTier) {
	(void)lootTier;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"VaultLevel::createEquipment() is not implemented yet: it needs "
		"Generator's WEP/MIS/WAND/RING categories, item enchant/inscribe/"
		"level mutation and instanceof chains that are not ported");
}

// Java: public Item createConsumabe(int tier) (:485-491). GUARDED.
spd::Ref<items::Item> VaultLevel::createConsumabe(int tier) {
	(void)tier;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"VaultLevel::createConsumabe() is not implemented yet: it needs the "
		"consumable tables and Reflection over potion/plant/scroll/stone "
		"classes");
}

// Java: static Class<?extends Item>[] T2SolveItems / T3SolveItems, each
// { StoneOfBlink.class, PotionOfInvisibility.class } (:493-496, :510-513).
// The array is shuffled in place on every call, exactly like Java (the order
// persists between calls). Both classes are ported and registered.
namespace {

std::vector<const spd::Class*>& solveItems(bool useT3) {
	static std::vector<const spd::Class*> t2{
		spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.items.stones."
			"StoneOfBlink"),
		spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.items.potions."
			"PotionOfInvisibility")};
	static std::vector<const spd::Class*> t3{
		spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.items.stones."
			"StoneOfBlink"),
		spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.items.potions."
			"PotionOfInvisibility")};
	return useT3 ? t3 : t2;
}

}  // namespace

// Java: public Item findT3SolveItem() (:498-508)
spd::Ref<items::Item> VaultLevel::findT3SolveItem() {
	std::vector<const spd::Class*>& items = solveItems(true);
	// Java shuffles the Class[] with SPN's own forward-loop shuffle, not
	// Collections.shuffle(List).
	Random::shuffle(items.data(), items.size());
	spd::Ref<items::Item> result;
	for (const spd::Class* const itemCls : items) {
		if (itemCls == nullptr) {
			spd::throwJavaException(
				"IllegalStateException",
				"VaultLevel::findT3SolveItem(): a solve item class is not "
				"registered");
		}
		result = findPrizeItem(itemCls);
		if (result != nullptr) {
			return result;
		}
	}
	return nullptr;
}

// Java: public Item findT2SolveItem() (:515-526)
spd::Ref<items::Item> VaultLevel::findT2SolveItem() {
	std::vector<const spd::Class*>& items = solveItems(false);
	// Java shuffles the Class[] with SPN's own forward-loop shuffle, not
	// Collections.shuffle(List).
	Random::shuffle(items.data(), items.size());
	spd::Ref<items::Item> result;
	for (const spd::Class* const itemCls : items) {
		if (itemCls == nullptr) {
			spd::throwJavaException(
				"IllegalStateException",
				"VaultLevel::findT2SolveItem(): a solve item class is not "
				"registered");
		}
		result = findPrizeItem(itemCls);
		if (result != nullptr) {
			return result;
		}
	}
	// if we can't find a T2 solve, try to place a T3 solve instead (instead
	// of having it be floor loot)
	return findT3SolveItem();
}

// Java: @Override protected ArrayList<Room> initRooms() (:148-171)
VaultLevel::RoomList VaultLevel::initRooms() {
	RoomList initRooms;

	roomEntrance = spd::makeRef<VaultEntranceRoom>();
	initRooms.add(roomEntrance);
	VaultRoom::setupChances();

	int i = 0;
	while (i < 9) {
		VaultRoom* const r = VaultRoom::createRoom();
		i += r->sizeFactor();
		initRooms.add(spd::Ref<Room>(r));
	}
	initRooms.add(spd::makeRef<VaultTokensRoom>());
	initRooms.add(spd::makeRef<VaultSimpleEnemyTreasureRoom>());

	VaultTreasureRoom::generateRoomList();
	for (i = 0; i < 7; i++) {
		initRooms.add(spd::Ref<Room>(VaultTreasureRoom::nextRoom()));
	}

	initRooms.add(spd::makeRef<VaultFinalRoom>());
	return initRooms;
}

// Java: @Override protected Builder builder() { return new GridBuilder(); }
spd::Ref<builders::Builder> VaultLevel::builder() {
	return spd::makeRef<builders::GridBuilder>();
}

// Java: @Override protected Painter painter() (:189-198)
spd::Ref<painters::Painter> VaultLevel::painter() {
	spd::Ref<painters::CityPainter> p = spd::makeRef<painters::CityPainter>();
	// water is less common and more clustered (a few leaks with lack of
	// maintenance); grass is a little more common (overgrowth over time)
	p->setWater(0.15f, 12);
	p->setGrass(0.30f, 3);
	p->setTraps(nTraps(), trapClasses(), trapChances());
	return p;
}

// Java: @Override protected int nTraps() { return 0; }
int VaultLevel::nTraps() { return 0; }

// ---------------------------------------------------------------------------
// VaultFlameTrap (:679-708)
// ---------------------------------------------------------------------------

VaultLevel::VaultFlameTrap::VaultFlameTrap() {
	color = BLACK;
	shape = DOTS;
	canBeHidden = false;
	active = false;
}

// Java: @Override public void activate() { //does nothing, this trap is just
// decoration and is always deactivated }
void VaultLevel::VaultFlameTrap::activate() {}

// Java: @Override public String desc() { return Messages.get(this, "desc"); }
spd::String VaultLevel::VaultFlameTrap::desc() {
	return messages::Messages::get(messageClass(), "desc");
}

// Java: public static void setupTrap(Level level, int cell, int initialCD,
//         int afterTriggerCD, int triggers) (:699-706)
void VaultLevel::VaultFlameTrap::setupTrap(Level& level, int cell,
                                           int initialCD, int afterTriggerCD,
                                           int triggers) {
	// Link anchor: the blob is named only through the registry below.
	(void)kLinkVaultFlameTraps;

	const spd::Class* const cls = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.VaultFlameTraps");
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultFlameTrap::setupTrap: VaultFlameTraps is not registered");
	}
	const spd::Ref<actors::blobs::Blob> seeded =
		actors::blobs::Blob::seed(0, 0, cls, level);
	const spd::Ref<actors::blobs::VaultFlameTraps> traps =
		std::static_pointer_cast<actors::blobs::VaultFlameTraps>(seeded);
	if (traps == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultFlameTrap::setupTrap: Blob.seed returned null");
	}
	if (cell < 0 ||
	    static_cast<size_t>(cell) >= traps->curCooldowns.size() ||
	    static_cast<size_t>(cell) >= traps->afterTriggerCooldowns.size() ||
	    static_cast<size_t>(cell) >= traps->triggersAfterCooldown.size()) {
		// Java indexes the arrays unchecked; a short array is an
		// ArrayIndexOutOfBoundsException there, never a silent write.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"VaultFlameTrap::setupTrap: cell %d outside the blob arrays", cell);
	}
	traps->curCooldowns[static_cast<size_t>(cell)] = initialCD;
	traps->afterTriggerCooldowns[static_cast<size_t>(cell)] = afterTriggerCD;
	traps->triggersAfterCooldown[static_cast<size_t>(cell)] = triggers;

	const spd::Ref<VaultFlameTrap> trap = spd::makeRef<VaultFlameTrap>();
	trap->reveal();
	level.setTrap(trap, cell);
	painters::Painter::set(level, cell, Terrain::INACTIVE_TRAP);
}

const char* VaultLevel::VaultFlameTrap::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel$"
	       "VaultFlameTrap";
}

bool VaultLevel::VaultFlameTrap::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName,
	                   "com.shatteredpixel.shatteredpixeldungeon.levels."
	                   "VaultLevel$VaultFlameTrap") == 0 ||
	       traps::Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* VaultLevel::VaultFlameTrap::messageClass()
	const {
	static const messages::MessageClass kChain{
		"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel$"
		"VaultFlameTrap",
		traps::Trap::messageClass()};
	return &kChain;
}

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
