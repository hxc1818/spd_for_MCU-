// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Dread (SPN v4.0.3), implementation. Dread.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
// Java names Terror.class in attachTo() and the immunity initializer.
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";

// Java: private static final String LEFT = "left"; / OBJECT = "object";
// (:85-86).
const char* const LEFT = "left";
const char* const OBJECT = "object";

// Java dereferences Dungeon.level directly (heroFOV, distance, mobs): a null
// level is its NullPointerException.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d], length %d", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

// The Ref the Java flows need (Buff::detach takes Ref<Char>, and the Mob
// container owns Refs). A Char without a shared owner is outside the port's
// ownership contract; refuse like the traps' refOf helpers.
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner; construct it with spd::makeRef or "
			"the class registry", where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's two instance initializers (:39-42 and :55-57). The second one adds
// Terror to the immunity set, which the port stores as dotted Java names.
Dread::Dread() {
	type = buffType::NEGATIVE;
	announced = true;
	immunities_.add(spd::String(kTerror));
}

// Java (:46-53): attach first, then Terror is detached -- Dread overrides it.
bool Dread::attachTo(Char& target) {
	if (!Buff::attachTo(target)) {
		return false;
	}
	Buff::detach(requireCharRef(target, "Dread::attachTo"), kTerror);
	return true;
}

// Java (:59-79).
bool Dread::act() {
	levels::Level& level = requireLevel("Dread::act");
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Dread::act(): target is null (Java dereferenced target.pos, "
			"Dread.java:62)");
	}

	// Pin the target for the whole body: the destroy branch removes the
	// last owning Ref (level.mobs), and Java's GC kept `target` alive.
	const spd::Ref<Char> targetRef =
		requireCharRef(*target, "Dread::act");

	const bool inFov = heroFovAt(level, targetRef->pos, "Dread::act");
	bool farEnough = false;
	if (!inFov) {
		Char* const hero = Dungeon::heroChar();
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Dread::act(): Dungeon.hero is null (Java NPE'd at "
				"hero.pos, Dread.java:63)");
		}
		farEnough = level.distance(targetRef->pos, hero->pos) >= 6;
	}

	if (!inFov && farEnough) {
		// Java: if (target instanceof Mob) ((Mob) target).EXP /= 2;
		const bool isMob = targetRef->asHero() == nullptr;
		if (isMob) {
			static_cast<mobs::Mob*>(targetRef.get())->EXP /= 2;
		}
		targetRef->destroy();
		// Java: target.sprite.killAndErase(); -- CharSprite is unported.
		if (targetRef->sprite != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Dread::act(): com.shatteredpixel.shatteredpixeldungeon."
				"sprites.CharSprite is not ported (Java: sprite.killAndErase(), "
				"Dread.java:68)");
		}
		// Java: Dungeon.level.mobs.remove(target); (:69). Mob::destroy
		// already did this; keeping the line is faithful and a no-op. For a
		// Hero Java's HashSet<Mob>.remove(hero) was a no-op too.
		if (isMob) {
			level.mobs.remove(std::static_pointer_cast<mobs::Mob>(targetRef));
		}
	} else {
		left--;
		if (left <= 0) {
			detach();
		}
	}

	spend(TICK);
	return true;
}

// Java (:81-83): int += float narrows back to int.
void Dread::extend(float duration) {
	left = spd::Math::toInt(static_cast<float>(left) + duration);
}

// Java (:88-93).
void Dread::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
	bundle.putInt(OBJECT, object);
}

// Java (:95-100).
void Dread::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	object = bundle.getInt(OBJECT);
	left = bundle.getInt(LEFT);
}

// Java (:102-105): Dread shares Terror's icon.
int32_t Dread::icon() {
	return ui::BuffIndicator::TERROR;
}

// Java (:107-110).
float Dread::iconFadePercent() {
	return spd::Math::max(
		0.0f, (DURATION - static_cast<float>(left)) / DURATION);
}

// Java (:112-115): Integer.toString(left).
spd::String Dread::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:117-120): icon.hardlight(1, 0, 0). noosa Image/Visual are ported,
// so the tint is real (the Frost precedent).
void Dread::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.0f, 0.0f);
}

// Java (:122-125): Messages.get(this, "desc", left).
spd::String Dread::desc() {
	return messages::Messages::get(messageClass(), "desc", left);
}

// Java (:127-132).
void Dread::recover() {
	left -= 5;
	if (left <= 0) {
		detach();
	}
}

// The Buff.h seam for Java's public `object` field.
int32_t Dread::buffObject() const {
	return object;
}

const char* Dread::javaClassName() const {
	return kName;
}

bool Dread::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Dread::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread", Dread);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
