// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Bolas (SPN v4.0.3), implementation. Bolas.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Bolas.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Bolas";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";

// Java passes the Char object itself; the C++ Buff API takes the shared
// reference Java's GC always had (the FireImbue precedent). An unmanaged Char
// has no shared reference, so refuse loudly instead of extending nothing.
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::prolong needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

}  // namespace

// Java (:32-39). image_ and hitSound_ are unported asset ids (see the header).
Bolas::Bolas() {
	image_ = sprites::ItemSpriteSheet::BOLAS;
	hitSoundPitch = 1.0f;
	tier = 3;
	baseUses = 5.0f;
}

// Java (:41-45): 4 base (down from 6), 0 scaling (down from 1).
int Bolas::min(int32_t lvl) {
	return 2 * (tier - 1) +  // 4 base, down from 6
	       0 * lvl;         // 0 scaling, down from 1
}

// Java (:47-51): 9 base (down from 15), 2 scaling (down from 3).
int Bolas::max(int32_t lvl) {
	return 3 * tier +         // 9 base, down from 15
	       (tier - 1) * lvl;  // 2 scaling, down from 3
}

// Java (:53-57). The Cripple prolong is real; the super call is a loud stub.
int Bolas::proc(actors::Char* attacker, actors::Char* defender, int damage) {
	// Java dereferences defender here unconditionally (Buff.prolong).
	if (defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Bolas::proc: defender is null (Java NPEs in Buff.prolong)");
	}
	// Java: Buff.prolong(defender, Cripple.class, Cripple.DURATION/2);
	actors::buffs::Buff::prolong<actors::buffs::Cripple>(
		requireCharRef(*defender, "Bolas::proc"), kCrippleName,
		actors::buffs::Cripple::DURATION / 2.0f);
	// Java: return super.proc(attacker, defender, damage);
	// MissileWeapon::proc is a loud stub in this port, so this call aborts:
	// the prolong above is the only reachable effect.
	return MissileWeapon::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Bolas::javaClassName() const {
	return kName;
}

const messages::MessageClass* Bolas::staticMessageClass() {
	static const messages::MessageClass kBolasClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kBolasClass;
}

const messages::MessageClass* Bolas::messageClass() const {
	return staticMessageClass();
}

bool Bolas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Bolas",
	Bolas);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
