// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingSpike (SPN v4.0.3), implementation. ThrowingSpike.h owns
// the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingSpike.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingSpike";

}  // namespace

// Java (:29-38). image_ and hitSound are unported asset ids (see the header).
ThrowingSpike::ThrowingSpike() {
	image_ = sprites::ItemSpriteSheet::THROWING_SPIKE;
	hitSoundPitch = 1.2f;
	bones = false;
	baseUses = 12.0f;
	tier = 1;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ThrowingSpike::javaClassName() const {
	return kName;
}

const messages::MessageClass* ThrowingSpike::staticMessageClass() {
	static const messages::MessageClass kThrowingSpikeClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kThrowingSpikeClass;
}

const messages::MessageClass* ThrowingSpike::messageClass() const {
	return staticMessageClass();
}

bool ThrowingSpike::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingSpike",
	ThrowingSpike);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
