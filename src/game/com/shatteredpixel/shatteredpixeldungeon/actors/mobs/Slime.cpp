// SPD-MCU -- port of ...actors.mobs.Slime. See Slime.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Slime.h"

#include <cmath>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {
const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Slime";

// -fno-rtti class tests spell the exact dotted Java name (Buff.h's rule).
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Slime", Slime);
}  // namespace

// Java's instance initializer (:35-45).
Slime::Slime() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SlimeSprite";

	HP = HT = 20;
	defenseSkill_ = 5;

	EXP = 4;
	maxLvl = 9;

	lootChance_ = 0.2f;  // by default, see lootChance()
}

const char* Slime::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 2, 5 ); (:49)
int32_t Slime::damageRoll() {
	return spd::game::com::watabou::utils::Random::NormalIntRange(2, 5);
}

// Java: return 12; (:54)
int32_t Slime::attackSkill(Char* target) {
	(void)target;
	return 12;
}

// Java: @Override public void damage(int dmg, Object src) (:57-67)
//   float scaleFactor = AscensionChallenge.statModifier(this);
//   float scaledDmg = dmg/scaleFactor;
//   if (scaledDmg >= 5){
//       // takes 5/6/7/8/9/10 dmg at 5/7/10/14/19/25 incoming dmg
//       scaledDmg = 4 + (float)(Math.sqrt(8*(scaledDmg - 4) + 1) - 1)/2;
//   }
//   dmg = (int)(scaledDmg*AscensionChallenge.statModifier(this));
//   super.damage(dmg, src);
//
// NOTE: even at 1 the curve is NOT the identity for dmg >= 5 (6 incoming ->
// 5 damage, per the Java comment), so it must be kept. statModifier() is
// called twice, exactly like Java.
void Slime::damage(int32_t dmg, const Char::DamageSource& src) {
	const float scaleFactor = buffs::AscensionChallenge::statModifier(*this);
	float scaledDmg = static_cast<float>(dmg) / scaleFactor;
	if (scaledDmg >= 5.0f) {
		// Java rounds the inner expression in float, then widens for
		// Math.sqrt: 8*(scaledDmg - 4) + 1 is float arithmetic.
		const float inner = 8.0f * (scaledDmg - 4.0f) + 1.0f;
		scaledDmg = 4.0f +
		            static_cast<float>(
		                std::sqrt(static_cast<double>(inner)) - 1.0) /
		                2.0f;
	}
	// Java: dmg = (int)(scaledDmg*AscensionChallenge.statModifier(this));
	// -- truncation toward zero, with the second statModifier call Java makes.
	dmg = static_cast<int32_t>(
		scaledDmg * buffs::AscensionChallenge::statModifier(*this));
	Mob::damage(dmg, src);
}

// Java: @Override public float lootChance() (:69-74)
//   // each drop makes future drops 1/4 as likely
//   // so loot chance looks like: 1/5, 1/20, 1/80, 1/320, etc.
//   return super.lootChance()
//       * (float)Math.pow(1/4f, Dungeon.LimitedDrops.SLIME_WEP.count);
// Math.pow is double math, then the cast to float -- reproduced exactly.
// Mob::lootChance() is the hero-less field read; with a hero it refuses
// (RingOfWealth/talents/trinkets are unported).
float Slime::lootChance() {
	return Mob::lootChance() *
	       static_cast<float>(std::pow(
	           0.25, static_cast<double>(
	                     Dungeon::LimitedDrops::SLIME_WEP.count)));
}

// Java: @Override public Item createLoot() (:76-83)
//   Dungeon.LimitedDrops.SLIME_WEP.count++;
//   Generator.Category c = Generator.Category.WEP_T2;  (unused in Java too)
//   MeleeWeapon w = (MeleeWeapon)Generator.randomUsingDefaults(
//       Generator.Category.WEP_T2);
//   w.level(0);
//   return w;
spd::Ref<items::Item> Slime::createLoot() {
	Dungeon::LimitedDrops::SLIME_WEP.count++;
	const spd::Ref<items::Item> item = items::Generator::randomUsingDefaults(
		items::Generator::Category::WEP_T2);
	if (item == nullptr) {
		// Java's cast of null succeeds and w.level(0) NPEs; the test-only
		// selection observer is the one way the port can return null.
		spd::throwJavaException(
			"NullPointerException",
			"Slime::createLoot(): WEP_T2 selection returned null "
			"(Java NPEs at w.level(0), Slime.java:81)");
	}
	// Java's (MeleeWeapon) cast: the WEP_T2 table holds only MeleeWeapon
	// subclasses (Generator.java), but a wrong class would be a
	// ClassCastException, so test the name instead of casting blindly.
	if (!item->isInstanceOf(kMeleeWeapon)) {
		spd::throwJavaException(
			"ClassCastException",
			"Slime::createLoot(): WEP_T2 selected %s, not a MeleeWeapon",
			item->javaClassName());
	}
	items::weapon::melee::MeleeWeapon* const w =
		static_cast<items::weapon::melee::MeleeWeapon*>(item.get());
	w->level(0);
	return item;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
