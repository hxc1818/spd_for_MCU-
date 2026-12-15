// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Light (SPN v4.0.3), implementation. Light.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";

}  // namespace

// Java's instance initializer (:31-34).
Light::Light() {
	type = buffType::POSITIVE;
}

// Java (:38-49):
//   if (super.attachTo(target)) {
//       if (Dungeon.level != null) {
//           target.viewDistance =
//               Math.max(Dungeon.level.viewDistance, DISTANCE);
//           Dungeon.observe();
//       }
//       return true;
//   } else return false;
bool Light::attachTo(Char& target) {
	if (!FlavourBuff::attachTo(target)) {
		return false;
	}
	if (Dungeon::level) {
		target.viewDistance =
			Math::max(Dungeon::level->viewDistance, DISTANCE);
		Dungeon::observe();
	}
	return true;
}

// Java (:51-56): restore, observe, then the normal detach -- in that order.
// Dungeon.level and target are dereferenced unconditionally in Java; the port
// keeps both failures loud instead of reading through null.
void Light::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Light::detach(): target is null (Java dereferenced "
			"target.viewDistance, Light.java:53)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Light::detach(): Dungeon.level is null (Java dereferenced "
			"Dungeon.level.viewDistance, Light.java:53)");
	}
	target->viewDistance = Dungeon::level->viewDistance;
	Dungeon::observe();
	FlavourBuff::detach();
}

// Java (:58-60): public void weaken( int amount ){ spend(-amount); }
void Light::weaken(int32_t amount) {
	spend(-static_cast<float>(amount));
}

// Java (:62-65).
int32_t Light::icon() {
	return ui::BuffIndicator::LIGHT;
}

// Java (:67-70).
float Light::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:72-76): sprite.add/remove(CharSprite.State.ILLUMINATED).
// CharSprite is unported. A null sprite never reaches Java's body (Buff only
// calls fx when sprite != null), so it is a no-op; a real sprite refuses.
void Light::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Light::fx(%s): com.shatteredpixel.shatteredpixeldungeon.sprites."
		"CharSprite is not ported (Java: sprite.%s(State.ILLUMINATED), "
		"Light.java:74-75)",
		on ? "true" : "false", on ? "add" : "remove");
}

const char* Light::javaClassName() const {
	return kName;
}

bool Light::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Light::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light", Light);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
