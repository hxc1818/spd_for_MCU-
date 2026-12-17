// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.WarpBeacon (SPN v4.0.3), implementation. WarpBeacon.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WarpBeacon.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace mage {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WarpBeacon";
const char* const kWarpBeaconTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WarpBeacon$WarpBeaconTracker";

// Java: public static final String POS/DEPTH/BRANCH = "pos"/"depth"/"branch"
// (:252-254).
const char* const POS = "pos";
const char* const DEPTH = "depth";
const char* const BRANCH = "branch";

Hero& requireHero(const char* where) {
	if (!Dungeon::hero) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool flagAt(const watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

int32_t pathDistanceAt(int32_t pos, const char* where) {
	if (pos < 0 ||
	    static_cast<size_t>(pos) >= watabou::utils::PathFinder::distance.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(
			                        watabou::utils::PathFinder::distance
				                        .size()));
	}
	return watabou::utils::PathFinder::distance[static_cast<size_t>(pos)];
}

}  // namespace

// Java's instance initializer (:233-235).
WarpBeaconTracker::WarpBeaconTracker() {
	revivePersists = true;
}

// Java (:243-250). CellEmitter/MagicMissile particles are unported; the
// emitter-off branch is real (the field is only ever set by the refused
// branch, so it stays null in this build).
void WarpBeaconTracker::fx(bool on) {
	if (on && depth == Dungeon::depth) {
		items::unportedMethod("WarpBeacon$WarpBeaconTracker::fx",
		                      "CellEmitter and MagicMissile.WardParticle");
	} else if (e != nullptr) {
		e->on = false;
	}
}

// Java (:252-270).
void WarpBeaconTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putInt(POS, pos);
	bundle.putInt(DEPTH, depth);
	bundle.putInt(BRANCH, branch);
}

void WarpBeaconTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	pos = bundle.getInt(POS);
	depth = bundle.getInt(DEPTH);
	branch = bundle.getInt(BRANCH);
}

const char* WarpBeaconTracker::javaClassName() const {
	return kWarpBeaconTracker;
}

bool WarpBeaconTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kWarpBeaconTracker) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* WarpBeaconTracker::messageClass() const {
	static const messages::MessageClass kChain{kWarpBeaconTracker,
	                                            buffs::Buff::messageClass()};
	return &kChain;
}

// Java's instance initializer (:59-61).
WarpBeacon::WarpBeacon() {
	baseChargeUse = 35.0f;
}

// Java (:63-70). Java dereferences Dungeon.hero directly.
spd::String WarpBeacon::targetingPrompt() {
	Hero& hero = requireHero("WarpBeacon::targetingPrompt");
	if (hero.buff(kWarpBeaconTracker) == nullptr &&
	    hero.hasTalent(Talent::REMOTE_BEACON)) {
		return messages::Messages::get(messageClass(), "prompt");
	}
	return ArmorAbility::targetingPrompt();
}

// Java (:72-75). A SHADOW: ArmorAbility::targetedPos is non-virtual in this
// port (see WarpBeacon.h).
int32_t WarpBeacon::targetedPos(Char& user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:77-229).
void WarpBeacon::activate(items::armor::ClassArmor& armor, Hero& hero,
                          int32_t target) {
	(void)armor;  // only the refused window flow below would touch it.

	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target < 0) {
		return;
	}

	if (hero.buff(kWarpBeaconTracker) != nullptr) {
		// Java: GameScene.show(new WndOptions(...) { onSelect(index) {
		//   index 0: depth gate, charge math, armor.charge (ClassArmor),
		//            ScrollOfTeleportation.appear, Pushing,
		//            Dungeon.observe, GameScene.updateFog,
		//            hero.checkVisibleMobs, AttackIndicator.updateState,
		//            or the InterlevelScene return;
		//   index 1: hero.buff(WarpBeaconTracker.class).detach();
		// }}).
		// The dialog is interactive UI and its callback needs the unported
		// classes named above.
		items::unportedMethod(
			"WarpBeacon::activate(beacon window)",
			"the WndOptions onSelect flow: ClassArmor, InterlevelScene, "
			"Pushing and AttackIndicator");
	} else {
		levels::Level& level = requireLevel("WarpBeacon::activate");

		if (!flagAt(level.mapped, target, "WarpBeacon::activate(mapped)") &&
		    !flagAt(level.visited, target, "WarpBeacon::activate(visited)")) {
			return;
		}

		if (level.distance(hero.pos, target) >
		    4 * hero.pointsInTalent(Talent::REMOTE_BEACON)) {
			// Java: GLog.w(Messages.get(this, "too_far")); -- unported log.
			return;
		}

		watabou::utils::PathFinder::buildDistanceMap(
			target,
			watabou::utils::BArray::or_(level.passable, level.avoid,
			                            nullptr));
		if (flagAt(level.pit, target, "WarpBeacon::activate(pit)") ||
		    (flagAt(level.solid, target, "WarpBeacon::activate(solid)") &&
		     !flagAt(level.passable, target,
		             "WarpBeacon::activate(passable)")) ||
		    !(flagAt(level.passable, target,
		             "WarpBeacon::activate(passable)") ||
		      flagAt(level.avoid, target, "WarpBeacon::activate(avoid)")) ||
		    pathDistanceAt(hero.pos, "WarpBeacon::activate(distance)") ==
			    INT32_MAX) {
			// Java: GLog.w(Messages.get(this, "invalid_beacon"));
			return;
		}

		const auto tracker = spd::makeRef<WarpBeaconTracker>();
		tracker->pos = target;
		tracker->depth = Dungeon::depth;
		tracker->branch = Dungeon::branch;
		tracker->attachTo(hero);

		// Java: hero.sprite.operate(target); Sample.INSTANCE.play(...);
		// -- sprite/audio only, skipped.
		buffs::Invisibility::dispel();
		hero.spendAndNext(Actor::TICK);
	}
}

// Java (:278-281).
// Java (:274): HeroIcon::WARP_BEACON.
int32_t WarpBeacon::icon() {
	return ui::HeroIcon::WARP_BEACON;
}

std::vector<Talent> WarpBeacon::talents() {
	return {Talent::TELEFRAG, Talent::REMOTE_BEACON, Talent::LONGRANGE_WARP,
	        Talent::HEROIC_ENERGY};
}

const char* WarpBeacon::javaClassName() const {
	return kName;
}

const messages::MessageClass* WarpBeacon::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredWarpBeacon = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WarpBeacon",
	WarpBeacon);
const bool kRegisteredWarpBeaconTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WarpBeacon$WarpBeaconTracker",
	WarpBeaconTracker);

}  // namespace

}  // namespace mage
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
