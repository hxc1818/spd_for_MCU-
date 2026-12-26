// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// RegrowthBomb (SPN v4.0.3), implementation. RegrowthBomb.h owns the port's
// scope, the seams and the dispatch note; bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/RegrowthBomb.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Regrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/generated_plants.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

namespace {

namespace wutils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.RegrowthBomb";

const char* const kRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";
const char* const kHealing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";

// Never-invoked thunks: these classes are reached only by registry name or as
// a template argument, so the thunks keep their translation units (and
// registrations) in the link. The volatile reads in explode() stop the
// optimiser from dropping them.
spd::Ref<actors::blobs::Regrowth> (*volatile const kLinkRegrowth)() = []() {
	return spd::makeRef<actors::blobs::Regrowth>();
};
spd::Ref<actors::buffs::Healing> (*volatile const kLinkHealing)() = []() {
	return spd::makeRef<actors::buffs::Healing>();
};
spd::Ref<actors::buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<actors::buffs::Poison>();
};
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};
spd::Ref<actors::buffs::Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<actors::buffs::Weakness>();
};
spd::Ref<actors::buffs::Vulnerable> (*volatile const kLinkVulnerable)() = []() {
	return spd::makeRef<actors::buffs::Vulnerable>();
};
spd::Ref<actors::buffs::Bleeding> (*volatile const kLinkBleeding)() = []() {
	return spd::makeRef<actors::buffs::Bleeding>();
};
spd::Ref<actors::buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<actors::buffs::Blindness>();
};
spd::Ref<actors::buffs::Slow> (*volatile const kLinkSlow)() = []() {
	return spd::makeRef<actors::buffs::Slow>();
};
spd::Ref<actors::buffs::Vertigo> (*volatile const kLinkVertigo)() = []() {
	return spd::makeRef<actors::buffs::Vertigo>();
};

// Java dereferences Dungeon.level directly (RegrowthBomb.java:71).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Buff::affect/detach take a Ref<Char> because Char is Ref-owned. A Char
// without a shared owner cannot yield one, so refuse first -- the
// BurningTrap.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"RegrowthBomb::explode: %s has no shared owner, so Buff cannot "
			"take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java: PotionOfHealing.cure( Char ch ) (PotionOfHealing.java:76-86). The
// static helper is not ported; its whole body is these Buff.detach() calls.
// Drowsy is unported.
void potionOfHealingCure(actors::Char& ch) {
	const spd::Ref<actors::Char> ref = refOf(ch);
	actors::buffs::Buff::detach(ref, kPoison);
	actors::buffs::Buff::detach(ref, kCripple);
	actors::buffs::Buff::detach(ref, kWeakness);
	actors::buffs::Buff::detach(ref, kVulnerable);
	actors::buffs::Buff::detach(ref, kBleeding);
	actors::buffs::Buff::detach(ref, kBlindness);
	// Buff.detach( ch, Drowsy.class ) -- Drowsy is unported.
	actors::buffs::Buff::detach(ref, kSlow);
	actors::buffs::Buff::detach(ref, kVertigo);

	// Linker anchors, not calls.
	(void)kLinkPoison;
	(void)kLinkCripple;
	(void)kLinkWeakness;
	(void)kLinkVulnerable;
	(void)kLinkBleeding;
	(void)kLinkBlindness;
	(void)kLinkSlow;
	(void)kLinkVertigo;
}

// Java: PotionOfHealing.heal( Char ch ) (PotionOfHealing.java:58-69). The
// NO_HEALING challenge branch (pharmacophobia) needs Challenges and Poison's
// set(); the normal branch is the Healing buff. VialOfBlood is unported and
// no vial can exist, so the fourth argument (applyVialEffect) is dropped:
// the 3-argument setHeal reaches the same state. GLog.p is text only.
void potionOfHealingHeal(actors::Char& ch) {
	const spd::Ref<actors::Char> ref = refOf(ch);
	const spd::Ref<actors::buffs::Healing> healing =
		actors::buffs::Buff::affect<actors::buffs::Healing>(ref, kHealing);
	healing->setHeal(static_cast<int>(0.8f * static_cast<float>(ch.HT) + 14),
	                 0.25f, 0);
	// Linker anchor, not a call.
	(void)kLinkHealing;
}

// Java: Dungeon.level.plant(seed, cell) (Level.java:1057-1093). Level::plant
// is real now; WandOfRegrowth::plantSeed is a thin protected wrapper that
// forwards to it, and this file-local subclass exposes that wrapper. The
// helper is never serialised, which is why it is not registered.
class PlantingWand : public wands::WandOfRegrowth {
public:
	using wands::WandOfRegrowth::plantSeed;
};

void plantSeedAt(int32_t cell, plants::Plant::Seed& seed) {
	PlantingWand wand;
	wand.plantSeed(cell, seed);
}

}  // namespace

// Java's instance initializer (:46-48) only assigns the sprite image.
RegrowthBomb::RegrowthBomb() {
	image_ = sprites::ItemSpriteSheet::REGROWTH_BOMB;
}

// Java (:51).
bool RegrowthBomb::explodesDestructively() {
	return false;
}

// Java (:56).
int32_t RegrowthBomb::explosionRange() {
	return 3;
}

// Java (:61).
void RegrowthBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:62) -- non-destructive, so the shared body
	// only snuffs the fuse.
	Bomb::explode(cell);

	levels::Level& level = requireLevel("RegrowthBomb::explode");

	// Java: if (Dungeon.level.heroFOV[cell]) Splash.at(cell, 0x00FF00, 30);
	// (:64-66) -- pure VFX.

	const spd::Class* const regrowth = spd::findClass(kRegrowth);
	if (regrowth == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"RegrowthBomb::explode: no C++ class is registered under \"%s\"",
			kRegrowth);
	}
	// Linker anchor, not a call: see kLinkRegrowth.
	(void)kLinkRegrowth;

	std::vector<int32_t> plantCandidates;

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange() ); (:69)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange());

	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}

		// Java: Char ch = Actor.findChar(i);
		//       int t = Dungeon.level.map[i]; (:73-74)
		actors::Char* const ch = actors::Actor::findChar(i);
		const int32_t t = level.map[static_cast<size_t>(i)];

		if (ch != nullptr) {
			// Java: if (ch.alignment == Dungeon.hero.alignment) {
			//           PotionOfHealing.cure(ch);
			//           PotionOfHealing.heal(ch); } (:75-81)
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"RegrowthBomb::explode: Dungeon.hero is null "
					"(RegrowthBomb.java:76)");
			}
			if (ch->alignment == Dungeon::hero->alignment) {
				potionOfHealingCure(*ch);
				potionOfHealingHeal(*ch);
			}
		} else if ((t == levels::Terrain::EMPTY ||
		            t == levels::Terrain::EMPTY_DECO ||
		            t == levels::Terrain::EMBERS ||
		            t == levels::Terrain::GRASS ||
		            t == levels::Terrain::FURROWED_GRASS ||
		            t == levels::Terrain::HIGH_GRASS) &&
		           level.plants.get(i) == nullptr) {
			// Java (:82-84)
			plantCandidates.push_back(i);
		}

		// Java: GameScene.add( Blob.seed( i, 10, Regrowth.class ) ); (:86)
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(i, 10, regrowth);
		if (!gas) {
			spd::throwJavaException(
				"NullPointerException",
				"RegrowthBomb::explode: Blob.seed returned null");
		}
		scenes::GameScene::add(gas);
	}

	// Java: int plants = Random.chances(new float[]{0, 0, 2, 1}); (:90)
	// Renamed plantCount: a local named `plants` would hide the plants
	// namespace used below.
	const int plantCount =
		wutils::Random::chances(std::vector<float>{0, 0, 2, 1});

	// Java: for (int i = 0; i < plants; i++) {
	//           Integer plantPos = Random.element(plantCandidates);
	//           if (plantPos != null) {
	//               Dungeon.level.plant((Plant.Seed)
	//                   Generator.randomUsingDefaults(Generator.Category.SEED),
	//                   plantPos);
	//               plantCandidates.remove(plantPos); } } (:92-99)
	for (int i = 0; i < plantCount; i++) {
		const int32_t* const plantPos = wutils::Random::element(plantCandidates);
		if (plantPos == nullptr) {
			continue;
		}
		const spd::Ref<Item> seedItem =
			Generator::randomUsingDefaults(Generator::Category::SEED);
		// Java's unchecked (Plant.Seed) cast: Category.SEED only holds seeds.
		plants::Plant::Seed* const seed =
			static_cast<plants::Plant::Seed*>(seedItem.get());
		plantSeedAt(*plantPos, *seed);
		const auto it =
			std::find(plantCandidates.begin(), plantCandidates.end(), *plantPos);
		if (it != plantCandidates.end()) {
			plantCandidates.erase(it);
		}
	}

	// Java: Integer plantPos = Random.element(plantCandidates);
	//       if (plantPos != null) {
	//           Plant.Seed plant;
	//           switch (Random.chances(new float[]{0, 6, 3, 1})) {
	//               case 1: default: plant = new Dewcatcher.Seed(); break;
	//               case 2: plant = new Seedpod.Seed(); break;
	//               case 3: plant = new Starflower.Seed(); break; }
	//           Dungeon.level.plant( plant, plantPos); } (:101-115)
	const int32_t* const plantPos = wutils::Random::element(plantCandidates);
	if (plantPos != nullptr) {
		spd::Ref<plants::Plant::Seed> plant;
		switch (wutils::Random::chances(
			std::vector<float>{0, 6, 3, 1})) {
		case 2:
			plant = spd::makeRef<wands::WandOfRegrowth::Seedpod::Seed>();
			break;
		case 3:
			plant = spd::makeRef<plants::Starflower::Seed>();
			break;
		case 1:
		default:
			plant = spd::makeRef<wands::WandOfRegrowth::Dewcatcher::Seed>();
			break;
		}
		plantSeedAt(*plantPos, *plant);
	}
}

// Java (:119).
int RegrowthBomb::value() {
	// Java: quantity * (20 + 30) -- the prices of ingredients.
	return quantity() * (20 + 30);
}

const char* RegrowthBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* RegrowthBomb::staticMessageClass() {
	static const messages::MessageClass kRegrowthBombClass{
		kName, Bomb::staticMessageClass()};
	return &kRegrowthBombClass;
}

const messages::MessageClass* RegrowthBomb::messageClass() const {
	return staticMessageClass();
}

bool RegrowthBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredRegrowthBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.RegrowthBomb",
	RegrowthBomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
