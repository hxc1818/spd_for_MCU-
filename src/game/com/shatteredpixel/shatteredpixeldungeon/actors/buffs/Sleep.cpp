// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Sleep (SPN v4.0.3), implementation. Sleep.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Sleep.h"

#include <cstring>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";

}  // namespace

// Java (:26-29): if (on) target.sprite.idle(). CharSprite is unported; the
// only representable sprite is null, and Java never calls fx(true) without
// one (Buff::attachTo gates on sprite != null).
void Sleep::fx(bool on) {
	if (on && target != nullptr && target->sprite != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Sleep::fx(true): com.shatteredpixel.shatteredpixeldungeon."
			"sprites.CharSprite is not ported (Java: target.sprite.idle(), "
			"Sleep.java:28)");
	}
}

const char* Sleep::javaClassName() const {
	return kName;
}

bool Sleep::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Sleep::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep", Sleep);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
