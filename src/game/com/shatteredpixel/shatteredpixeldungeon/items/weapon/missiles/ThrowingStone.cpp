// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingStone (SPN v4.0.3), implementation. ThrowingStone.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"

#include <cstring>

#include "compat/java_math.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingStone";

}  // namespace

// Java (:29-39). image_ and hitSound_ are unported asset ids (see the header).
ThrowingStone::ThrowingStone() {
	image_ = sprites::ItemSpriteSheet::THROWING_STONE;
	hitSoundPitch = 1.1f;
	bones = false;
	tier = 1;
	baseUses = 5.0f;
	sticky = false;
}

// Java (:41-44): Math.round(super.value()/2f). Java's Math.round(float) is
// floor(x + 0.5), which spd::Math::round implements (java_math.h).
int ThrowingStone::value() {
	return spd::Math::round(
		static_cast<float>(MissileWeapon::value()) / 2.0f);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ThrowingStone::javaClassName() const {
	return kName;
}

const messages::MessageClass* ThrowingStone::staticMessageClass() {
	static const messages::MessageClass kThrowingStoneClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kThrowingStoneClass;
}

const messages::MessageClass* ThrowingStone::messageClass() const {
	return staticMessageClass();
}

bool ThrowingStone::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingStone",
	ThrowingStone);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
