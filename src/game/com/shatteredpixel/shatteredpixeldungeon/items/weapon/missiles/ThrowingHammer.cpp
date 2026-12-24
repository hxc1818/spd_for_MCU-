// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ThrowingHammer (SPN v4.0.3), implementation. ThrowingHammer.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingHammer.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingHammer";

}  // namespace

// Java (:29-37). image_ and hitSound_ are unported asset ids (see the header).
ThrowingHammer::ThrowingHammer() {
	image_ = sprites::ItemSpriteSheet::THROWING_HAMMER;
	hitSoundPitch = 0.8f;
	tier = 5;
	baseUses = 12.0f;
	sticky = false;
}

// Java (:39-42): picked up instantly.
float ThrowingHammer::pickupDelay() {
	return 0.0f;
}

// Java (:44-48): 20 base (down from 25), scaling unchanged.
int ThrowingHammer::max(int32_t lvl) {
	return 4 * tier +       // 20 base, down from 25
	       (tier) * lvl;    // scaling unchanged
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ThrowingHammer::javaClassName() const {
	return kName;
}

const messages::MessageClass* ThrowingHammer::staticMessageClass() {
	static const messages::MessageClass kThrowingHammerClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kThrowingHammerClass;
}

const messages::MessageClass* ThrowingHammer::messageClass() const {
	return staticMessageClass();
}

bool ThrowingHammer::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingHammer",
	ThrowingHammer);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
