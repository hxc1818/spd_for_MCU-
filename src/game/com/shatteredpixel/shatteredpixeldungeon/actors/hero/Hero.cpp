// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero
// (SPN v4.0.3), HEADLESS CORE. See Hero.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"

#include <algorithm>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

namespace {

namespace utils = spd::game::com::watabou::utils;

// Loud refusal for a dependency with no port yet -- the same shape as
// items::unportedMethod (Item.cpp) and levels' file-local one (Level.cpp).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// --- Java class names the guarded branches name ------------------------------
constexpr const char* kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";
constexpr const char* kPotionOfExperience =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience";

// --- Buff names the ported bodies query by class name (-fno-rtti rule) ------
// Only the presence is ever tested: when one is attached, the method that
// needed its unported members refuses.
constexpr const char* kAdrenalineSurge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AdrenalineSurge";
constexpr const char* kAwareness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";
constexpr const char* kAlchemistsToolkitKitEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.AlchemistsToolkit$kitEnergy";
constexpr const char* kBerserk =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk";
constexpr const char* kElixirHTBoost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfMight$HTBoost";
constexpr const char* kEndureTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior.Endure$EndureTracker";
constexpr const char* kEtherealChainsChainsRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains$chainsRecharge";
constexpr const char* kForesight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Foresight";
constexpr const char* kGreaterHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";
constexpr const char* kHornOfPlentyHornRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HornOfPlenty$hornRecharge";
constexpr const char* kLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";
constexpr const char* kMasterThievesArmbandThievery =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.MasterThievesArmband$Thievery";
constexpr const char* kMindVision =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";
constexpr const char* kMomentum =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";
constexpr const char* kNaturesPowerTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress.NaturesPower$naturesPowerTracker";
constexpr const char* kTalismanForesight =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.TalismanOfForesight$Foresight";
constexpr const char* kWandPreservationCounter =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$WandPreservationCounter";

// --- Save keys, Java's spelling (:294-304) ----------------------------------
constexpr const char* CLASS = "class";
constexpr const char* SUBCLASS = "subClass";
constexpr const char* ABILITY = "armorAbility";
constexpr const char* ATTACK = "attackSkill";
constexpr const char* DEFENSE = "defenseSkill";
constexpr const char* STRENGTH = "STR";
constexpr const char* STR_BONUS = "STR_BONUS";
constexpr const char* LEVEL = "lvl";
constexpr const char* EXPERIENCE = "exp";
constexpr const char* HTBOOST = "htboost";

// Java: Hero.class.getName() -- the registry key.
constexpr const char* kJavaClassName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

const bool kHeroRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", Hero);

}  // namespace

// ---------------------------------------------------------------------------
// Construction (:199-258).
// ---------------------------------------------------------------------------

Hero::Hero() : belongings(this) {
	// Java instance initializer (:199-203).
	actPriority_ = Actor::HERO_PRIO;
	alignment = Alignment::ALLY;

	// Java (:252-257).
	HP = HT = 20;
	STR_ = STARTING_STR;
}

const char* Hero::javaClassName() const {
	return kJavaClassName;
}

// ---------------------------------------------------------------------------
// Stats (:260-292).
// ---------------------------------------------------------------------------

// Java: public void updateHT(boolean boostHP) (:260-275).
//
// RingOfMight.HTMultiplier(this) is gear-dependent: with no ring equipped its
// factor is exactly 1, so Math.round(multiplier*HT) is HT. A non-null ring
// refuses. ElixirOfMight.HTBoost is a buff; a non-null one refuses because its
// boost() belongs to the unported class.
void Hero::updateHT(bool boostHP) {
	const int32_t curHT = HT;

	HT = 20 + 5 * (lvl - 1) + HTBoost;

	if (belongings.ring() != nullptr) {
		unportedMethod("Hero::updateHT(RingOfMight)", "RingOfMight");
	}

	if (buff(kElixirHTBoost) != nullptr) {
		unportedMethod("Hero::updateHT(ElixirOfMight)", "ElixirOfMight$HTBoost");
	}

	if (boostHP) {
		HP += std::max(HT - curHT, 0);
	}
	HP = std::min(HP, HT);
}

// Java: public int STR() (:277-292). RingOfMight's bonus needs a ring
// (refused when one exists) and AdrenalineSurge's boost is a buff (refused
// when attached); the STRONGMAN talent is real now and adds Java's exact
// floor(STR * (0.03 + 0.05*points)).
int32_t Hero::STR() const {
	int32_t strBonus = 0;

	if (belongings.ring() != nullptr) {
		unportedMethod("Hero::STR(RingOfMight)", "RingOfMight");
	}

	if (buff(kAdrenalineSurge) != nullptr) {
		unportedMethod("Hero::STR(AdrenalineSurge)", "AdrenalineSurge");
	}

	if (hasTalent(Talent::STRONGMAN)) {
		// Java: (int)Math.floor(STR * (0.03f + 0.05f*points)). The cast
		// saturates in Java; Math::toInt is the port's saturating conversion.
		strBonus += Math::toInt(Math::floor(
			static_cast<float>(STR_) *
			(0.03f +
			 0.05f * static_cast<float>(pointsInTalent(Talent::STRONGMAN)))));
	}

	return STR_ + strBonus;
}

// ---------------------------------------------------------------------------
// Save (:294-352).
// ---------------------------------------------------------------------------

void Hero::storeInBundle(spd::Bundle& bundle) const {
	Char::storeInBundle(bundle);

	bundle.putEnum(CLASS, HERO_CLASS_NAMES, static_cast<int>(heroClass));
	bundle.putEnum(SUBCLASS, HERO_SUB_CLASS_NAMES, static_cast<int>(subClass));

	// Java: bundle.put(ABILITY, armorAbility); -- Bundle::put writes nothing
	// for a null Bundlable, exactly Java's org.json put(key, null).
	if (armorAbility != nullptr) {
		bundle.putBundlable(ABILITY, armorAbility.get());
	}

	// Java: Talent.storeTalentsInBundle(bundle, this) (:1146-1167). Java's
	// method clamps over-max points back into the hero's map; Bundlable's
	// store is const here, so the mutation is an explicit const_cast, not a
	// dropped side effect (Talent.cpp).
	talent::storeTalentsInBundle(bundle, const_cast<Hero&>(*this));

	bundle.putInt(ATTACK, attackSkill_);
	bundle.putInt(DEFENSE, defenseSkill_);

	bundle.putInt(STRENGTH, STR_);
	// Java (:320-321): the bonus is stored for previewing runs.
	bundle.putInt(STR_BONUS, STR() - STR_);

	bundle.putInt(LEVEL, lvl);
	bundle.putInt(EXPERIENCE, exp);

	bundle.putInt(HTBOOST, HTBoost);

	belongings.storeInBundle(bundle);
}

void Hero::restoreFromBundle(spd::Bundle& bundle) {
	// Java reads these three BEFORE super (:334-337).
	lvl = bundle.getInt(LEVEL);
	exp = bundle.getInt(EXPERIENCE);
	HTBoost = bundle.getInt(HTBOOST);

	Char::restoreFromBundle(bundle);

	heroClass = static_cast<HeroClass>(
		bundle.getEnum(CLASS, HERO_CLASS_NAMES, HERO_CLASS_COUNT));
	subClass = static_cast<HeroSubClass>(
		bundle.getEnum(SUBCLASS, HERO_SUB_CLASS_NAMES, HERO_SUB_CLASS_COUNT));

	// Java: armorAbility = (ArmorAbility)bundle.get(ABILITY); (:335). A real
	// ability object aborts in Bundle::get (the concrete class is unported);
	// a missing/null entry leaves the slot empty, exactly Java.
	if (bundle.contains(ABILITY)) {
		armorAbility = spd::Ref<abilities::ArmorAbility>(
			static_cast<abilities::ArmorAbility*>(bundle.get(ABILITY)));
	}

	// Java: Talent.restoreTalentsFromBundle(bundle, this) (:336).
	talent::restoreTalentsFromBundle(bundle, *this);

	attackSkill_ = bundle.getInt(ATTACK);
	defenseSkill_ = bundle.getInt(DEFENSE);

	STR_ = bundle.getInt(STRENGTH);

	belongings.restoreFromBundle(bundle);
}

// Java: public static void preview(GamesInProgress.Info info, Bundle bundle)
// (:354-365) -- LOUD STUB; GamesInProgress.Info is unported, so the parameter
// is reduced to the bundle.
void Hero::preview(spd::Bundle& bundle) {
	(void)bundle;
	unportedMethod("Hero::preview",
	               "GamesInProgress::Info, Char, HeroClass, HeroSubClass and "
	               "Belongings::preview");
}

// ---------------------------------------------------------------------------
// Talents (:367-420).
// ---------------------------------------------------------------------------

bool Hero::hasTalent(Talent talent) const {
	return pointsInTalent(talent) > 0;
}

// Java (:371-379): the first tier map that lists the talent wins.
int32_t Hero::pointsInTalent(Talent talent) const {
	for (int32_t i = 0; i < talents.size(); ++i) {
		const spd::LinkedHashMap<Talent, int32_t>& tier = talents.get(i);
		for (const Talent f : tier.keySet()) {
			if (f == talent) return tier.get(f);
		}
	}
	return 0;
}

// Java (:381-389): the Java loop increments the talent in EVERY tier that
// lists it (only one ever does), then runs the upgrade hook.
void Hero::upgradeTalent(Talent talent) {
	for (int32_t i = 0; i < talents.size(); ++i) {
		spd::LinkedHashMap<Talent, int32_t>& tier = talents.get(i);
		for (const Talent f : tier.keySet()) {
			if (f == talent) tier.put(talent, tier.get(talent) + 1);
		}
	}
	talent::onTalentUpgraded(*this, talent);
}

// Java (:391-397).
int32_t Hero::talentPointsSpent(int32_t tier) const {
	int32_t total = 0;
	for (const int32_t i : talents.get(tier - 1).values()) {
		total += i;
	}
	return total;
}

// Java (:399-407).
int32_t Hero::talentPointsAvailable(int32_t tier) const {
	const int32_t* const thresholds = talent::TALENT_TIER_LEVEL_THRESHOLDS;
	if (lvl < (thresholds[tier] - 1) ||
	    (tier == 3 && subClass == HeroSubClass::NONE) ||
	    (tier == 4 && armorAbility == nullptr)) {
		return 0;
	} else if (lvl >= thresholds[tier + 1]) {
		return thresholds[tier + 1] - thresholds[tier] -
		       talentPointsSpent(tier) + bonusTalentPoints(tier);
	} else {
		return 1 + lvl - thresholds[tier] - talentPointsSpent(tier) +
		       bonusTalentPoints(tier);
	}
}

// Java (:409-419). The Divine Inspiration tracker is unported: with one
// attached the isBoosted() read cannot be answered, so it refuses; otherwise
// Java's answer is 0.
int32_t Hero::bonusTalentPoints(int32_t tier) const {
	const int32_t* const thresholds = talent::TALENT_TIER_LEVEL_THRESHOLDS;
	if (lvl < (thresholds[tier] - 1) ||
	    (tier == 3 && subClass == HeroSubClass::NONE) ||
	    (tier == 4 && armorAbility == nullptr)) {
		return 0;
	}
	if (buff("com.shatteredpixel.shatteredpixeldungeon.items.potions."
	         "exotic.PotionOfDivineInspiration$DivineInspirationTracker") !=
	    nullptr) {
		unportedMethod("Hero::bonusTalentPoints",
		               "PotionOfDivineInspiration$DivineInspirationTracker");
	}
	return 0;
}

// ---------------------------------------------------------------------------
// Identity (:422-424).
// ---------------------------------------------------------------------------

spd::String Hero::className() const {
	// Java: subClass == null || subClass == NONE ? heroClass.title() :
	// subClass.title(). A C++ enum cannot be null; NONE is the rest.
	if (subClass == HeroSubClass::NONE) {
		return heroClassTitle(heroClass);
	}
	return heroSubClassTitle(subClass);
}

// ---------------------------------------------------------------------------
// Time (:822-842). Public shadows of Char's protected members, exactly like
// the Java overrides.
// ---------------------------------------------------------------------------

void Hero::spend(float time) {
	Char::spend(time);
}

void Hero::spendConstant(float time) {
	Char::spendConstant(time);
}

void Hero::spendAndNextConstant(float time) {
	busy();
	spendConstant(time);
	next();
}

void Hero::spendAndNext(float time) {
	busy();
	spend(time);
	next();
}

// ---------------------------------------------------------------------------
// The turn (:844-1041).
// ---------------------------------------------------------------------------

void Hero::busy() {
	ready_ = false;
}

void Hero::next() {
	// Java: @Override public void next() { if (isAlive()) super.next(); }
	// SHADOW: Actor::next() is not virtual, so calls through Actor* skip this
	// guard (see Hero.h).
	if (isAlive()) {
		Actor::next();
	}
}

bool Hero::isAlive() const {
	// Java (:2328-2338): a Berserk buff can keep a 0-HP hero alive. Berserk
	// is unported; a non-null one refuses, and with none the answer is
	// HP > 0 (Char::isAlive).
	if (HP <= 0) {
		if (buff(kBerserk) != nullptr) {
			unportedMethod("Hero::isAlive(Berserk)", "Berserk");
		}
		return false;
	}
	return Char::isAlive();
}

void Hero::interrupt() {
	if (isAlive() && curAction != nullptr &&
	    ((curAction->type() == HeroAction::Type::MOVE &&
	      static_cast<HeroAction::Move*>(curAction.get())->dst != pos) ||
	     curAction->type() == HeroAction::Type::LVL_TRANSITION)) {
		lastAction = curAction;
	}
	curAction = nullptr;
	// Java: GameScene.resetKeyHold(); -- UI input only, no headless state.
	resting = false;
}

void Hero::resume() {
	curAction = lastAction;
	lastAction = nullptr;
	damageInterrupt = false;
	next();
}

// Java: private void ready() (:948-994).
void Hero::ready() {
	// Java: if (sprite.looping()) sprite.idle(); -- CharSprite unported. The
	// headless no-sprite case skips the visual; a non-null sprite refuses.
	if (sprite != nullptr) {
		unportedMethod("Hero::ready(sprite)", "CharSprite");
	}
	curAction = nullptr;
	damageInterrupt = true;
	waitOrPickup = false;
	ready_ = true;
	canSelfTrample_ = true;

	// Java: AttackIndicator.updateState(); GameScene.ready(); -- UI-only,
	// no headless state.
	//
	// Java (:961-993): the VaultLevel injury warning needs VaultLevel,
	// SPDSettings, Statistics, WndOptions, ImpSprite and
	// ShatteredPixelDungeon. No VaultLevel can exist in this build (no level
	// subclass is ported), so the branch is unreachable and documented here
	// instead of half-ported.
}

bool Hero::act() {
	levels::Level& level = requireLevel();

	// Java: fieldOfView = Dungeon.level.heroFOV; (:848)
	fieldOfView = level.heroFOV;

	if (buff(kEndureTracker) != nullptr) {
		unportedMethod("Hero::act(Endure)", "Endure$EndureTracker");
	}

	if (!ready_) {
		// Java: a full observe unless resting with neither MindVision nor
		// Awareness.
		if (!resting || buff(kMindVision) != nullptr ||
		    buff(kAwareness) != nullptr) {
			Dungeon::observe();  // loud stub (Dungeon.cpp)
		} else {
			level.updateFieldOfView(*this, fieldOfView);
			// Java's fieldOfView IS Dungeon.level.heroFOV (one array); the
			// port's BoolArray is a value, so the write-back restores the
			// aliasing for every later reader of heroFOV.
			level.heroFOV = fieldOfView;
		}
	}

	checkVisibleMobs();

	if (buff(kTalismanForesight) != nullptr) {
		unportedMethod("Hero::act(TalismanOfForesight)",
		               "TalismanOfForesight$Foresight");
	}

	// Java: BuffIndicator.refreshHero(); BuffIndicator.refreshBoss(); --
	// rendering-only, no headless state.

	if (paralysed > 0) {
		curAction = nullptr;
		spendAndNext(Actor::TICK);
		return false;
	}

	bool actResult;
	if (curAction == nullptr) {
		if (resting) {
			spendConstant(TIME_TO_REST);
			next();
		} else {
			ready();
		}

		// Java (:889-896): process search buffs when the level just loaded.
		if (Actor::now() == 0.0f) {
			if (buff(kForesight) != nullptr) {
				search(false);
			} else if (buff(kTalismanForesight) != nullptr) {
				unportedMethod("Hero::act(load-time foresight)",
				               "TalismanOfForesight$Foresight");
			}
		}

		actResult = false;
	} else {
		resting = false;
		ready_ = false;

		switch (curAction->type()) {
		case HeroAction::Type::MOVE:
			actResult =
				actMove(*static_cast<HeroAction::Move*>(curAction.get()));
			break;
		case HeroAction::Type::INTERACT:
			actResult = actInteract(
				*static_cast<HeroAction::Interact*>(curAction.get()));
			break;
		case HeroAction::Type::BUY:
			actResult =
				actBuy(*static_cast<HeroAction::Buy*>(curAction.get()));
			break;
		case HeroAction::Type::PICKUP:
			actResult = actPickUp(
				*static_cast<HeroAction::PickUp*>(curAction.get()));
			break;
		case HeroAction::Type::OPEN_CHEST:
			actResult = actOpenChest(
				*static_cast<HeroAction::OpenChest*>(curAction.get()));
			break;
		case HeroAction::Type::UNLOCK:
			actResult =
				actUnlock(*static_cast<HeroAction::Unlock*>(curAction.get()));
			break;
		case HeroAction::Type::MINE:
			actResult =
				actMine(*static_cast<HeroAction::Mine*>(curAction.get()));
			break;
		case HeroAction::Type::LVL_TRANSITION:
			actResult = actTransition(
				*static_cast<HeroAction::LvlTransition*>(curAction.get()));
			break;
		case HeroAction::Type::ATTACK:
			actResult = actAttack(
				*static_cast<HeroAction::Attack*>(curAction.get()));
			break;
		case HeroAction::Type::ALCHEMY:
			actResult = actAlchemy(
				*static_cast<HeroAction::Alchemy*>(curAction.get()));
			break;
		default:
			// Java's trailing `else actResult = false;`
			actResult = false;
			break;
		}
	}

	return actResult;
}

// Java: public Char attackTarget() (:1512-1514).
Char* Hero::attackTarget() {
	return attackTarget_;
}

// Java: private boolean actMove(HeroAction.Move action) (:1025-1041).
bool Hero::actMove(HeroAction::Move& action) {
	if (getCloser(action.dst)) {
		canSelfTrample_ = false;
		return true;
	} else if (pos == action.dst && canSelfTrample()) {
		// Hero moves in place if there is grass to trample.
		canSelfTrample_ = false;
		requireLevel().pressCell(pos);
		spendAndNext(1.0f / speed());
		return false;
	} else {
		ready();
		return false;
	}
}

// Java: public boolean canSelfTrample() (:1015-1023).
bool Hero::canSelfTrample() {
	if (!canSelfTrample_ || rooted || flying) return false;
	levels::Level& level = requireLevel();
	return level.map[static_cast<size_t>(pos)] == levels::Terrain::HIGH_GRASS ||
	       (heroClass != HeroClass::HUNTRESS &&
	        level.map[static_cast<size_t>(pos)] ==
	            levels::Terrain::FURROWED_GRASS) ||
	       level.plants.get(pos) != nullptr;
}

// Java: private boolean getCloser(final int target) (:1819-1930).
//
// Headless port of the decision logic. Refused branches (each guarded, so the
// representable world is Java-exact): PixelScene.shake (rendering-only),
// walkingToVisibleTrapInFog (always false: handle() is unported), GreaterHaste,
// Chasm (pit), Levitation.detachesWithinDelay, Momentum, and the sprite move.
bool Hero::getCloser(int32_t target) {
	levels::Level& level = requireLevel();

	if (target == pos) return false;

	if (rooted) {
		// Java: PixelScene.shake(1, 1f); -- rendering-only.
		return false;
	}

	int32_t step = -1;

	if (level.adjacent(pos, target)) {
		path.clear();  // Java: path = null (empty is the port's null)

		if (Actor::findChar(target) == nullptr) {
			if (target < 0 || target >= level.length()) {
				// Java indexes passable[target] unchecked.
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Hero::getCloser(): target %d is outside the level",
					target);
			}
			if (level.passable[static_cast<size_t>(target)] ||
			    level.avoid[static_cast<size_t>(target)]) {
				step = target;
			}
			if (walkingToVisibleTrapInFog &&
			    level.traps.get(target) != nullptr) {
				// Java reads trap.visible && trap.active; Trap is unported.
				unportedMethod("Hero::getCloser(visible trap)", "Trap");
			}
		}
	} else {
		bool newPath = false;
		if (path.isEmpty() || !level.adjacent(pos, path.getFirst())) {
			newPath = true;
		} else if (path.getLast() != target) {
			newPath = true;
		} else {
			const int32_t first = path.get(0);
			if (first < 0 || first >= level.length()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Hero::getCloser(): path cell %d is outside the level",
					first);
			}
			if (!level.passable[static_cast<size_t>(first)] ||
			    Actor::findChar(first) != nullptr) {
				newPath = true;
			}
		}

		if (newPath) {
			const int32_t len = level.length();
			const utils::BoolArray& p = level.passable;
			const utils::BoolArray& v = level.visited;
			const utils::BoolArray& m = level.mapped;
			utils::BoolArray passable(static_cast<size_t>(len), 0);
			for (int32_t i = 0; i < len; i++) {
				passable[static_cast<size_t>(i)] =
					p[static_cast<size_t>(i)] &&
					(v[static_cast<size_t>(i)] ||
					 m[static_cast<size_t>(i)]);
			}

			const std::optional<utils::PathFinder::Path> newpath =
				Dungeon::findPath(*this, target, passable, fieldOfView,
				                  true);
			if (newpath.has_value() && !path.isEmpty() &&
			    newpath->size() > 2 * path.size()) {
				path.clear();  // Java: path = null
			} else {
				path = newpath.value_or(utils::PathFinder::Path());
			}
		}

		if (path.isEmpty()) return false;  // Java: if (path == null)
		step = path.removeFirst();
	}

	if (step != -1) {
		// Java: GreaterHaste grants delay = 0 and is spent after the pit
		// check; the buff is unported, so a non-null one refuses.
		if (buff(kGreaterHaste) != nullptr) {
			unportedMethod("Hero::getCloser(GreaterHaste)", "GreaterHaste");
		}

		if (level.pit[static_cast<size_t>(step)] &&
		    !level.solid[static_cast<size_t>(step)]) {
			if (!flying) {
				// Java: Chasm.heroJump/heroFall.
				unportedMethod("Hero::getCloser(Chasm)", "Chasm");
			} else if (buff(kLevitation) != nullptr) {
				// Java: Levitation.detachesWithinDelay(delay / speed()).
				unportedMethod("Hero::getCloser(Levitation)",
				               "Levitation::detachesWithinDelay");
			}
		}

		if (subClass == HeroSubClass::FREERUNNER) {
			// Java: Buff.affect(this, Momentum.class).gainStack().
			unportedMethod("Hero::getCloser(Momentum)", "Momentum");
		}

		const int32_t oldPos = pos;
		move(step);
		// Java: sprite.move(oldPos, pos); -- CharSprite unported.
		if (sprite != nullptr) {
			unportedMethod("Hero::getCloser(sprite.move)", "CharSprite");
		}
		(void)oldPos;

		spend(1.0f / speed());

		search(false);

		return true;
	}

	return false;
}

// ---------------------------------------------------------------------------
// The remaining curAction handlers (:1043-1467) -- LOUD STUBS.
// ---------------------------------------------------------------------------

bool Hero::actInteract(HeroAction::Interact& action) {
	(void)action;
	unportedMethod("Hero::actInteract",
	               "Char::canInteract/canInteract, NPC dialogue and windows");
}

bool Hero::actBuy(HeroAction::Buy& action) {
	(void)action;
	unportedMethod("Hero::actBuy", "Heap, Item and WndTradeItem");
}

bool Hero::actPickUp(HeroAction::PickUp& action) {
	(void)action;
	unportedMethod("Hero::actPickUp", "Heap, Item and GameScene");
}

bool Hero::actOpenChest(HeroAction::OpenChest& action) {
	(void)action;
	unportedMethod("Hero::actOpenChest", "Heap, Item, keys and GameScene");
}

bool Hero::actUnlock(HeroAction::Unlock& action) {
	(void)action;
	unportedMethod("Hero::actUnlock", "keys, SkeletonKey, Level and GLog");
}

bool Hero::actMine(HeroAction::Mine& action) {
	(void)action;
	unportedMethod("Hero::actMine", "MiningLevel, Pickaxe, Level and GameScene");
}

bool Hero::actTransition(HeroAction::LvlTransition& action) {
	(void)action;
	unportedMethod("Hero::actTransition",
	               "LevelTransition, Level::activateTransition and "
	               "PixelScene");
}

bool Hero::actAttack(HeroAction::Attack& action) {
	(void)action;
	unportedMethod("Hero::actAttack",
	               "the combat family, Char::canAttack, talents, buffs and "
	               "CharSprite");
}

bool Hero::actAlchemy(HeroAction::Alchemy& action) {
	(void)action;
	unportedMethod("Hero::actAlchemy", "AlchemyScene and items");
}

// ---------------------------------------------------------------------------
// Visible enemies (:1726-1815).
// ---------------------------------------------------------------------------

int32_t Hero::visibleEnemies() const {
	return visibleEnemies_.size();
}

spd::Ref<mobs::Mob> Hero::visibleEnemy(int32_t index) const {
	const int32_t n = visibleEnemies_.size();
	if (n == 0) {
		// Java: index % 0 -> ArithmeticException.
		spd::throwJavaException("ArithmeticException",
		                        "Hero::visibleEnemy(): no visible enemies");
	}
	const int32_t i = index % n;
	if (i < 0 || i >= n) {
		spd::throwJavaException("IndexOutOfBoundsException",
		                        "Hero::visibleEnemy(%d), size %d", index, n);
	}
	return visibleEnemies_.get(i);
}

spd::ArrayList<spd::Ref<mobs::Mob>> Hero::getVisibleEnemies() const {
	return visibleEnemies_;
}

// Java: public void checkVisibleMobs() (:1726-1803).
//
// Ported for the representable state -- no mobs, or mobs outside the field of
// view. Every branch that needs an unported class refuses:
//   * a visible mob's target selection needs QuickSlotButton.autoAim or
//     Ballistica (:1744-1757), and it is entered for every visible enemy;
//   * a visible mob's landmark needs Notes (:1733-1735);
//   * blob landmarks need Blob (:1778-1802).
void Hero::checkVisibleMobs() {
	levels::Level& level = requireLevel();

	spd::ArrayList<spd::Ref<mobs::Mob>> visible;
	bool newMob = false;

	for (const spd::Ref<mobs::Mob>& m : level.mobs.toArray()) {
		if (fovAt(m->pos) && m->landmark() != nullptr) {
			unportedMethod("Hero::checkVisibleMobs(landmark)", "Notes");
		}

		if (fovAt(m->pos) && m->alignment == Alignment::ENEMY) {
			visible.add(m);
			if (!visibleEnemies_.contains(m)) {
				newMob = true;
			}

			// Java (:1744-1757): both sides of the target-selection
			// condition need unported classes (QuickSlotButton.autoAim
			// for a normally-seen mob, Ballistica for a mind-visioned
			// one), and the Snake/Document block follows it.
			unportedMethod(
				"Hero::checkVisibleMobs(target)",
				"QuickSlotButton, Ballistica, Snake and Document");
		}
	}

	// Java: Char lastTarget = QuickSlotButton.lastTarget; if (target != null
	// && ...) QuickSlotButton.target(target); -- the target branch above
	// never returns, so `target` is always null here, exactly as in Java.

	if (newMob) {
		if (resting) {
			Dungeon::observe();
		}
		interrupt();
	}

	visibleEnemies_ = visible;

	if (!level.blobs.isEmpty()) {
		unportedMethod("Hero::checkVisibleMobs(blob landmarks)", "Blob");
	}
}

// ---------------------------------------------------------------------------
// Experience (:2022-2128).
// ---------------------------------------------------------------------------

// Java: public void earnExp(int exp, Class source) (:2022-2120).
//
// The exp/level loop is real. The buff tails, the talent furrow counters and
// the level-up UI tail refuse when their unported dependency would be touched.
void Hero::earnExp(int32_t amount, const char* sourceClassName) {
	// xp granted by the ascension challenge is only for on-exp gain effects
	if (sourceClassName == nullptr ||
	    std::strcmp(sourceClassName, kAscensionChallenge) != 0) {
		exp += amount;
	}
	const float percent =
		static_cast<float>(amount) / static_cast<float>(maxExp());

	// Java (:2030-2043): artifact/buff charge gains.
	if (buff(kEtherealChainsChainsRecharge) != nullptr) {
		unportedMethod("Hero::earnExp(EtherealChains)",
		               "EtherealChains$chainsRecharge");
	}
	if (buff(kHornOfPlentyHornRecharge) != nullptr) {
		unportedMethod("Hero::earnExp(HornOfPlenty)",
		               "HornOfPlenty$hornRecharge");
	}
	if (buff(kAlchemistsToolkitKitEnergy) != nullptr) {
		unportedMethod("Hero::earnExp(AlchemistsToolkit)",
		               "AlchemistsToolkit$kitEnergy");
	}
	if (buff(kMasterThievesArmbandThievery) != nullptr) {
		unportedMethod("Hero::earnExp(MasterThievesArmband)",
		               "MasterThievesArmband$Thievery");
	}
	if (buff(kBerserk) != nullptr) {
		unportedMethod("Hero::earnExp(Berserk)", "Berserk");
	}

	if (sourceClassName == nullptr ||
	    std::strcmp(sourceClassName, kPotionOfExperience) != 0) {
		// Java (:2046-2048): every carried item gains the exp share. Fully
		// ported -- Item::onHeroGainExp is a virtual with its base no-op.
		for (Belongings::ItemIterator it = belongings.iterator();
		     it.hasNext();) {
			it.next()->onHeroGainExp(percent, this);
		}
		// Java (:2049-2066): three talent furrow counters.
		// Java (:2049-2055): the rejuvenating-steps furrow counter is ported
		// (Talent.h), so this part is real.
		if (buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
		         "RejuvenatingStepsFurrow") != nullptr) {
			const spd::Ref<buffs::Buff> furrow = buff(
				"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
				"Talent$RejuvenatingStepsFurrow");
			const spd::Ref<talent::RejuvenatingStepsFurrow> counter =
				std::static_pointer_cast<talent::RejuvenatingStepsFurrow>(
					furrow);
			counter->countDown(percent * 200.0f);
			if (counter->count() <= 0.0f) {
				counter->detach();
			}
		}
		if (buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist.ElementalStrike$ElementalStrikeFurrowCounter") !=
		    nullptr) {
			unportedMethod("Hero::earnExp(ElementalStrikeFurrowCounter)",
			               "ElementalStrike$ElementalStrikeFurrowCounter");
		}
		if (buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HallowedGround$HallowedFurrowTracker") !=
		    nullptr) {
			unportedMethod("Hero::earnExp(HallowedFurrowTracker)",
			               "HallowedGround$HallowedFurrowTracker");
		}
	}

	bool levelUp = false;
	while (exp >= maxExp()) {
		exp -= maxExp();

		// Java (:2073-2076): the counter is detached only at WAND_PRESERVATION
		// level 2; the talent state is real now.
		if (buff(kWandPreservationCounter) != nullptr &&
		    pointsInTalent(Talent::WAND_PRESERVATION) == 2) {
			buff(kWandPreservationCounter)->detach();
		}

		if (lvl < MAX_LEVEL) {
			lvl++;
			levelUp = true;

			if (buff(kElixirHTBoost) != nullptr) {
				unportedMethod("Hero::earnExp(ElixirOfMight)",
				               "ElixirOfMight$HTBoost");
			}

			updateHT(true);
			attackSkill_++;
			defenseSkill_++;
		} else {
			// Java: Buff.prolong(Bless), exp = 0, GLog, Sample.
			exp = 0;
			unportedMethod("Hero::earnExp(level cap)",
			               "Bless, GLog and Sample");
		}
	}

	if (levelUp) {
		// Java (:2103-2114): the GLog/CharSprite block runs only with a
		// sprite; headless it is skipped exactly like Java's null check.
		if (sprite != nullptr) {
			unportedMethod("Hero::earnExp(level-up sprite)",
			               "CharSprite, GLog, StatusPane and WndHero");
		}
		items::Item::updateQuickslot();
		unportedMethod("Hero::earnExp(level-up tail)",
		               "Badges::validateLevelReached");
	}
}

int32_t Hero::maxExp() const {
	return maxExp(lvl);
}

int32_t Hero::maxExp(int32_t lvl) {
	return 5 + lvl * 5;
}

// ---------------------------------------------------------------------------
// Char overrides that are LOUD STUBS (see Hero.h).
// ---------------------------------------------------------------------------

int32_t Hero::attackSkill(Char* target) {
	(void)target;
	unportedMethod("Hero::attackSkill",
	               "rings, talents, MissileWeapon, Scimitar, RingOfForce and "
	               "MonkEnergy");
}

int32_t Hero::defenseSkill(Char* enemy) {
	(void)enemy;
	unportedMethod("Hero::defenseSkill",
	               "Combo, RoundShield, RingOfEvasion, talents, Quarterstaff "
	               "and Stone");
}

int32_t Hero::drRoll() {
	unportedMethod("Hero::drRoll",
	               "Armor, Weapon, RingOfForce and HoldFast");
}

int32_t Hero::damageRoll() {
	unportedMethod("Hero::damageRoll",
	               "KindOfWeapon, RingOfForce, MeleeWeapon, PhysicalEmpower, "
	               "talents and Recharging");
}

int32_t Hero::defenseProc(Char* enemy, int32_t damage) {
	(void)enemy;
	(void)damage;
	unportedMethod("Hero::defenseProc", "the combat family and buffs");
}

bool Hero::canSurpriseAttack() {
	unportedMethod("Hero::canSurpriseAttack",
	               "KindOfWeapon, Weapon, RingOfForce and Flail");
}

// Java: public float speed() (:721-749).
//
// SEAM, not a blind stub: every unported factor is guarded, and with no ring,
// no armor and none of the buffs attached the result is Java's exactly.
float Hero::speed() {
	float speed = Char::speed();

	// Java: speed *= RingOfHaste.speedMultiplier(this); -- with no ring the
	// multiplier is exactly 1.
	if (belongings.ring() != nullptr) {
		unportedMethod("Hero::speed(RingOfHaste)", "RingOfHaste");
	}

	if (belongings.armor() != nullptr) {
		unportedMethod("Hero::speed(armor)", "Armor::speedFactor");
	}

	// Java (:732-738): Momentum also drives HeroSprite.sprint.
	if (buff(kMomentum) != nullptr) {
		unportedMethod("Hero::speed(Momentum)", "Momentum and HeroSprite");
	}

	if (buff(kNaturesPowerTracker) != nullptr) {
		unportedMethod("Hero::speed(NaturesPower)",
		               "NaturesPower$naturesPowerTracker");
	}

	// Java: AscensionChallenge.modifyHeroSpeed(speed) -- identity when the
	// challenge buff is absent.
	if (buff(kAscensionChallenge) != nullptr) {
		unportedMethod("Hero::speed(AscensionChallenge)",
		               "AscensionChallenge::modifyHeroSpeed");
	}

	return speed;
}

void Hero::onAttackComplete() {
	unportedMethod("Hero::onAttackComplete",
	               "attack, AttackIndicator, Mimic, Invisibility, Combo, Sai "
	               "and attackDelay");
}

void Hero::onOperateComplete() {
	unportedMethod("Hero::onOperateComplete",
	               "keys, Notes, Level::set, SkeletonKey, GLog and buffs");
}

// Java: public boolean search(boolean intentional) (:2502-2651) -- LOUD STUB.
bool Hero::search(bool intentional) {
	(void)intentional;
	unportedMethod("Hero::search",
	               "talents, Foresight/TalismanOfForesight, traps, GameScene "
	               "and ScrollOfMagicMapping");
}

void Hero::die() {
	unportedMethod("Hero::die",
	               "Bones, Badges, Ankh, WndResurrect, the combat tail and the "
	               "sprite");
}

void Hero::reallyDie(const char* causeClassName) {
	(void)causeClassName;
	unportedMethod("Hero::reallyDie",
	               "Bones, Badges, GamesInProgress and the rankings");
}

void Hero::resurrect() {
	unportedMethod("Hero::resurrect",
	               "live(), MagicalHolster, LostInventory, Invisibility and "
	               "item activation");
}

void Hero::live() {
	unportedMethod("Hero::live", "Regeneration, Hunger and Buff::detach");
}

// ---------------------------------------------------------------------------
// Methods Hero.java overrides on Char members the port has no base
// declaration for -- LOUD STUBS with reduced signatures.
// ---------------------------------------------------------------------------

int32_t Hero::attackProc(Char* enemy, int32_t damage) {
	(void)enemy;
	(void)damage;
	unportedMethod("Hero::attackProc",
	               "RingOfForce, KindOfWeapon, enchantments and buffs");
}

int32_t Hero::glyphLevel(const char* glyphClassName) {
	(void)glyphClassName;
	unportedMethod("Hero::glyphLevel", "Armor::Glyph and talents");
}

void Hero::damage(int32_t dmg, const char* srcClassName) {
	(void)dmg;
	(void)srcClassName;
	unportedMethod("Hero::damage",
	               "Char::damage, the src instanceof hierarchy, buffs, "
	               "Ankh and GameScene");
}

spd::String Hero::defenseVerb() {
	unportedMethod("Hero::defenseVerb",
	               "Combo, Monk, RoundShield, BuffIndicator, Sample and "
	               "Messages");
}

void Hero::hitSound(float pitch) {
	(void)pitch;
	unportedMethod("Hero::hitSound", "RingOfForce, KindOfWeapon and Sample");
}

bool Hero::blockSound(float pitch) {
	(void)pitch;
	unportedMethod("Hero::blockSound",
	               "Belongings weapon, Armor::defenseFactor and Sample");
}

float Hero::attackDelay() {
	unportedMethod("Hero::attackDelay",
	               "Talent, RingOfForce, RingOfFuror, Scimitar, Weapon and "
	               "belongings");
}

bool Hero::shoot(Char* enemy, items::KindOfWeapon* wep) {
	(void)enemy;
	(void)wep;
	unportedMethod("Hero::shoot",
	               "MissileWeapon (reduced to KindOfWeapon), attack, "
	               "Invisibility, Combo and Sai");
}

// ---------------------------------------------------------------------------
// Rest (:1516-1532).
// ---------------------------------------------------------------------------

void Hero::rest(bool fullRest) {
	spendAndNextConstant(TIME_TO_REST);

	// Java: the HOLD_FAST and PATIENT_STRIKE talent blocks.
	if (hasTalent(Talent::HOLD_FAST)) {
		// Java: if (heroClass != WARRIOR || buff(WarriorShield) != null)
		// Buff.affect(this, HoldFast.class).pos = pos;
		unportedMethod("Hero::rest(HOLD_FAST)", "HoldFast and BrokenSeal");
	}
	if (hasTalent(Talent::PATIENT_STRIKE)) {
		// Java: Buff.affect(Dungeon.hero, PatientStrikeTracker.class).pos =
		// Dungeon.hero.pos; -- the tracker is ported (Talent.h), Dungeon.hero
		// is Java's dereference (NPE when absent).
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"Hero::rest(): Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.pos, Hero.java:1524)");
		}
		buffs::Buff::affect<talent::PatientStrikeTracker>(
			Dungeon::hero, "com.shatteredpixel.shatteredpixeldungeon.actors."
		                   "hero.Talent$PatientStrikeTracker")
			->pos = Dungeon::hero->pos;
	}

	if (!fullRest) {
		if (sprite != nullptr) {
			unportedMethod("Hero::rest(wait status)", "CharSprite");
		}
	}
	resting = fullRest;
}

// ---------------------------------------------------------------------------
// Helpers.
// ---------------------------------------------------------------------------

levels::Level& Hero::requireLevel() {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "Hero::requireLevel(): Dungeon.level is null");
	}
	return *Dungeon::level;
}

bool Hero::fovAt(int32_t cell) const {
	if (cell < 0 || static_cast<size_t>(cell) >= fieldOfView.size()) {
		// Java would AIOOBE (or NPE on a null array).
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Hero::fovAt(%d): fieldOfView has %d entries", cell,
			static_cast<int>(fieldOfView.size()));
	}
	return fieldOfView[static_cast<size_t>(cell)] != 0;
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
