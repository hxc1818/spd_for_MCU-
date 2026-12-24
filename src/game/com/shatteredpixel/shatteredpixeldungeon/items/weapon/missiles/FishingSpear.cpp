// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.FishingSpear (SPN v4.0.3), implementation. FishingSpear.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/FishingSpear.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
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
	"FishingSpear";

// Java: `defender instanceof Piranha`. Char has no -fno-rtti isInstanceOf
// seam, so the exact dotted class name is the answer (TenguDartTrap's
// convention). Piranha's only subclass in the Java tree is PhantomPiranha
// (Level.cpp lists both for the same test), so both names are checked.
const char* const kPiranha =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha";
const char* const kPhantomPiranha =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha";

bool isPiranha(const actors::Char* ch) {
	if (ch == nullptr) {
		return false;  // Java: null instanceof Piranha is false.
	}
	const char* const className = ch->javaClassName();
	return std::strcmp(className, kPiranha) == 0 ||
	       std::strcmp(className, kPhantomPiranha) == 0;
}

}  // namespace

// Java (:31-37). image_ and hitSound_ are unported asset ids (see the header).
FishingSpear::FishingSpear() {
	image_ = sprites::ItemSpriteSheet::FISHING_SPEAR;
	hitSoundPitch = 1.1f;
	tier = 2;
}

// Java (:39-45).
int FishingSpear::proc(actors::Char* attacker, actors::Char* defender,
                       int damage) {
	if (isPiranha(defender)) {
		// Java: damage = Math.max(damage, defender.HP/2);
		damage = spd::Math::max(damage, defender->HP / 2);
	}
	// Java: return super.proc(attacker, defender, damage);
	// MissileWeapon::proc is a loud stub in this port, so this call aborts
	// after the Piranha adjustment above.
	return MissileWeapon::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* FishingSpear::javaClassName() const {
	return kName;
}

const messages::MessageClass* FishingSpear::staticMessageClass() {
	static const messages::MessageClass kFishingSpearClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kFishingSpearClass;
}

const messages::MessageClass* FishingSpear::messageClass() const {
	return staticMessageClass();
}

bool FishingSpear::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"FishingSpear",
	FishingSpear);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
