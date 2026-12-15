// SPD-MCU -- port of ...actors.mobs.Warlock. See Warlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Warlock.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/generated_potions.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock";

// The buffs/items the Java bodies name: Buff.prolong takes the dotted class
// name in the registry-based port, and DarkBolt is a marker identified by its
// JVM binary name.
const char* const kDegrade =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";
const char* const kDarkBolt =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock$DarkBolt";
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";

// Degrade is named here only as a string (Buff::prolong takes the dotted
// name) and through the compile-time Degrade::DURATION, so this TU would
// otherwise reference no out-of-line Degrade symbol. A static library then
// drops Degrade.cpp.obj and its SPD_REGISTER_CLASS initializer never runs,
// which is exactly the ClassNotFoundException the registry lookup throws.
// This never-called thunk supplies the missing reference: constructing a
// Degrade names Degrade::Degrade(). The volatile read in zap() stops the
// optimiser from discarding it -- [[maybe_unused]] alone, or even
// `(void)kLinkDegrade`, is dropped at -O2 (GrippingTrap.cpp's kLinkCripple,
// verified with clang -O2).
spd::Ref<buffs::Degrade> (*volatile const kLinkDegrade)() = []() {
	return spd::makeRef<buffs::Degrade>();
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock", Warlock);

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A null enemy is
// Java's null target (the factory in Buff.h refuses it with a
// NullPointerException, exactly where Java NPE'd); a char without a shared
// owner cannot yield a Ref (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Shaman.cpp convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Warlock::zap: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char> (Warlock.java:113)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

}  // namespace

// Java's instance initializer (:47-60).
Warlock::Warlock() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.WarlockSprite";

	HP = HT = 70;
	defenseSkill_ = 18;

	EXP = 11;
	maxLvl = 21;

	lootCategory = items::Generator::Category::POTION;
	lootChance_ = 0.5f;

	properties_.add(Char::Property::UNDEAD);
}

// Java: return Random.NormalIntRange( 12, 18 ); (:64)
int32_t Warlock::damageRoll() {
	return Random::NormalIntRange(12, 18);
}

// Java: return 25; (:69)
int32_t Warlock::attackSkill(Char* target) {
	(void)target;
	return 25;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 8); (:74)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll(), so super.drRoll() is Char's.
int32_t Warlock::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 8);
}

// Java: @Override protected boolean canAttack(Char enemy) (:77-81)
//   return super.canAttack(enemy)
//           || new Ballistica(pos, enemy.pos, Ballistica.MAGIC_BOLT)
//                  .collisionPos == enemy.pos;
bool Warlock::canAttack(Char* enemy) {
	// Mob::canAttack refuses a null enemy and a null level, exactly where
	// Java would NPE, and the || short-circuits before the trajectory.
	if (Mob::canAttack(enemy)) {
		return true;
	}

	mechanics::Ballistica bolt(pos, enemy->pos,
	                          mechanics::Ballistica::MAGIC_BOLT);

	// Java unboxes the nullable Integer collisionPos; the constructor always
	// assigns one, so an empty optional is a port invariant violation, not a
	// reachable game state -- refuse loudly rather than UB.
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Warlock::canAttack(): Ballistica.collisionPos is null "
			"(Warlock.java:80 unboxes it)");
	}
	return *bolt.collisionPos == enemy->pos;
}

// Java: @Override protected boolean doAttack(Char enemy) (:83-100)
//   if (Dungeon.level.adjacent(pos, enemy.pos)
//           || new Ballistica(pos, enemy.pos, MAGIC_BOLT).collisionPos
//                  != enemy.pos) {
//       return super.doAttack(enemy);
//   } else {
//       if (sprite != null && (sprite.visible || enemy.sprite.visible)) {
//           sprite.zap(enemy.pos);
//           return false;
//       } else {
//           zap();
//           return true;
//       }
//   }
bool Warlock::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Warlock::doAttack(): enemy is null");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Warlock::doAttack(): Dungeon.level is null");
	}

	// Java's || short-circuits: the Ballistica is built only when the target
	// is not adjacent.
	if (Dungeon::level->adjacent(pos, enemy->pos)) {
		return Mob::doAttack(enemy);
	}

	mechanics::Ballistica bolt(pos, enemy->pos,
	                          mechanics::Ballistica::MAGIC_BOLT);
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Warlock::doAttack(): Ballistica.collisionPos is null "
			"(Warlock.java:86 unboxes it)");
	}

	// The bolt does not reach: Java falls back to the melee attack.
	if (*bolt.collisionPos != enemy->pos) {
		return Mob::doAttack(enemy);
	}

	// The bolt reaches. Java's sprite branch is representable only when a
	// sprite exists; the headless sprite is null, so Java takes the else
	// branch (zap + true). A real sprite would need CharSprite. The field is
	// read through the Char base because Mob's sprite() method hides it.
	if (static_cast<Char&>(*this).sprite != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Warlock::doAttack() is not implemented yet: it needs "
			"CharSprite's visible/zap animation (Warlock.java:92-94), which "
			"is not ported");
	}
	zap();
	return true;
}

// Java: protected void zap() (:105-130)
void Warlock::zap() {
	spend(TIME_TO_ZAP);

	buffs::Invisibility::dispel(*this);

	Char* const foe = enemy;
	if (Char::hit(this, foe, true)) {

		// Java: if (enemy == Dungeon.hero && Random.Int( 2 ) == 0) {
		//           Buff.prolong( enemy, Degrade.class, Degrade.DURATION );
		//           Sample.INSTANCE.play( Assets.Sounds.DEGRADE );
		//       } (:112-115)
		if (foe == Dungeon::heroChar() && Random::Int(2) == 0) {
			buffs::Buff::prolong<buffs::Degrade>(
				refOf(foe), kDegrade, buffs::Degrade::DURATION);
			// Sample/Assets are unported and audio only, so the sound is
			// skipped (Shaman's DEBUFF precedent): no gameplay state
			// depends on it.
			// Linker anchor, not a call: see kLinkDegrade. The volatile
			// load is what keeps Degrade.cpp.obj (and its registration) in
			// the link.
			(void)kLinkDegrade;
		}

		// Java: int dmg = Random.NormalIntRange( 12, 18 ); (:117)
		int32_t dmg = Random::NormalIntRange(12, 18);

		// Java: dmg = Math.round(dmg * AscensionChallenge.statModifier(this));
		// (:118) statModifier is exactly 1 with no hero, or with a hero that
		// carries no AscensionChallenge (AscensionChallenge.java:105-108),
		// the only representable state. A hero WITH the buff needs the
		// unported modifiers map: refuse, never guess a factor (Shaman/
		// Slime convention). The RNG draw above happened first, like Java.
		Char* const hero = Dungeon::heroChar();
		if (hero != nullptr && hero->buff(kAscensionChallenge) != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Warlock::zap() is not implemented yet: it needs "
				"AscensionChallenge::statModifier's modifiers map "
				"(AscensionChallenge.java:105-125), which is not ported");
		}
		dmg = spd::Math::round(static_cast<float>(dmg) * 1.0f);

		// Java: enemy.damage( dmg, new DarkBolt() ); (:120)
		foe->damage(dmg, Char::DamageSource(kDarkBolt));

		// Java: if (enemy == Dungeon.hero && !enemy.isAlive()) {
		//           Badges.validateDeathFromEnemyMagic();
		//           Dungeon.fail( this );
		//           GLog.n( Messages.get(this, "bolt_kill") );
		//       } (:122-126)
		// Dungeon.hero is read again here, after the damage, like Java.
		if (foe == Dungeon::heroChar() && !foe->isAlive()) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Warlock::zap() is not implemented yet: it needs "
				"Badges::validateDeathFromEnemyMagic, Dungeon::fail and GLog "
				"(Warlock.java:122-126), which are not ported");
		}

	} else {
		// Java: enemy.sprite.showStatus( CharSprite.NEUTRAL,
		//                                enemy.defenseVerb() ); (:128)
		// The headless sprite is null, so there is nothing to draw; a real
		// sprite would need CharSprite::showStatus, which is unported.
		if (foe->sprite != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Warlock::zap() is not implemented yet: it needs "
				"CharSprite::showStatus and enemy.defenseVerb() "
				"(Warlock.java:128), which are not ported");
		}
	}
}

// Java: public void onZapComplete() (:132-135)
//   zap();
//   next();
void Warlock::onZapComplete() {
	zap();
	next();
}

// Java: @Override public Item createLoot() (:137-152)
//   // 1/6 chance for healing, scaling to 0 over 8 drops
//   if (Random.Int(3) == 0
//           && Random.Int(8) > Dungeon.LimitedDrops.WARLOCK_HP.count ){
//       Dungeon.LimitedDrops.WARLOCK_HP.count++;
//       return new PotionOfHealing();
//   } else {
//       Item i;
//       do {
//           i = Generator.randomUsingDefaults(Generator.Category.POTION);
//       } while (i instanceof PotionOfHealing);
//       return i;
//   }
spd::Ref<items::Item> Warlock::createLoot() {
	// Java's && short-circuits: Int(8) is drawn only when Int(3) was 0.
	if (Random::Int(3) == 0 &&
	    Random::Int(8) > Dungeon::LimitedDrops::WARLOCK_HP.count) {
		Dungeon::LimitedDrops::WARLOCK_HP.count++;
		return spd::makeRef<items::potions::PotionOfHealing>();
	}

	spd::Ref<items::Item> i;
	do {
		i = items::Generator::randomUsingDefaults(
			items::Generator::Category::POTION);
		// Java's `instanceof` is false for null; the port's isInstanceOf is
		// the -fno-rtti hierarchy seam (PotionOfHealing answers for itself
		// and its Potion ancestors).
	} while (i != nullptr && i->isInstanceOf(kPotionOfHealing));
	return i;
}

const char* Warlock::javaClassName() const {
	return kName;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
