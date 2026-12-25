// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel (SPN v4.0.3).
// See VaultLevel.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/VaultFlameTraps.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultDM100.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultDM200.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultElemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultGhoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultGolem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultShaman.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultSkeleton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Torch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MailArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/PlateArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ScaleArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfMindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTerror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfAggression.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfAugmentation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfBlast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfBlink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfClairvoyance.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfDeepSleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfFear.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfFlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfShock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfCorruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfTransfusion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/Dart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/GridBuilder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/CityPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Blindweed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Icecap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Mageroyal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sorrowmoss.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Starflower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Stormvine.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultFinalRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultSimpleEnemyTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultTokensRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultTreasureRoom.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Music.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::utils::Random;
using items::Generator;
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

// VaultLevel::createMob() names the vault mobs only through the registry, so
// these thunks keep their TUs (and SPD_REGISTER_CLASS initializers) in the
// static-archive link (see the kLink* reads in createMob()).
spd::Ref<actors::mobs::quest::vault::VaultSkeleton> (*volatile const kLinkVaultSkeleton)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultSkeleton>(); };
spd::Ref<actors::mobs::quest::vault::VaultDM100> (*volatile const kLinkVaultDM100)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultDM100>(); };
spd::Ref<actors::mobs::quest::vault::VaultShaman> (*volatile const kLinkVaultShaman)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultShaman>(); };
spd::Ref<actors::mobs::quest::vault::VaultDM200> (*volatile const kLinkVaultDM200)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultDM200>(); };
spd::Ref<actors::mobs::quest::vault::VaultGhoul> (*volatile const kLinkVaultGhoul)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultGhoul>(); };
spd::Ref<actors::mobs::quest::vault::VaultGolem> (*volatile const kLinkVaultGolem)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultGolem>(); };
spd::Ref<actors::mobs::quest::vault::VaultElemental::Fire> (*volatile const kLinkVaultElementalFire)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultElemental::Fire>(); };
spd::Ref<actors::mobs::quest::vault::VaultElemental::Frost> (*volatile const kLinkVaultElementalFrost)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultElemental::Frost>(); };
spd::Ref<actors::mobs::quest::vault::VaultElemental::Shock> (*volatile const kLinkVaultElementalShock)() =
	[]() { return spd::makeRef<actors::mobs::quest::vault::VaultElemental::Shock>(); };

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

// Java: Reflection.newInstance(Random.oneOf(Class...)): one Int(n) draw, then
// the chosen no-arg constructor (which draws nothing itself).
template <typename... Ts>
spd::Ref<items::Item> newOneOf() {
	const int32_t pick = Random::Int(static_cast<int32_t>(sizeof...(Ts)));
	const std::array<spd::Ref<items::Item> (*)(), sizeof...(Ts)> makers{
		[]() -> spd::Ref<items::Item> { return spd::makeRef<Ts>(); }...};
	return makers[static_cast<size_t>(pick)]();
}

// `instanceof` targets for the loot tables (-fno-rtti: dotted names).
const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kWandOfRegrowthName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth";
const char* const kWandOfTransfusionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfTransfusion";
const char* const kWandOfCorruptionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorruption";
const char* const kRingOfWealthName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth";
const char* const kRingOfMightName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight";
const char* const kRingOfForceName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce";

}  // namespace

const char* VaultLevel::javaClassName() const { return JAVA_CLASS_NAME; }

// Java: @Override public void playLevelMusic() (:125-128)
void VaultLevel::playLevelMusic() {
	Music::instance().play(Assets::Music::CITY_TENSE, true);
}

// Java: @Override protected boolean build() (:130-146)
bool VaultLevel::build() {
	itemsToSpawn.clear();

	// Java (:134-143): the loot preamble, in Java's exact draw order.
	for (int i = 0; i < 4; i++) {
		addItemToSpawn(createEquipment(0));
	}
	addItemToSpawn(spd::makeRef<items::weapon::missiles::darts::Dart>());
	for (int i = 0; i < 5; i++) {
		addItemToSpawn(createConsumabe(0));
	}
	addItemToSpawn(Generator::randomUsingDefaults(Generator::Category::FOOD));
	addItemToSpawn(Generator::randomUsingDefaults(Generator::Category::FOOD));
	addItemToSpawn(Generator::randomUsingDefaults(Generator::Category::FOOD));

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

// Java: @Override protected void createItems() (:606-647)
void VaultLevel::createItems() {
	// Java: for (Item item : itemsToSpawn) { drop(item, randomDropCell()) ... }
	// (:609-616)
	for (const spd::Ref<items::Item>& item : itemsToSpawn.vec()) {
		const int cell = randomDropCell();
		drop(item, cell)->type = items::Heap::Type::HEAP;
		if (map[static_cast<size_t>(cell)] == Terrain::HIGH_GRASS ||
		    map[static_cast<size_t>(cell)] == Terrain::FURROWED_GRASS) {
			map[static_cast<size_t>(cell)] = Terrain::GRASS;
			losBlocking[static_cast<size_t>(cell)] = 0;
		}
	}

	// Java: also generate 2 torches if into darkness is enabled, on a
	// separate seed to avoid affecting other parts of levelgen (:618-630).
	if (Dungeon::isChallenged(Challenges::DARKNESS)) {
		Random::pushGenerator(Random::Long());
		for (int i = 0; i < 2; i++) {
			const int cell = randomDropCell();
			drop(spd::makeRef<items::Torch>(), cell)->type =
				items::Heap::Type::HEAP;
			if (map[static_cast<size_t>(cell)] == Terrain::HIGH_GRASS ||
			    map[static_cast<size_t>(cell)] == Terrain::FURROWED_GRASS) {
				map[static_cast<size_t>(cell)] = Terrain::GRASS;
				losBlocking[static_cast<size_t>(cell)] = 0;
			}
		}
		Random::popGenerator();
	}

	// Java: generate one extra healing potion that is (almost) guaranteed to
	// be in a room adjacent to the entrance (:632-645).
	int tries = 1000;
	int cell;
	spd::Ref<rooms::Room> r;
	do {
		cell = randomDropCell();
		r = room(cell);
		if (r == nullptr) {
			// Java NPEs at r.connected.
			spd::throwJavaException(
				"NullPointerException",
				"VaultLevel::createItems: room(cell) is null (Java NPEs at "
				"VaultLevel.java:640)");
		}
		tries--;
	} while (!r->connected.containsKey(roomEntrance.get()) && tries > 0);
	drop(spd::makeRef<items::potions::PotionOfHealing>(), cell)->type =
		items::Heap::Type::HEAP;
	if (map[static_cast<size_t>(cell)] == Terrain::HIGH_GRASS ||
	    map[static_cast<size_t>(cell)] == Terrain::FURROWED_GRASS) {
		map[static_cast<size_t>(cell)] = Terrain::GRASS;
		losBlocking[static_cast<size_t>(cell)] = 0;
	}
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
	// extra check to ensure vault is left if quest is completed
	if (&ch == Dungeon::hero.get() &&
	    (actors::mobs::npcs::Imp::Quest::isCompleted() &&
	     !actors::mobs::npcs::Imp::Quest::isOld())) {
		Level::beforeTransition();
		// Java passes Dungeon.level; occupyCell runs on exactly that level.
		scenes::InterlevelScene::curTransition =
			spd::makeRef<features::LevelTransition>(
				*this, Dungeon::hero->pos,
				features::LevelTransition::Type::BRANCH_ENTRANCE,
				Dungeon::depth, 0,
				features::LevelTransition::Type::BRANCH_EXIT);
		scenes::InterlevelScene::mode =
			scenes::InterlevelScene::Mode::ASCEND;
		watabou::noosa::Game::switchScene(
			scenes::InterlevelScene::createScene);
	} else if (&ch == Dungeon::hero.get()) {
		const spd::Ref<Room> r = room(ch.pos);
		if (r != nullptr &&
		    r->isInstanceOf(VaultFinalRoom::JAVA_CLASS_NAME)) {
			static_cast<VaultFinalRoom*>(r.get())->processHeroStep(
				static_cast<actors::hero::Hero&>(ch));
		}
	}
}

// Java: @Override public Actor addRespawner() { return null; } (:602-604)
spd::Ref<actors::Actor> VaultLevel::addRespawner() { return nullptr; }

// Java: @Override public Mob createMob() (:547-563). PORTED: the T1/T2/T3
// rotation, the extra oneOf picks, the shuffle and the VaultElemental branch
// run in Java's exact draw order.
spd::Ref<actors::mobs::Mob> VaultLevel::createMob() {
	(void)kLinkVaultSkeleton;
	(void)kLinkVaultDM100;
	(void)kLinkVaultShaman;
	(void)kLinkVaultDM200;
	(void)kLinkVaultGhoul;
	(void)kLinkVaultGolem;
	(void)kLinkVaultElementalFire;
	(void)kLinkVaultElementalFrost;
	(void)kLinkVaultElementalShock;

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

// Java: public void setupEquipment() (:220-234)
void VaultLevel::setupEquipment() {
	for (int i = 0; i < static_cast<int>(equipmentLoot.size()); i++) {
		bool empty = true;
		if (!equipmentLoot[static_cast<size_t>(i)].empty()) {
			for (const spd::Ref<items::Item>& item :
			     equipmentLoot[static_cast<size_t>(i)]) {
				if (item != nullptr) {
					empty = false;
				}
			}
		}
		if (empty) {
			setupEquipmentAtTier(i);
		}
	}
}

// Java: public void setupEquipmentAtTier(int lootTier) (:241-379)
void VaultLevel::setupEquipmentAtTier(int lootTier) {
	std::vector<spd::Ref<items::Item>> lootList;
	spd::Ref<items::Item> loot;

	auto seen = [this](const spd::Ref<items::Item>& item) {
		return generatedClasses.count(item->javaClassName()) != 0;
	};
	auto remember = [this](const spd::Ref<items::Item>& item) {
		generatedClasses.insert(item->javaClassName());
	};

	// first weapon (lower tier, more upgrades)
	do {
		switch (lootTier) {
		default:
		case 0:
		case 1:
			loot = Generator::randomUsingDefaults(Generator::Category::WEP_T2);
			break;
		case 2:
			loot = Generator::randomUsingDefaults(Generator::Category::WEP_T3);
			break;
		case 3:
			loot = Generator::randomUsingDefaults(Generator::Category::WEP_T4);
			break;
		}
		// T2 weapon duplicates allowed, because so many can be generated
	} while (lootTier > 1 && seen(loot));
	remember(loot);
	if (lootTier == 0) {  // always +0 at T0
		loot->level(lootTier);
	} else {
		loot->level(lootTier + 1);
	}
	if (Random::Int(3) >= lootTier) {
		static_cast<items::weapon::Weapon&>(*loot).enchant(nullptr);
	} else {
		static_cast<items::weapon::Weapon&>(*loot).enchant();
	}
	lootList.push_back(loot);

	// second weapon (higher tier, fewer upgrades)
	do {
		switch (lootTier) {
		default:
		case 0:
			loot = Generator::randomUsingDefaults(Generator::Category::WEP_T2);
			break;
		case 1:
			loot = Generator::randomUsingDefaults(Generator::Category::WEP_T3);
			break;
		case 2:
			loot = Generator::randomUsingDefaults(Generator::Category::WEP_T4);
			break;
		case 3:
			loot = Generator::randomUsingDefaults(Generator::Category::WEP_T5);
			break;
		}
		// T2 weapon duplicates allowed, because so many can be generated
	} while (lootTier > 0 && seen(loot));
	remember(loot);
	loot->level(lootTier);
	if (Random::Int(3) >= lootTier) {
		static_cast<items::weapon::Weapon&>(*loot).enchant(nullptr);
	} else {
		static_cast<items::weapon::Weapon&>(*loot).enchant();
	}
	lootList.push_back(loot);

	// missile weapon (same level/tiering as 2nd weapon)
	do {
		switch (lootTier) {
		default:
		case 0:
			loot = Generator::randomUsingDefaults(Generator::Category::MIS_T2);
			break;
		case 1:
			loot = Generator::randomUsingDefaults(Generator::Category::MIS_T3);
			break;
		case 2:
			loot = Generator::randomUsingDefaults(Generator::Category::MIS_T4);
			break;
		case 3:
			loot = Generator::randomUsingDefaults(Generator::Category::MIS_T5);
			break;
		}
	} while (seen(loot));
	remember(loot);
	loot->level(lootTier);
	if (Random::Int(3) >= lootTier) {
		static_cast<items::weapon::Weapon&>(*loot).enchant(nullptr);
	} else {
		static_cast<items::weapon::Weapon&>(*loot).enchant();
	}
	lootList.push_back(loot);

	// armor (same level/tiering as 2nd weapon)
	switch (lootTier) {
	default:
	case 0:
		loot = spd::makeRef<items::armor::LeatherArmor>();
		break;
	case 1:
		loot = spd::makeRef<items::armor::MailArmor>();
		break;
	case 2:
		loot = spd::makeRef<items::armor::ScaleArmor>();
		break;
	case 3:
		loot = spd::makeRef<items::armor::PlateArmor>();
		break;
	}
	// skip duplicate check, only 1 armor per tier atm anyway
	remember(loot);
	loot->level(lootTier);
	if (Random::Int(3) >= lootTier) {
		static_cast<items::armor::Armor&>(*loot).inscribe(nullptr);
	} else {
		static_cast<items::armor::Armor&>(*loot).inscribe();
	}
	lootList.push_back(loot);

	// wand (some wands are banned)
	do {
		loot = Generator::randomUsingDefaults(Generator::Category::WAND);
	} while (seen(loot) || loot->isInstanceOf(kWandOfRegrowthName) ||
	         loot->isInstanceOf(kWandOfTransfusionName) ||
	         loot->isInstanceOf(kWandOfCorruptionName));
	remember(loot);
	loot->level(lootTier);
	{
		items::wands::Wand& wand = static_cast<items::wands::Wand&>(*loot);
		wand.curCharges = wand.maxCharges;
	}
	lootList.push_back(loot);

	// ring (some rings are banned)
	do {
		loot = Generator::randomUsingDefaults(Generator::Category::RING);
	} while (seen(loot) || loot->isInstanceOf(kRingOfWealthName) ||
	         loot->isInstanceOf(kRingOfMightName) ||
	         loot->isInstanceOf(kRingOfForceName));
	remember(loot);
	loot->level(lootTier);
	lootList.push_back(loot);

	equipmentLoot[static_cast<size_t>(lootTier)] = lootList;
}

// Java: public Item createEquipment(int lootTier) (:381-426)
spd::Ref<items::Item> VaultLevel::createEquipment(int lootTier) {
	// ensure we don't have any empty loot lists
	setupEquipment();

	if (lootTier < 0 ||
	    lootTier >= static_cast<int>(equipmentLoot.size())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"VaultLevel::createEquipment(%d): Index %d out of bounds for "
			"length 4",
			lootTier, lootTier);
	}

	int idx;
	if (lootTier >= 2) {
		idx = higherTierIdx;
		if (idx >= static_cast<int>(
		               equipmentLoot[static_cast<size_t>(lootTier)].size())) {
			idx = 0;
			higherTierIdx = 0;
		} else {
			higherTierIdx++;
		}
	} else {
		idx = lowerTierIdx;
		if (idx >= static_cast<int>(
		               equipmentLoot[static_cast<size_t>(lootTier)].size())) {
			idx = 0;
			lowerTierIdx = 0;
		} else {
			lowerTierIdx++;
		}
	}

	std::vector<spd::Ref<items::Item>>& tierLoot =
		equipmentLoot[static_cast<size_t>(lootTier)];
	while (tierLoot[static_cast<size_t>(idx)] == nullptr) {
		idx++;
		if (idx >= static_cast<int>(tierLoot.size())) {
			idx = 0;
		}
	}

	const spd::Ref<items::Item> loot = tierLoot[static_cast<size_t>(idx)];
	tierLoot[static_cast<size_t>(idx)] = nullptr;

	loot->cursed = false;
	if (loot->isInstanceOf(kRingName)) {
		// rings in the vault get 20% of ID for each defeated enemy. See
		// Mob.destroy()
		loot->levelKnown = true;
		loot->cursedKnown = true;
	} else {
		loot->identify(false);
	}

	return loot;
}

// Java: private void setupConsumables() (:431-483)
void VaultLevel::setupConsumables() {
	// Java: if (consumableLoot.isEmpty()) { add four lists } -- the fixed
	// array is already those four lists.

	// T0, floor loot
	if (consumableLoot[0].empty()) {
		consumableLoot[0].push_back(newOneOf<items::potions::PotionOfFrost,
		                                    items::potions::PotionOfLevitation>());
		consumableLoot[0].push_back(
			newOneOf<plants::Mageroyal::Seed, plants::Icecap::Seed,
			         plants::Stormvine::Seed>());
		consumableLoot[0].push_back(
			newOneOf<items::scrolls::ScrollOfMirrorImage,
			         items::scrolls::ScrollOfTeleportation>());
		consumableLoot[0].push_back(newOneOf<items::stones::StoneOfFlock,
		                                    items::stones::StoneOfShock,
		                                    items::stones::StoneOfFear>());
		// Java: Collections.shuffle(...) -- an unseeded java.util.Random in
		// Java (not reproducible there either); the port pins the game's
		// seeded Random (the Mob.cpp policy).
		Random::shuffle(consumableLoot[0]);
		// first item in each tier is always a potion of healing (except T3,
		// which has one randomly)
		consumableLoot[0].insert(
			consumableLoot[0].begin(),
			spd::makeRef<items::potions::PotionOfHealing>());
	}

	// T1
	if (consumableLoot[1].empty()) {
		consumableLoot[1].push_back(newOneOf<items::potions::PotionOfToxicGas,
		                                    items::potions::PotionOfParalyticGas>());
		consumableLoot[1].push_back(
			newOneOf<plants::Firebloom::Seed, plants::Sorrowmoss::Seed,
			         plants::Blindweed::Seed>());
		consumableLoot[1].push_back(newOneOf<items::scrolls::ScrollOfRecharging,
		                                    items::scrolls::ScrollOfTerror>());
		consumableLoot[1].push_back(newOneOf<items::stones::StoneOfDeepSleep,
		                                    items::stones::StoneOfClairvoyance,
		                                    items::stones::StoneOfAggression>());
		Random::shuffle(consumableLoot[1]);
		consumableLoot[1].insert(
			consumableLoot[1].begin(),
			spd::makeRef<items::potions::PotionOfHealing>());
	}

	// T2
	if (consumableLoot[2].empty()) {
		consumableLoot[2].push_back(newOneOf<items::potions::PotionOfMindVision,
		                                    items::potions::PotionOfLiquidFlame>());
		consumableLoot[2].push_back(newOneOf<plants::Swiftthistle::Seed,
		                                    plants::Sungrass::Seed>());
		consumableLoot[2].push_back(newOneOf<items::scrolls::ScrollOfLullaby,
		                                    items::scrolls::ScrollOfMagicMapping>());
		consumableLoot[2].push_back(newOneOf<items::stones::StoneOfBlast,
		                                    items::stones::StoneOfBlink>());
		Random::shuffle(consumableLoot[2]);
		consumableLoot[2].insert(
			consumableLoot[2].begin(),
			spd::makeRef<items::potions::PotionOfHealing>());
	}

	// T3
	if (consumableLoot[3].empty()) {
		consumableLoot[3].push_back(
			newOneOf<items::potions::PotionOfExperience,
			         items::potions::PotionOfInvisibility>());
		consumableLoot[3].push_back(
			newOneOf<plants::Earthroot::Seed, plants::Starflower::Seed>());
		consumableLoot[3].push_back(
			newOneOf<items::scrolls::ScrollOfRetribution,
			         items::scrolls::ScrollOfTransmutation>());
		consumableLoot[3].push_back(
			newOneOf<items::stones::StoneOfEnchantment,
			         items::stones::StoneOfAugmentation>());
		consumableLoot[3].push_back(
			spd::makeRef<items::potions::PotionOfHealing>());
		Random::shuffle(consumableLoot[3]);
	}
}

// Java: public Item createConsumabe(int tier) (:485-491)
spd::Ref<items::Item> VaultLevel::createConsumabe(int tier) {
	if (tier < 0 || tier >= static_cast<int>(consumableLoot.size())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"VaultLevel::createConsumabe(%d): Index %d out of bounds for "
			"length 4",
			tier, tier);
	}
	if (consumableLoot[static_cast<size_t>(tier)].empty()) {
		setupConsumables();
	}
	std::vector<spd::Ref<items::Item>>& tierLoot =
		consumableLoot[static_cast<size_t>(tier)];
	const spd::Ref<items::Item> result = tierLoot.front();
	tierLoot.erase(tierLoot.begin());
	return result;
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
