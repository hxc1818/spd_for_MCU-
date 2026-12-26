// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// GravityChaosTracker (SPN v4.0.3), implementation. The header owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GravityChaosTracker.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using PathFinder = spd::game::com::watabou::utils::PathFinder;
using Random = spd::game::com::watabou::utils::Random;

const char* const kName = "com.shatteredpixel.shatteredpixeldungeon.actors."
                          "buffs.GravityChaosTracker";

// Java's private save keys (:166-167).
const char* const LEFT = "left";
const char* const POSITIVE_ONLY = "positive_only";

// Java: Actor.findChar(path.collisionPos) -- collisionPos is a nullable
// Integer in the port's Ballistica, and Java's autoboxing NPEs on null. The
// guard keeps that Java failure loud instead of UB.
int32_t requireCollisionPos(const mechanics::Ballistica& path) {
	if (!path.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"GravityChaosTracker: Ballistica.collisionPos is null (Java "
			"unboxed it at Actor.findChar, GravityChaosTracker.java:83)");
	}
	return *path.collisionPos;
}

// Java: WandOfBlastWave.throwChar(ch, path, 3, false, false, this) followed by
// the Hero interrupt, shared by both loops (:82-87, :127-132).
void pushChar(Char& ch, const mechanics::Ballistica& path,
              const void* cause) {
	if (hero::Hero* const heroChar = ch.asHero()) {
		heroChar->interrupt();
	}
	items::wands::WandOfBlastWave::throwChar(ch, path, 3, false, false, cause);
}

}  // namespace

// Java's instance initializer (:43-45) and the `left` field initializer
// (:58). Field initializers run in declaration order in Java; there is no
// other state to order against.
GravityChaosTracker::GravityChaosTracker() {
	actPriority_ = BUFF_PRIO - 10;
	left = Random::NormalIntRange(30, 70);
}

// Java (:67-152).
bool GravityChaosTracker::act() {
	// Java (:70-80): wait until all sprites have finished moving. SEAM: the
	// single-threaded port has no sprite thread to wait for (Actor.h drops
	// the same wait in its process loop).
	if (PathFinder::NEIGHBOURS8.empty()) {
		spd::throwJavaException(
			"IllegalStateException",
			"GravityChaosTracker::act: PathFinder.NEIGHBOURS8 is empty; "
			"PathFinder::setMapSize must run first (a level exists in Java)");
	}

	if (!blocked.isEmpty()) {
		// Java: for (Char ch : blocked.toArray(new Char[0])) -- iterate a
		// snapshot while removing from the live list.
		bool blockedremoved = false;
		const std::vector<Char*> snapshot = blocked.toArray();
		for (Char* const ch : snapshot) {
			const mechanics::Ballistica path(
				ch->pos, ch->pos + PathFinder::NEIGHBOURS8[static_cast<size_t>(idx)],
				mechanics::Ballistica::MAGIC_BOLT);
			if (!(path.dist == 1 &&
			      Actor::findChar(requireCollisionPos(path)) != nullptr)) {
				pushChar(*ch, path, this);
				blocked.remove(ch);
				blockedremoved = true;
			}
		}
		if (!blockedremoved || blocked.isEmpty()) {
			blocked.clear();
			left--;
			if (left <= 0) {
				static const messages::MessageClass kCursedWandMsg{
					"com.shatteredpixel.shatteredpixeldungeon.items.wands."
					"CursedWand",
					nullptr};
				utils::GLog::w(
					messages::Messages::get(&kCursedWandMsg, "gravity_end"));
				detach();
			} else {
				spend(static_cast<float>(Random::IntRange(1, 3)));
			}
			return true;
		} else {
			return true;
		}
	}

	idx = Random::Int(static_cast<int32_t>(PathFinder::NEIGHBOURS8.size()));
	for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
		Char* const ch = actorRef->asChar();
		if (ch == nullptr) {
			continue;
		}
		if (Char::hasProp(ch, Char::Property::IMMOVABLE) ||
		    (positiveOnly && ch->alignment == Char::Alignment::ALLY)) {
			continue;
		} else {
			// Java: if (ch instanceof Mob && ((Mob) ch).state ==
			// ((Mob) ch).SLEEPING) ((Mob) ch).state = ((Mob) ch).WANDERING;
			if (ch->asHero() == nullptr) {
				mobs::Mob& mob = static_cast<mobs::Mob&>(*ch);
				if (mob.state == mob.SLEEPING) {
					mob.state = mob.WANDERING;
				}
			}
			const mechanics::Ballistica path(
				ch->pos, ch->pos + PathFinder::NEIGHBOURS8[static_cast<size_t>(idx)],
				mechanics::Ballistica::MAGIC_BOLT);
			if (path.dist == 1 &&
			    Actor::findChar(requireCollisionPos(path)) != nullptr) {
				blocked.add(ch);
			} else {
				pushChar(*ch, path, this);
			}
		}
	}

	// Java (:145-151): if anything was blocked we do not spend here and
	// re-act, so blocked chars can be retried.
	if (blocked.isEmpty()) {
		left--;
		if (left <= 0) {
			static const messages::MessageClass kCursedWandMsg{
				"com.shatteredpixel.shatteredpixeldungeon.items.wands."
				"CursedWand",
				nullptr};
			utils::GLog::w(
				messages::Messages::get(&kCursedWandMsg, "gravity_end"));
			detach();
		} else {
			spend(static_cast<float>(Random::IntRange(1, 3)));
		}
	}
	return true;
}

// Java (:154-164).
spd::String GravityChaosTracker::desc() {
	spd::String desc = messages::Messages::get(messageClass(), "desc_intro");
	if (positiveOnly) {
		desc = desc + " " +
		       messages::Messages::get(messageClass(), "desc_positive");
	}
	desc = desc + "\n\n" +
	       messages::Messages::get(messageClass(), "desc_duration");
	return desc;
}

// Java (:166-176).
void GravityChaosTracker::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
	bundle.putBool(POSITIVE_ONLY, positiveOnly);
}

void GravityChaosTracker::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getInt(LEFT);
	positiveOnly = bundle.getBoolean(POSITIVE_ONLY);
}

// Java (:47-50).
int32_t GravityChaosTracker::icon() {
	return ui::BuffIndicator::VERTIGO;
}

// Java (:52-58): green when only positive gravity, red otherwise.
void GravityChaosTracker::tintIcon(watabou::noosa::Image& icon) {
	if (positiveOnly) {
		icon.hardlight(0.0f, 1.0f, 0.0f);
	} else {
		icon.hardlight(1.0f, 0.0f, 0.0f);
	}
}

const char* GravityChaosTracker::javaClassName() const {
	return kName;
}

bool GravityChaosTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* GravityChaosTracker::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"GravityChaosTracker",
	GravityChaosTracker);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
