// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// LifeLink (SPN v4.0.3), implementation. LifeLink.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LifeLink.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";

// Java: private static final String OBJECT = "object"; (:36).
const char* const OBJECT = "object";

// Resolve an actor id to a Char exactly like Java's `(Char)Actor.findById(id)`:
// a missing actor is null, a non-Char actor is a ClassCastException, which the
// port refuses loudly (Mob.cpp's charById).
Char* charById(int32_t id) {
	const spd::Ref<Actor> a = Actor::findById(id);
	if (a == nullptr) {
		return nullptr;
	}
	Char* const c = a->asChar();
	if (c == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"LifeLink: actor id %d is not a Char (Java's (Char) cast would "
			"throw)",
			id);
	}
	return c;
}

}  // namespace

// Java's instance initializer (:38-41).
LifeLink::LifeLink() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:43-54). The buffs(name) set is a copy, so detaching partners while
// walking it is safe exactly like Java's fresh ArrayList.
void LifeLink::detach() {
	FlavourBuff::detach();
	Char* const ch = charById(object);
	if (!target->isActive() && ch != nullptr) {
		for (const spd::Ref<Buff>& b : ch->buffs(kName)) {
			LifeLink* const l = static_cast<LifeLink*>(b.get());
			if (l->object == target->id()) {
				l->detach();
			}
		}
	}
}

// Java (:56-61): super first, then the field.
void LifeLink::storeInBundle(spd::Bundle& bundle) const {
	FlavourBuff::storeInBundle(bundle);
	bundle.putInt(OBJECT, object);
}

// Java (:62-66): an absent key reads Java's default 0.
void LifeLink::restoreFromBundle(spd::Bundle& bundle) {
	FlavourBuff::restoreFromBundle(bundle);
	object = bundle.getInt(OBJECT);
}

// Java (:68-71).
int32_t LifeLink::icon() {
	return ui::BuffIndicator::HERB_HEALING;
}

// Java (:73-76).
void LifeLink::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.0f, 1.0f);
}

// Java (:78-82): 6.67 + 3.33 per point in Talent.LIFE_LINK, rounded.
float LifeLink::iconFadePercent() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LifeLink::iconFadePercent: Dungeon.hero is null (Java NPE'd at "
			"hero.pointsInTalent, LifeLink.java:80)");
	}
	const int duration = spd::Math::round(
		6.67f + 3.33f *
		            Dungeon::hero->pointsInTalent(hero::Talent::LIFE_LINK));
	return spd::Math::max(0.0f, (duration - visualcooldown()) / duration);
}

// The Buff.h seam for Java's public `object` field.
int32_t LifeLink::buffObject() const {
	return object;
}

const char* LifeLink::javaClassName() const {
	return kName;
}

bool LifeLink::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LifeLink::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink", LifeLink);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
