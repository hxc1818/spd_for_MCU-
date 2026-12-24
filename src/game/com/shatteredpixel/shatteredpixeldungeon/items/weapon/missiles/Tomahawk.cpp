// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.Tomahawk (SPN v4.0.3), implementation. Tomahawk.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Tomahawk.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfSharpshooting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

namespace {

typedef spd::game::com::watabou::utils::Random Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Tomahawk";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the GrippingTrap.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Tomahawk::proc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:36-43). image_/hitSound_ are unported asset ids (see Tomahawk.h);
// the rest of the block is real data.
Tomahawk::Tomahawk() {
	image_ = sprites::ItemSpriteSheet::TOMAHAWK;
	hitSoundPitch = 0.9f;
	tier = 4;
	baseUses = 5.0f;
}

// Java (:45-49): 6 base, down from 8; scaling unchanged.
int Tomahawk::min(int32_t lvl) {
	return spd::Math::round(1.5f * static_cast<float>(tier)) + lvl;
}

// Java (:51-55): 16 base, down from 20; 3 scaling, down from 4.
int Tomahawk::max(int32_t lvl) {
	return spd::Math::round(4.0f * static_cast<float>(tier)) +
	       (tier - 1) * lvl;
}

// Java (:57-59): minBleed(buffedLvl() + ring bonus). With no hero there is no
// ring bonus (Java would NPE on the null hero; the no-hero rule here is the
// same one MissileWeapon::min()/max() take).
float Tomahawk::minBleed() {
	int32_t lvl = buffedLvl();
	if (Dungeon::hero != nullptr) {
		lvl += rings::RingOfSharpshooting::levelDamageBonus(*Dungeon::hero);
	}
	return minBleed(lvl);
}

// Java (:61-63).
float Tomahawk::minBleed(int32_t lvl) {
	return 3.0f + static_cast<float>(lvl) / 2.0f;
}

// Java (:65-67). Same ring rule as minBleed().
float Tomahawk::maxBleed() {
	int32_t lvl = buffedLvl();
	if (Dungeon::hero != nullptr) {
		lvl += rings::RingOfSharpshooting::levelDamageBonus(*Dungeon::hero);
	}
	return maxBleed(lvl);
}

// Java (:69-71).
float Tomahawk::maxBleed(int32_t lvl) {
	return 6.0f + static_cast<float>(lvl);
}

// Java (:73-81).
int Tomahawk::proc(actors::Char* attacker, actors::Char* defender,
                   int damage) {
	if (defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Tomahawk::proc: defender is null (Java NPE'd at "
			"Buff.affect, Tomahawk.java:79)");
	}
	// Java evaluates the receiver Buff.affect(...) before the argument, and
	// the argument's two calls left to right. Kept explicit so the random
	// draw order is Java's.
	const spd::Ref<actors::buffs::Bleeding> bleed =
		actors::buffs::Buff::affect<actors::buffs::Bleeding>(
			refOf(*defender), kBleedingName);
	const float minLvl = minBleed();
	const float maxLvl = maxBleed();
	bleed->set(augment.damageFactor(Random::NormalFloat(minLvl, maxLvl)));
	return MissileWeapon::proc(attacker, defender, damage);
}

// Java (:83-93).
spd::String Tomahawk::statsInfo() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			spd::Math::round(augment.damageFactor(minBleed())),
			spd::Math::round(augment.damageFactor(maxBleed())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		spd::Math::round(augment.damageFactor(minBleed(0))),
		spd::Math::round(augment.damageFactor(maxBleed(0))));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Tomahawk::javaClassName() const {
	return kName;
}

const messages::MessageClass* Tomahawk::staticMessageClass() {
	static const messages::MessageClass kTomahawkClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kTomahawkClass;
}

const messages::MessageClass* Tomahawk::messageClass() const {
	return staticMessageClass();
}

bool Tomahawk::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Tomahawk",
	Tomahawk);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
