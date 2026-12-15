// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Charm (SPN v4.0.3), implementation. Charm.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";

// Java: private static final String OBJECT = "object"; (:41) and
// IGNORE_ALLIES = "ignore_allies"; (:42).
const char* const OBJECT = "object";
const char* const IGNORE_ALLIES = "ignore_allies";

}  // namespace

// Java's instance initializer (:36-39).
Charm::Charm() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:44-49): super first, then both fields -- always, even at their
// defaults, exactly like Java's unconditional put().
void Charm::storeInBundle(spd::Bundle& bundle) const {
	FlavourBuff::storeInBundle(bundle);
	bundle.putInt(OBJECT, object);
	bundle.putBool(IGNORE_ALLIES, ignoreHeroAllies);
}

// Java (:51-56): an absent key reads Java's default (getInt 0,
// getBoolean false).
void Charm::restoreFromBundle(spd::Bundle& bundle) {
	FlavourBuff::restoreFromBundle(bundle);
	object = bundle.getInt(OBJECT);
	ignoreHeroAllies = bundle.getBoolean(IGNORE_ALLIES);
}

// Java (:58-61).
int32_t Charm::icon() {
	return ui::BuffIndicator::HEART;
}

// Java (:63-66).
float Charm::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:70-85): an allied non-hero source is ignored while the flag is set,
// the first hit after that is ignored once, then each hit spends 5 turns and
// detaches once nothing is left.
void Charm::recover(const Char::DamageSource& src) {
	if (ignoreHeroAllies && src.character != nullptr) {
		Char* const hero = Dungeon::heroChar();
		if (src.character != hero &&
		    src.character->alignment == Char::Alignment::ALLY) {
			return;
		}
	}

	if (ignoreNextHit) {
		ignoreNextHit = false;
		return;
	}
	spend(-5.0f);
	if (cooldown() <= 0.0f) {
		detach();
	}
}

// The Buff.h seam for Java's public `object` field.
int32_t Charm::buffObject() const {
	return object;
}

const char* Charm::javaClassName() const {
	return kName;
}

bool Charm::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Charm::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm", Charm);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
