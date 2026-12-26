// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.WarpBeacon (SPN v4.0.3), implementation. WarpBeacon.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WarpBeacon.h"

#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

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

// The Ref Java's `this`/a Char argument always is. Unmanaged instance ->
// loud refusal (the Mob::selfRef() rule).
spd::Ref<Char> charRef(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner; construct it with spd::makeRef or "
			"the class registry",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java's anonymous WndOptions subclass in activate() (:86-197). It owns Refs
// where Java's inner class kept GC references, so the dialog's callback can
// outlive the call that opened it.
class WarpOptions : public windows::WndOptions {
public:
	WarpOptions(spd::Ref<watabou::noosa::Image> icon,
	            const std::string& title, const std::string& message,
	            const std::vector<std::string>& options, WarpBeacon& owner,
	            spd::Ref<WarpBeaconTracker> tracker, spd::Ref<Hero> hero,
	            spd::Ref<items::armor::ClassArmor> armor)
	    : WndOptions(std::move(icon), title, message, options),
	      owner_(owner), tracker_(std::move(tracker)),
	      hero_(std::move(hero)), armor_(std::move(armor)) {}

	WarpOptions(const std::string& title, const std::string& message,
	            const std::vector<std::string>& options, WarpBeacon& owner,
	            spd::Ref<WarpBeaconTracker> tracker, spd::Ref<Hero> hero,
	            spd::Ref<items::armor::ClassArmor> armor)
	    : WndOptions(title, message, options), owner_(owner),
	      tracker_(std::move(tracker)), hero_(std::move(hero)),
	      armor_(std::move(armor)) {}

protected:
	void onSelect(int index) override {
		if (index == 0) {
			if (tracker_->depth != Dungeon::depth &&
			    !hero_->hasTalent(Talent::LONGRANGE_WARP)) {
				// Java: GLog.w(Messages.get(WarpBeacon.class, "depths"));
				utils::GLog::w(messages::Messages::get(
					owner_.messageClass(), "depths"));
				return;
			}

			float chargeNeeded = owner_.chargeUse(*hero_);
			if (tracker_->depth != Dungeon::depth) {
				chargeNeeded *=
					1.833f -
					0.333f *
						static_cast<float>(hero_->pointsInTalent(
							Talent::LONGRANGE_WARP));
			}

			if (armor_->charge < chargeNeeded) {
				// Java: GLog.w(Messages.get(ClassArmor.class, "low_charge"));
				utils::GLog::w(messages::Messages::get(
					items::armor::ClassArmor::staticMessageClass(),
					"low_charge"));
				return;
			}

			armor_->charge -= chargeNeeded;
			// Java: armor.updateQuickslot(); -- static in the port.
			items::Item::updateQuickslot();

			if (tracker_->depth == Dungeon::depth &&
			    tracker_->branch == Dungeon::branch) {
				Char* existing = Actor::findChar(tracker_->pos);

				if (existing != nullptr && existing != hero_.get()) {
					if (hero_->hasTalent(Talent::TELEFRAG)) {
						const int32_t heroHP =
							hero_->HP + hero_->shielding();
						const int32_t heroDmg =
							5 * hero_->pointsInTalent(Talent::TELEFRAG);
						hero_->damage(spd::Math::min(heroDmg, heroHP - 1),
						              Char::DamageSource(kName));

						const int32_t damage =
							Hero::heroDamageIntRange(
								10 * hero_->pointsInTalent(
									     Talent::TELEFRAG),
								15 * hero_->pointsInTalent(
									     Talent::TELEFRAG));
						if (existing->sprite != nullptr) {
							existing->sprite->flash();
							existing->sprite->bloodBurstA(
								existing->sprite->center(), damage);
						}
						existing->damage(damage,
						                 Char::DamageSource(kName));

						// Java: Sample HIT_CRUSH/HIT_STRONG -- audio.

						// handle rare cases where damage causes char
						// swapping or movement
						if (Actor::findChar(existing->pos) != existing) {
							existing = Actor::findChar(existing->pos);
						}
					}

					if (existing != nullptr && existing->isAlive() &&
					    existing->pos == tracker_->pos) {
						Char* const toPush =
							Char::hasProp(existing,
							              Char::Property::IMMOVABLE)
								? hero_.get()
								: existing;

						std::vector<int32_t> candidates;
						levels::Level& level = requireLevel(
							"WarpBeacon$WarpOptions::onSelect");
						for (const int32_t n :
						     watabou::utils::PathFinder::NEIGHBOURS8) {
							const int32_t cell = tracker_->pos + n;
							if (!flagAt(
								    level.solid, cell,
								    "WarpBeacon::activate(solid)") &&
							    Actor::findChar(cell) == nullptr &&
							    (!Char::hasProp(
								     toPush, Char::Property::LARGE) ||
							     flagAt(
								     level.openSpace, cell,
								     "WarpBeacon::activate(openSpace)"))) {
								candidates.push_back(cell);
							}
						}
						watabou::utils::Random::shuffle(candidates);

						if (!candidates.empty()) {
							items::scrolls::ScrollOfTeleportation::appear(
								*hero_, tracker_->pos);
							Actor::add(spd::makeRef<effects::Pushing>(
								charRef(*toPush,
								        "WarpBeacon$WarpOptions"),
								toPush->pos, candidates[0]));
							toPush->pos = candidates[0];
							level.occupyCell(*toPush);
							hero_->next();
						} else {
							utils::GLog::w(messages::Messages::get(
								items::scrolls::
									ScrollOfTeleportation::
										staticMessageClass(),
								"no_tele"));
						}
					} else {
						items::scrolls::ScrollOfTeleportation::appear(
							*hero_, tracker_->pos);
					}
				} else {
					items::scrolls::ScrollOfTeleportation::appear(
						*hero_, tracker_->pos);
				}

				buffs::Invisibility::dispel();
				Dungeon::observe();
				// GameScene.updateFog(); -- tilemap rendering.
				hero_->checkVisibleMobs();
				ui::AttackIndicator::updateState();
			} else {
				if (!Dungeon::interfloorTeleportAllowed()) {
					utils::GLog::w(messages::Messages::get(
						items::scrolls::ScrollOfTeleportation::
							staticMessageClass(),
						"no_tele"));
					return;
				}

				// transition before dispel, to cancel out trap effects
				levels::Level::beforeTransition();
				buffs::Invisibility::dispel();
				scenes::InterlevelScene::mode =
					scenes::InterlevelScene::Mode::RETURN;
				scenes::InterlevelScene::returnDepth = tracker_->depth;
				scenes::InterlevelScene::returnBranch = tracker_->branch;
				scenes::InterlevelScene::returnPos = tracker_->pos;
				watabou::noosa::Game::switchScene(
					scenes::InterlevelScene::createScene);
			}
		} else if (index == 1) {
			const spd::Ref<buffs::Buff> trackerBuff =
				hero_->buff(kWarpBeaconTracker);
			if (trackerBuff != nullptr) {
				trackerBuff->detach();
			}
		}
	}

private:
	WarpBeacon& owner_;
	spd::Ref<WarpBeaconTracker> tracker_;
	spd::Ref<Hero> hero_;
	spd::Ref<items::armor::ClassArmor> armor_;
};

}  // namespace

// Java's instance initializer (:233-235).
WarpBeaconTracker::WarpBeaconTracker() {
	revivePersists = true;
}

// Java (:243-250). The emitter is created on the scene when the beacon's
// depth matches; with no scene CellEmitter::center returns null and the pour
// is skipped (Java would NPE).
void WarpBeaconTracker::fx(bool on) {
	if (on && depth == Dungeon::depth) {
		e = effects::CellEmitter::center(pos);
		// Java would NPE when no scene is active; the port's factory
		// returns null, so the pour is skipped.
		if (e != nullptr) {
			e->pour(effects::MagicMissile::WardParticle::UP, 0.05f);
		}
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
	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target < 0) {
		return;
	}

	if (hero.buff(kWarpBeaconTracker) != nullptr) {
		// Java (:86-197): GameScene.show(new WndOptions(...) { onSelect }).
		const spd::Ref<WarpBeaconTracker> tracker =
			std::static_pointer_cast<WarpBeaconTracker>(
				hero.buff(kWarpBeaconTracker));

		const std::string title = messages::Messages::titleCase(name()).str();
		const std::string message =
			messages::Messages::get(messageClass(), "window_desc",
			                        tracker->depth)
				.str();
		const std::vector<std::string> options = {
			messages::Messages::get(messageClass(), "window_tele").str(),
			messages::Messages::get(messageClass(), "window_clear").str(),
			messages::Messages::get(messageClass(), "window_cancel").str()};

		const spd::Ref<Hero> heroRef =
			std::static_pointer_cast<Hero>(charRef(hero, "WarpBeacon::activate"));
		if (armor.weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"WarpBeacon::activate: ClassArmor has no shared owner");
		}
		const spd::Ref<items::armor::ClassArmor> armorRef =
			std::static_pointer_cast<items::armor::ClassArmor>(
				armor.shared_from_this());

		if (static_cast<Char&>(hero).sprite != nullptr) {
			// Java: new Image(hero.sprite) -- a copy of the sprite's image.
			scenes::GameScene::show(spd::makeRef<WarpOptions>(
				spd::makeRef<watabou::noosa::Image>(*static_cast<Char&>(hero).sprite), title,
				message, options, *this, tracker, heroRef, armorRef));
		} else {
			// The icon is the only sprite-side part; headless has none.
			scenes::GameScene::show(spd::makeRef<WarpOptions>(
				title, message, options, *this, tracker, heroRef, armorRef));
		}
	} else {
		levels::Level& level = requireLevel("WarpBeacon::activate");

		if (!flagAt(level.mapped, target, "WarpBeacon::activate(mapped)") &&
		    !flagAt(level.visited, target, "WarpBeacon::activate(visited)")) {
			return;
		}

		if (level.distance(hero.pos, target) >
		    4 * hero.pointsInTalent(Talent::REMOTE_BEACON)) {
			utils::GLog::w(messages::Messages::get(messageClass(), "too_far"));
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
