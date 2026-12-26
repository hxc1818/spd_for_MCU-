// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ChaoticCenser (SPN v4.0.3), implementation. ChaoticCenser.h owns the port's
// scope, its seams and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ChaoticCenser.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blizzard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ConfusionGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Inferno.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Regrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SmokeScreen.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StenchGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StormCloud.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ChaoticCenser";
const char* const kCenserGasTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ChaoticCenser$CenserGasTracker";
const char* const kGasSpewer =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ChaoticCenser$GasSpewer";

const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kConfusionGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";
const char* const kStenchGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StenchGas";
const char* const kStormCloud =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";
const char* const kSmokeScreen =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen";
const char* const kRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";
const char* const kInferno =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno";
const char* const kBlizzard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard";
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";

// Java (:134, :273-277): the nested buffs' save keys.
const char* const LEFT = "left";
const char* const CELL = "cell";
const char* const DEPTH = "depth";
const char* const BRANCH = "branch";
const char* const GAS_TYPE = "gas_type";
const char* const GAS_QUANTITY = "gas_quantity";

// Java (:300-306): GAS_CAT_CHANCES[level] = {common, uncommon, rare}.
const float GAS_CAT_CHANCES[4][3] = {
	{80, 10, 10},
	{67, 13, 20},
	{54, 16, 30},
	{40, 20, 40},
};

// Java (:308-313). The tables are built lazily: their keys are registry
// entries, and the registry is filled by static initialisers.
const spd::HashMap<const spd::Class*, float>& commonGasses() {
	static const spd::HashMap<const spd::Class*, float> table = [] {
		spd::HashMap<const spd::Class*, float> m;
		m.put(spd::findClass(kToxicGas), 300.0f);
		m.put(spd::findClass(kConfusionGas), 300.0f);
		m.put(spd::findClass(kStenchGas), 200.0f);
		return m;
	}();
	return table;
}

// Java (:316-321): all non-harmful, don't scale as well as rares.
const spd::HashMap<const spd::Class*, float>& uncommonGasses() {
	static const spd::HashMap<const spd::Class*, float> table = [] {
		spd::HashMap<const spd::Class*, float> m;
		m.put(spd::findClass(kStormCloud), 300.0f);
		m.put(spd::findClass(kSmokeScreen), 300.0f);
		m.put(spd::findClass(kRegrowth), 200.0f);
		return m;
	}();
	return table;
}

// Java (:323-328).
const spd::HashMap<const spd::Class*, float>& rareGasses() {
	static const spd::HashMap<const spd::Class*, float> table = [] {
		spd::HashMap<const spd::Class*, float> m;
		m.put(spd::findClass(kInferno), 300.0f);
		m.put(spd::findClass(kBlizzard), 300.0f);
		m.put(spd::findClass(kCorrosiveGas), 200.0f);
		return m;
	}();
	return table;
}

// Java's Random.element(map.keySet()), with the map's ported iteration order.
const spd::Class* randomKey(
	const spd::HashMap<const spd::Class*, float>& table) {
	const spd::ArrayList<const spd::Class*> keys = table.keySet();
	return keys.get(watabou::utils::Random::Int(keys.size()));
}

}  // namespace

ChaoticCenser::ChaoticCenser() {
	image_ = sprites::ItemSpriteSheet::CHAOTIC_CENSER;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:62-66).
int32_t ChaoticCenser::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:68-75).
spd::String ChaoticCenser::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(messageClass(), "stats_desc",
		                              averageTurnsUntilGas(buffedLvl()));
	}
	return messages::Messages::get(messageClass(), "stats_desc",
	                              averageTurnsUntilGas(0));
}

// Java (:77-79).
int32_t ChaoticCenser::averageTurnsUntilGas() {
	return averageTurnsUntilGas(trinketLevel(kName));
}

// Java (:81-87).
int32_t ChaoticCenser::averageTurnsUntilGas(int32_t level) {
	if (level <= -1) {
		return -1;
	}
	return 300 / (level + 1);
}

// ---------------------------------------------------------------------------
// CenserGasTracker (Java :89-149).
// ---------------------------------------------------------------------------

ChaoticCenser::CenserGasTracker::CenserGasTracker() = default;

// Java (:94-132).
bool ChaoticCenser::CenserGasTracker::act() {
	const int32_t avgTurns = averageTurnsUntilGas();

	if (avgTurns == -1) {
		spend(static_cast<float>(watabou::utils::Random::NormalIntRange(1, 5)));
		return true;
	} else if (left > avgTurns * 1.2f) {
		left = watabou::utils::Random::IntRange(
			static_cast<int32_t>(avgTurns * 0.833f),
			static_cast<int32_t>(avgTurns * 1.2f));
	}

	if (left <= 0) {
		// SEAM: TargetHealthIndicator (UI) is not ported, so `instance` is
		// null here and this is Java's not-entered branch. Java's block:
		//   if (TargetHealthIndicator.instance != null &&
		//       TargetHealthIndicator.instance.isVisible()) {
		//     Char target = TargetHealthIndicator.instance.target();
		//     if (target != null && target.isActive() &&
		//         target.alignment == Char.Alignment.ENEMY &&
		//         (!(target instanceof Mob) ||
		//          ((Mob) target).state != ((Mob) target).PASSIVE)) {
		//       if (produceGas(target)) {
		//         Sample.INSTANCE.play(Assets.Sounds.GAS, 0.5f);
		//         Dungeon.hero.interrupt();
		//         left += Random.IntRange((int)(avgTurns * 0.9f),
		//                                 (int)(avgTurns * 1.1f));
		//       }
		//     }
		//   }
	}

	// buff ticks an average of every 3 turns
	const int32_t delay = watabou::utils::Random::NormalIntRange(1, 3);
	spend(static_cast<float>(delay));
	left = static_cast<int32_t>(std::max(
		static_cast<float>(left - delay), -avgTurns / 3.0f));

	return true;
}

// Java (:136-140).
void ChaoticCenser::CenserGasTracker::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
}

// Java (:142-148).
void ChaoticCenser::CenserGasTracker::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	if (bundle.contains(LEFT)) {
		left = bundle.getInt(LEFT);
	}
}

const char* ChaoticCenser::CenserGasTracker::javaClassName() const {
	return kCenserGasTracker;
}

bool ChaoticCenser::CenserGasTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCenserGasTracker) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
ChaoticCenser::CenserGasTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kCenserGasTracker, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// GasSpewer (Java :234-298).
// ---------------------------------------------------------------------------

ChaoticCenser::GasSpewer::GasSpewer() = default;

// Java (:244-252).
void ChaoticCenser::GasSpewer::set(int32_t cell, const spd::Class* gas,
                                  int32_t quantity) {
	targetCell = cell;

	depth = Dungeon::depth;
	branch = Dungeon::branch;

	gasType = gas;
	gasQuantity = quantity;
}

// Java (:254-271).
bool ChaoticCenser::GasSpewer::act() {
	if (depth == Dungeon::depth && branch == Dungeon::branch) {
		scenes::GameScene::add(
			actors::blobs::Blob::seed(targetCell, gasQuantity, gasType));

		// corrosion starts at the same level as potion of corrosive gas
		if (gasType == spd::findClass(kCorrosiveGas)) {
			if (Dungeon::level == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ChaoticCenser$GasSpewer::act: Dungeon.level is null "
					"(Java NPE'd at Dungeon.level.blobs, "
					"ChaoticCenser.java:262)");
			}
			const spd::Ref<actors::blobs::Blob> gas =
				Dungeon::level->blobs.get(spd::findClass(kCorrosiveGas));
			if (gas == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ChaoticCenser$GasSpewer::act: no CorrosiveGas blob "
					"(Java NPE'd at the cast, ChaoticCenser.java:262)");
			}
			static_cast<actors::blobs::CorrosiveGas*>(gas.get())
				->setStrength(2 + Dungeon::scalingDepth() / 5,
				              spd::findClass(kName));
		}

		// SEAM: MagicMissile.boltFromChar(hero.sprite.parent,
		//        MISSILE_VFX.get(gasType), hero.sprite, targetCell, null) and
		//        Sample.INSTANCE.play(Assets.Sounds.GAS) are visual/audio
		//        only; the sprite and MagicMissile layers are unported.
	}

	detach();
	return true;
}

// Java (:279-287).
void ChaoticCenser::GasSpewer::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt(CELL, targetCell);
	bundle.putInt(DEPTH, depth);
	bundle.putInt(BRANCH, branch);
	bundle.putClass(GAS_TYPE, gasType);
	bundle.putInt(GAS_QUANTITY, gasQuantity);
}

// Java (:289-297).
void ChaoticCenser::GasSpewer::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::FlavourBuff::restoreFromBundle(bundle);
	targetCell = bundle.getInt(CELL);
	depth = bundle.getInt(DEPTH);
	branch = bundle.getInt(BRANCH);
	gasType = bundle.getClass(GAS_TYPE);
	gasQuantity = bundle.getInt(GAS_QUANTITY);
}

const char* ChaoticCenser::GasSpewer::javaClassName() const {
	return kGasSpewer;
}

bool ChaoticCenser::GasSpewer::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kGasSpewer) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChaoticCenser::GasSpewer::messageClass() const {
	static const messages::MessageClass kChain{
		kGasSpewer, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// produceGas (Java :151-232).
// ---------------------------------------------------------------------------

// Java: private static boolean produceGas( Char target ).
bool ChaoticCenser::produceGas(actors::Char& target) {
	const int32_t level = trinketLevel(kName);

	if (level < 0 || level > 3) {
		return false;
	}

	if (Dungeon::hero == nullptr || Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ChaoticCenser::produceGas: Dungeon.hero/level is null (Java "
			"NPE'd at Dungeon.hero.pos, ChaoticCenser.java:178)");
	}

	const spd::Class* gasToSpawn = nullptr;
	float gasQuantity = 0;
	switch (watabou::utils::Random::chances(GAS_CAT_CHANCES[level], 3)) {
	case 0:
	default:
		do {
			gasToSpawn = randomKey(commonGasses());
		} while (!actors::buffs::Regeneration::regenOn() &&
		         gasToSpawn == spd::findClass(kRegrowth));
		gasQuantity = commonGasses().get(gasToSpawn);
		break;
	case 1:
		gasToSpawn = randomKey(uncommonGasses());
		gasQuantity = uncommonGasses().get(gasToSpawn);
		break;
	case 2:
		gasToSpawn = randomKey(rareGasses());
		gasQuantity = rareGasses().get(gasToSpawn);
		break;
	}

	spd::HashMap<int32_t, float> candidateCells;
	watabou::utils::PathFinder::buildDistanceMap(
		Dungeon::hero->pos,
		watabou::utils::BArray::not_(Dungeon::level->solid), 6);

	// spawn gas in a random visible cell 2-6 tiles away
	for (int32_t i = 0; i < Dungeon::level->length(); i++) {
		if (Dungeon::level->heroFOV[static_cast<size_t>(i)] &&
		    watabou::utils::PathFinder::distance[static_cast<size_t>(i)] <
			    INT32_MAX) {
			if (watabou::utils::PathFinder::distance[static_cast<size_t>(i)] >=
				    2 &&
			    watabou::utils::PathFinder::distance[static_cast<size_t>(i)] <=
				    6) {
				candidateCells.put(i, 0.0f);
			}
		}
	}

	// strongly prefer cells closer to target
	int32_t targetpos = target.pos;
	if (Dungeon::level->trueDistance(target.pos, Dungeon::hero->pos) >= 4) {
		// if target is a distance from the hero, aim in front of them instead
		for (const int32_t i : watabou::utils::PathFinder::NEIGHBOURS8) {
			while (!Dungeon::level->solid[static_cast<size_t>(target.pos + i)] &&
			       Dungeon::level->trueDistance(target.pos + i,
			                                    Dungeon::hero->pos) <
				       Dungeon::level->trueDistance(targetpos,
			                                    Dungeon::hero->pos)) {
				targetpos = target.pos + i;
			}
		}
	}
	float closest = 100;
	for (const auto& entry : candidateCells.entries()) {
		const float dist = static_cast<float>(
			Dungeon::level->distance(entry.key, targetpos));
		if (dist < closest) {
			closest = dist;
		}
	}
	const spd::ArrayList<int32_t> cells = candidateCells.keySet();
	for (int32_t i = 0; i < cells.size(); i++) {
		const int32_t cell = cells.get(i);
		const float dist = static_cast<float>(
			Dungeon::level->distance(cell, targetpos));
		if (dist - closest == 0) {
			candidateCells.put(cell, 8.0f);
		} else if (dist - closest <= 1) {
			candidateCells.put(cell, 1.0f);
		} else {
			candidateCells.put(cell, 0.0f);
		}
	}

	if (!candidateCells.isEmpty()) {
		std::vector<std::pair<int32_t, float>> weights;
		weights.reserve(static_cast<size_t>(candidateCells.size()));
		for (const auto& entry : candidateCells.entries()) {
			weights.emplace_back(entry.key, entry.value);
		}
		const int32_t* const targetCell =
			watabou::utils::Random::chances(weights);
		if (targetCell != nullptr) {
			const spd::Ref<ChaoticCenser::GasSpewer> spewer =
				actors::buffs::Buff::affect<ChaoticCenser::GasSpewer>(
					Dungeon::hero, kGasSpewer, Dungeon::hero->cooldown());
			spewer->set(*targetCell, gasToSpawn,
			            static_cast<int32_t>(gasQuantity));
			const messages::MessageClass gasClass{gasToSpawn->name, nullptr};
			utils::GLog::w(messages::Messages::get(
				staticMessageClass(), "spew",
				messages::Messages::titleCase(
					messages::Messages::get(&gasClass, "name"))));
			// Java (:223-225): only when the target has a linked sprite in a
			// scene group.
			if (target.sprite != nullptr && target.sprite->parent != nullptr) {
				scenes::GameScene::targetedCell(*targetCell,
				                                Dungeon::hero->cooldown());
			}
			return true;
		}
	}

	return false;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ChaoticCenser::javaClassName() const {
	return kName;
}

const messages::MessageClass* ChaoticCenser::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* ChaoticCenser::messageClass() const {
	return staticMessageClass();
}

bool ChaoticCenser::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ChaoticCenser",
	ChaoticCenser);

const bool kCenserGasTrackerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ChaoticCenser$CenserGasTracker",
	ChaoticCenser::CenserGasTracker);

const bool kGasSpewerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ChaoticCenser$GasSpewer",
	ChaoticCenser::GasSpewer);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
