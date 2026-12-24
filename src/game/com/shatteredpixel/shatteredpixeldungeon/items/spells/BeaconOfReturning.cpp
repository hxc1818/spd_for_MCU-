// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// BeaconOfReturning (SPN v4.0.3), implementation. BeaconOfReturning.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/BeaconOfReturning.h"

#include <cstring>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.BeaconOfReturning";
const char* const kTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"BeaconOfReturning$BeaconTracker";

const char* const kDepthKey = "depth";
const char* const kBranchKey = "branch";
const char* const kPosKey = "pos";

// Java reads these boolean[] fields unchecked; report the same exception
// instead of reading out of bounds.
bool levelFlag(const spd::game::com::watabou::utils::BoolArray& flags,
               int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= flags.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: flag[%d] is out of range (size %d)", where, pos,
			static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(pos)] != 0;
}

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Drowsy.cpp's requireCharRef, same shape).
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared reference "
			"Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// The tracker, when attached (`hero.buff(BeaconTracker.class)`).
spd::Ref<BeaconOfReturning::BeaconTracker> trackerOf(
	actors::hero::Hero& hero) {
	return std::static_pointer_cast<BeaconOfReturning::BeaconTracker>(
		hero.buff(kTrackerName));
}

}  // namespace

// Java's instance initializer (:45-50).
BeaconOfReturning::BeaconOfReturning() {
	image_ = sprites::ItemSpriteSheet::RETURN_BEACON;
	// Recipe.OUT_QUANTITY -- the nested Recipe is unported; its constant is 5.
	talentChance = 1.0f / 5.0f;
}

// Java (:62-89).
void BeaconOfReturning::onCast(actors::hero::Hero& hero) {
	const spd::Ref<BeaconTracker> tracker = trackerOf(hero);

	if (tracker == nullptr && returnDepth == -1) {
		setBeacon(hero);
	} else {
		// Java: GameScene.show(new WndOptions(...)) whose onSelect is
		// onOptionSelected().
		class Options : public windows::WndOptions {
		public:
			Options(BeaconOfReturning& beacon, actors::hero::Hero& hero,
			        const std::string& title, const std::string& message,
			        const std::vector<std::string>& options)
			    : WndOptions(spd::makeRef<sprites::ItemSprite>(&beacon),
			                 title, message, options),
			      beacon_(beacon),
			      hero_(hero) {}

		protected:
			void onSelect(int index) override {
				beacon_.onOptionSelected(index, hero_);
			}

		private:
			BeaconOfReturning& beacon_;
			actors::hero::Hero& hero_;
		};

		scenes::GameScene::show(spd::makeRef<Options>(
			*this, hero,
			messages::Messages::titleCase(name()).str(),
			messages::Messages::get(staticMessageClass(), "wnd_body").str(),
			std::vector<std::string>{
				messages::Messages::get(staticMessageClass(), "wnd_set").str(),
				messages::Messages::get(staticMessageClass(), "wnd_return")
					.str()}));
	}
}

// Port-only seam for Java WndOptions.onSelect (:80-87).
void BeaconOfReturning::onOptionSelected(int32_t index,
                                         actors::hero::Hero& hero) {
	if (index == 0) {
		setBeacon(hero);
	} else if (index == 1) {
		returnBeacon(hero);
	}
}

// Java (:114-141).
void BeaconOfReturning::setBeacon(actors::hero::Hero& hero) {
	if (returnDepth != -1) {
		journal::Notes::remove(journal::Notes::Landmark::BEACON_LOCATION,
		                       returnDepth);
	}
	if (const spd::Ref<BeaconTracker> oldTracker = trackerOf(hero)) {
		journal::Notes::remove(journal::Notes::Landmark::BEACON_LOCATION,
		                       oldTracker->returnDepth);
	}

	const spd::Ref<BeaconTracker> tracker =
		actors::buffs::Buff::affect<BeaconTracker>(
			requireCharRef(hero, "BeaconOfReturning::setBeacon"),
			kTrackerName);
	tracker->returnDepth = Dungeon::depth;
	tracker->returnBranch = Dungeon::branch;
	tracker->returnPos = hero.pos;

	journal::Notes::add(journal::Notes::Landmark::BEACON_LOCATION,
	                    tracker->returnDepth);

	hero.spend(1.0f);
	hero.busy();

	// Java: GLog.i(Messages.get(this, "set"));
	utils::GLog::i(messages::Messages::get(messageClass(), "set"));

	// Java: hero.sprite.operate(hero.pos);
	if (hero.sprite != nullptr) {
		hero.sprite->operate(hero.pos);
	}
	// Java: Sample.INSTANCE.play(Assets.Sounds.BEACON);
	watabou::noosa::Sample::instance().play(Assets::Sounds::BEACON);
	Item::updateQuickslot();
}

// Java (:143-227).
void BeaconOfReturning::returnBeacon(actors::hero::Hero& hero) {
	spd::Ref<BeaconTracker> tracker = trackerOf(hero);

	if (tracker == nullptr) {
		if (returnDepth == -1) {
			return;
		}
		tracker = spd::makeRef<BeaconTracker>();
		tracker->returnDepth = returnDepth;
		tracker->returnBranch = returnBranch;
		tracker->returnPos = returnPos;
	}

	if (tracker->returnDepth == Dungeon::depth &&
	    tracker->returnBranch == Dungeon::branch) {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"BeaconOfReturning::returnBeacon: Dungeon.level is null "
				"(Java NPE'd at Dungeon.level.solid, BeaconOfReturning.java:159)");
		}

		actors::Char* const existing = actors::Actor::findChar(
			tracker->returnPos);
		if (existing != nullptr && existing != &hero) {
			actors::Char* const toPush =
				actors::Char::hasProp(existing, actors::Char::Property::IMMOVABLE)
					? static_cast<actors::Char*>(&hero)
					: existing;

			std::vector<int32_t> candidates;
			for (const int32_t n :
			     com::watabou::utils::PathFinder::NEIGHBOURS8) {
				const int32_t cell = tracker->returnPos + n;
				if (!levelFlag(Dungeon::level->solid, cell,
				               "BeaconOfReturning::returnBeacon") &&
				    actors::Actor::findChar(cell) == nullptr &&
				    (!actors::Char::hasProp(toPush,
				                            actors::Char::Property::LARGE) ||
				     levelFlag(Dungeon::level->openSpace, cell,
				               "BeaconOfReturning::returnBeacon"))) {
					candidates.push_back(cell);
				}
			}
			Random::shuffle(candidates);

			if (!candidates.empty()) {
				if (toPush == &hero) {
					tracker->returnPos = candidates[0];
				} else {
					// Java: Actor.add(new Pushing(toPush, ...)). Pushing is
					// a movement VFX actor; the state change is the position
					// and the cell occupation.
					toPush->pos = candidates[0];
					Dungeon::level->occupyCell(*toPush);
				}
			} else {
				// Java: GLog.w(Messages.get(ScrollOfTeleportation.class,
				//     "no_tele"));
				utils::GLog::w(messages::Messages::get(
					scrolls::ScrollOfTeleportation::staticMessageClass(),
					"no_tele"));
				return;
			}
		}

		if (scrolls::ScrollOfTeleportation::teleportToLocation(
				hero, tracker->returnPos)) {
			hero.spendAndNext(1.0f);
		} else {
			return;
		}

	} else {
		if (!Dungeon::interfloorTeleportAllowed()) {
			// Java: GLog.w(Messages.get(this, "preventing"));
			utils::GLog::w(messages::Messages::get(messageClass(),
			                                      "preventing"));
			return;
		}

		// Cannot return to mining or vault level.
		if (tracker->returnDepth >= 11 && tracker->returnDepth <= 19 &&
		    tracker->returnBranch == 1) {
			// Java: GLog.w(Messages.get(ScrollOfTeleportation.class,
			//     "no_tele"));
			utils::GLog::w(messages::Messages::get(
				scrolls::ScrollOfTeleportation::staticMessageClass(),
				"no_tele"));
			return;
		}

		levels::Level::beforeTransition();
		actors::buffs::Invisibility::dispel();
		// Java (:208-212): InterlevelScene.mode = RETURN; returnDepth/
		// returnBranch/returnPos = tracker...; Game.switchScene.
		scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::RETURN;
		scenes::InterlevelScene::returnDepth = tracker->returnDepth;
		scenes::InterlevelScene::returnBranch = tracker->returnBranch;
		scenes::InterlevelScene::returnPos = tracker->returnPos;
		watabou::noosa::Game::switchScene(
			scenes::InterlevelScene::createScene);
	}

	if (quantity() == 1) {
		journal::Notes::remove(journal::Notes::Landmark::BEACON_LOCATION,
		                       tracker->returnDepth);
		if (tracker->target != nullptr) {
			tracker->detach();
		}
	}
	// Java: detach(hero.belongings.backpack);
	detach(&hero.belongings.backpack);
	// Java: Catalog.countUse(getClass());
	if (const spd::Class* const cls = spd::findClass(kName)) {
		journal::Catalog::countUse(cls);
	}
	if (Random::Float() < talentChance) {
		const spd::Class* const cls = spd::findClass(kName);
		if (cls != nullptr) {
			actors::hero::talent::onScrollUsed(hero, hero.pos, talentFactor,
			                                  cls);
		}
	}
}

// Java (:94-103).
void BeaconOfReturning::onThrow(int32_t cell) {
	if (returnDepth != -1) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"BeaconOfReturning::onThrow: Dungeon.hero is null (Java "
				"NPE'd at Dungeon.hero.belongings, BeaconOfReturning.java:96)");
		}
		if (Dungeon::hero->belongings.getItem(kName) == nullptr) {
			journal::Notes::remove(journal::Notes::Landmark::BEACON_LOCATION,
			                       returnDepth);
		}
		returnDepth = -1;
	}
	Item::onThrow(cell);
}

// Java (:105-112).
void BeaconOfReturning::doDrop(actors::hero::Hero* hero) {
	if (returnDepth != -1) {
		journal::Notes::remove(journal::Notes::Landmark::BEACON_LOCATION,
		                       returnDepth);
		returnDepth = -1;
	}
	Item::doDrop(hero);
}

// Java (:229-243).
spd::String BeaconOfReturning::desc() {
	spd::String desc = Item::desc();
	if (Dungeon::hero != nullptr) {
		const spd::Ref<BeaconTracker> tracker = trackerOf(*Dungeon::hero);
		if (tracker != nullptr) {
			desc = desc + "\n\n" +
			       messages::Messages::get(messageClass(), "desc_set",
			                               tracker->returnDepth);
		} else if (returnDepth != -1) {
			desc = desc + "\n\n" +
			       messages::Messages::get(messageClass(), "desc_set",
			                               returnDepth);
		}
	}
	return desc;
}

// Java (:255-263).
void BeaconOfReturning::storeInBundle(spd::Bundle& bundle) const {
	Spell::storeInBundle(bundle);
	bundle.putInt(kDepthKey, returnDepth);
	bundle.putInt(kBranchKey, returnBranch);
	if (returnDepth != -1) {
		bundle.putInt(kPosKey, returnPos);
	}
}

// Java (:265-275).
void BeaconOfReturning::restoreFromBundle(spd::Bundle& bundle) {
	Spell::restoreFromBundle(bundle);
	returnDepth = bundle.getInt(kDepthKey);
	returnBranch = bundle.getInt(kBranchKey);
	returnPos = bundle.getInt(kPosKey);
}

// Java (:277-281).
int BeaconOfReturning::value() {
	return static_cast<int>(60 * (quantity() / 5.0f));
}

// Java (:283-287).
int BeaconOfReturning::energyVal() {
	return static_cast<int>(12 * (quantity() / 5.0f));
}

// ---------------------------------------------------------------------------
// BeaconOfReturning$BeaconTracker (Java :289-302).
// ---------------------------------------------------------------------------

// Java's instance initializer (:291-293).
BeaconOfReturning::BeaconTracker::BeaconTracker() {
	revivePersists = true;
}

// Java (:300-305).
void BeaconOfReturning::BeaconTracker::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(kDepthKey, returnDepth);
	bundle.putInt(kBranchKey, returnBranch);
	if (returnDepth != -1) {
		bundle.putInt(kPosKey, returnPos);
	}
}

// Java (:307-312).
void BeaconOfReturning::BeaconTracker::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	returnDepth = bundle.getInt(kDepthKey);
	returnBranch = bundle.getInt(kBranchKey);
	returnPos = bundle.getInt(kPosKey);
}

const char* BeaconOfReturning::BeaconTracker::javaClassName() const {
	return kTrackerName;
}

bool BeaconOfReturning::BeaconTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTrackerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
BeaconOfReturning::BeaconTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTrackerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* BeaconOfReturning::javaClassName() const {
	return kName;
}

const messages::MessageClass* BeaconOfReturning::staticMessageClass() {
	static const messages::MessageClass kBeaconClass{
		kName, Spell::staticMessageClass()};
	return &kBeaconClass;
}

const messages::MessageClass* BeaconOfReturning::messageClass() const {
	return staticMessageClass();
}

bool BeaconOfReturning::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Spell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredBeacon = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.BeaconOfReturning",
	BeaconOfReturning);
const bool kRegisteredBeaconTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"BeaconOfReturning$BeaconTracker",
	BeaconOfReturning::BeaconTracker);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
