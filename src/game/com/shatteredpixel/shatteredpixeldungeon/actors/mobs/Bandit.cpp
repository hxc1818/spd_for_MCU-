// SPD-MCU -- port of ...actors.mobs.Bandit. See Bandit.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bandit.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit";

// -fno-rtti: exact dotted names stand in for Java's class literals.
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";

// Java: Blindness.DURATION = 10f (Blindness.java:29). Blindness has no C++
// port, so the constant is restated here for Blindness.DURATION/2f.
constexpr float kBlindnessDuration = 10.0f;

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit", Bandit);

}  // namespace

// Java's instance initializer (:38-43).
Bandit::Bandit() {
	// BanditSprite is unported: spriteClass stays the dotted Java name, and
	// any sprite access goes through Mob::sprite(), which refuses loudly
	// instead of silently skipping the sprite.
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.BanditSprite";

	// guaranteed first drop, then 1/3, 1/9, etc.
	lootChance_ = 1.0f;
}

const char* Bandit::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean steal( Hero hero ) (:45-59)
//   if (super.steal( hero )) {
//       Buff.prolong( hero, Blindness.class, Blindness.DURATION/2f );
//       //9 or 12 total dmg
//       Buff.affect( hero, Poison.class ).set( Random.IntRange(6, 7) );
//       Buff.prolong( hero, Cripple.class, Cripple.DURATION/2f );
//       Dungeon.observe();
//       return true;
//   } else {
//       return false;
//   }
bool Bandit::steal(hero::Hero& hero) {
	if (!Thief::steal(hero)) {
		return false;
	}

	// Buff factories take a Ref<Char> because Char is Ref-owned. A hero
	// without a shared owner cannot yield one (shared_from_this would hit
	// bad_weak_ptr and terminate), so refuse first.
	if (hero.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Bandit::steal(): %s has no shared owner, so the buff tail cannot "
			"take a Ref<Char> (Bandit.java:49-52)",
			hero.javaClassName());
	}
	const spd::Ref<Char> heroRef = hero.shared_from_this();

	// Java: Buff.prolong( hero, Blindness.class, Blindness.DURATION/2f );
	// (:49) Blindness is unported, so its registry entry refuses loudly:
	// the factory reaches unportedClass("...buffs.Blindness"). FlavourBuff is
	// Blindness's Java base and the closest ported type. An already-attached
	// Blindness is a FlavourBuff in Java, so the factory's cast is safe for
	// every real instance.
	buffs::Buff::prolong<buffs::FlavourBuff>(
		heroRef, kBlindness, kBlindnessDuration / 2.0f);

	// Java: Buff.affect( hero, Poison.class ).set( Random.IntRange(6, 7) );
	// (:51) The receiver is evaluated before the argument, so the buff is
	// created/attached before the RNG draw, exactly like Java. 6 or 7 here is
	// the "9 or 12 total dmg" Java comment.
	buffs::Buff::affect<buffs::Poison>(heroRef, kPoison)
		->set(static_cast<float>(Random::IntRange(6, 7)));

	// Java: Buff.prolong( hero, Cripple.class, Cripple.DURATION/2f ); (:52)
	buffs::Buff::prolong<buffs::Cripple>(heroRef, kCripple,
	                                    buffs::Cripple::DURATION / 2.0f);

	// Java: Dungeon.observe(); (:53) -- a loud stub in the port.
	Dungeon::observe();

	return true;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
