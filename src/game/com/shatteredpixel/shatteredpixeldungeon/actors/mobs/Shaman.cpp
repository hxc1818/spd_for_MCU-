// SPD-MCU -- port of ...actors.mobs.Shaman. See Shaman.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Shaman.h"

#include <cmath>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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

// The JVM binary names of the nested classes: '$', not '.'.
const char* const kRedShamanName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$RedShaman";
const char* const kBlueShamanName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$BlueShaman";
const char* const kPurpleShamanName = "com.shatteredpixel.shatteredpixeldungeon."
                                     "actors.mobs.Shaman$PurpleShaman";

// The buffs the Java bodies name: Buff.prolong takes the dotted class name in
// the registry-based port.
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";

// Java: new EarthenBolt() as a damage source. The marker class has no
// members; -fno-rtti identifies it by its JVM binary name (the
// DM100$LightningBolt precedent).
const char* const kEarthenBolt = "com.shatteredpixel.shatteredpixeldungeon."
                                 "actors.mobs.Shaman$EarthenBolt";

const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";

// The three debuff buffs are named here only as strings (Buff::prolong takes
// the dotted name) and through their compile-time DURATION, so this TU would
// otherwise reference no out-of-line symbol of theirs. A static library then
// drops Weakness.cpp.obj / Vulnerable.cpp.obj / Hex.cpp.obj and their
// SPD_REGISTER_CLASS initializers never run, which is exactly the
// ClassNotFoundException the registry lookup throws. These never-called thunks
// supply the missing references: constructing the buff names its constructor.
// The volatile reads in the debuff() bodies stop the optimiser from discarding
// them -- [[maybe_unused]] alone, or even `(void)kLinkWeakness`, is dropped at
// -O2 (GrippingTrap.cpp's kLinkCripple, verified with clang -O2).
spd::Ref<buffs::Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<buffs::Weakness>();
};
spd::Ref<buffs::Vulnerable> (*volatile const kLinkVulnerable)() = []() {
	return spd::makeRef<buffs::Vulnerable>();
};
spd::Ref<buffs::Hex> (*volatile const kLinkHex)() = []() {
	return spd::makeRef<buffs::Hex>();
};

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through the k*Name constants):
// tools/gen_class_registry.py recognises registrations by their string
// literal.
const bool kRedRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$"
	"RedShaman",
	Shaman::RedShaman);
const bool kBlueRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$"
	"BlueShaman",
	Shaman::BlueShaman);
const bool kPurpleRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$"
	"PurpleShaman",
	Shaman::PurpleShaman);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A null enemy is
// Java's null target (the factory in Buff.h refuses it with a
// NullPointerException, exactly where Java NPE'd); a char without a shared
// owner cannot yield a Ref (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Guard.cpp convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Shaman::debuff: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char> (Shaman.java:158/169/180)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

}  // namespace

// Java's instance initializer (:46-55).
Shaman::Shaman() {
	HP = HT = 35;
	defenseSkill_ = 15;

	EXP = 8;
	maxLvl = 16;

	lootCategory = items::Generator::Category::WAND;
	lootChance_ = 0.03f;  // by default, see lootChance()
}

// Java: return Random.NormalIntRange( 5, 10 ); (:59)
int32_t Shaman::damageRoll() {
	return Random::NormalIntRange(5, 10);
}

// Java: return 18; (:64)
int32_t Shaman::attackSkill(Char* target) {
	(void)target;
	return 18;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 6); (:69)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll(), so super.drRoll() is Char's.
int32_t Shaman::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 6);
}

// Java: @Override protected boolean canAttack(Char enemy) (:72-76)
//   return super.canAttack(enemy)
//           || new Ballistica(pos, enemy.pos, Ballistica.MAGIC_BOLT)
//                  .collisionPos == enemy.pos;
bool Shaman::canAttack(Char* enemy) {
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
			"Shaman::canAttack(): Ballistica.collisionPos is null "
			"(Shaman.java:75 unboxes it)");
	}
	return *bolt.collisionPos == enemy->pos;
}

// Java: @Override public float lootChance() (:78-83)
//   // each drop makes future drops 1/3 as likely
//   // so loot chance looks like: 1/33, 1/100, 1/300, 1/900, etc.
//   return super.lootChance()
//           * (float)Math.pow(1/3f, Dungeon.LimitedDrops.SHAMAN_WAND.count);
// 1/3f is a float, widened to double for Math.pow, then the result is cast
// back to float before the multiply -- reproduced exactly (Guard/Slime).
// Mob::lootChance() is evaluated first, like Java; it is the hero-less field
// read and refuses when a hero exists.
float Shaman::lootChance() {
	const float base = Mob::lootChance();
	const float factor = static_cast<float>(std::pow(
		static_cast<double>(1.0f / 3.0f),
		static_cast<double>(Dungeon::LimitedDrops::SHAMAN_WAND.count)));
	return base * factor;
}

// Java: @Override public Item createLoot() (:85-89)
//   Dungeon.LimitedDrops.SHAMAN_WAND.count++;
//   return super.createLoot();
spd::Ref<items::Item> Shaman::createLoot() {
	Dungeon::LimitedDrops::SHAMAN_WAND.count++;
	return Mob::createLoot();
}

// Java: @Override protected boolean doAttack(Char enemy) (:91-108)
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
bool Shaman::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Shaman::doAttack(): enemy is null");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Shaman::doAttack(): Dungeon.level is null");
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
			"Shaman::doAttack(): Ballistica.collisionPos is null "
			"(Shaman.java:94 unboxes it)");
	}

	// The bolt does not reach: Java falls back to the melee attack.
	if (*bolt.collisionPos != enemy->pos) {
		return Mob::doAttack(enemy);
	}

	// The bolt reaches. Java's sprite branch is representable only when a
	// sprite exists; the headless sprite is null, so Java takes the else
	// branch (zap + true). A real sprite would need CharSprite, unported.
	if (static_cast<Char&>(*this).sprite != nullptr) {
		unportedMethod("Shaman::doAttack()",
		               "CharSprite's visible/zap animation "
		               "(Shaman.java:100-102)");
	}
	zap();
	return true;
}

// Java: private void zap() (:113-137)
void Shaman::zap() {
	spend(1.0f);

	buffs::Invisibility::dispel(*this);

	Char* const foe = enemy;
	if (Char::hit(this, foe, true)) {

		if (Random::Int(2) == 0) {
			debuff(foe);
			// Java: if (enemy == Dungeon.hero)
			//           Sample.INSTANCE.play(Assets.Sounds.DEBUFF);
			// Sample/Assets are unported and audio only, so it is skipped
			// (Skeleton's BONES precedent): no gameplay state depends on it.
		}

		// Java: int dmg = Random.NormalIntRange( 6, 15 ); (:125)
		int32_t dmg = Random::NormalIntRange(6, 15);

		// Java: dmg = Math.round(dmg * AscensionChallenge.statModifier(this));
		// (:126) statModifier is exactly 1 with no hero, or with a hero that
		// carries no AscensionChallenge (AscensionChallenge.java:105-108),
		// the only representable state. A hero WITH the buff needs the
		// unported modifiers map: refuse, never guess a factor (Slime/
		// Skeleton convention). The RNG draw above happened first, like Java.
		Char* const hero = Dungeon::heroChar();
		if (hero != nullptr && hero->buff(kAscensionChallenge) != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Shaman::zap() is not implemented yet: it needs "
				"AscensionChallenge::statModifier's modifiers map "
				"(AscensionChallenge.java:105-125), which is not ported");
		}
		dmg = spd::Math::round(static_cast<float>(dmg) * 1.0f);

		// Java: enemy.damage( dmg, new EarthenBolt() ); (:127)
		foe->damage(dmg, Char::DamageSource(kEarthenBolt));

		// Java: if (!enemy.isAlive() && enemy == Dungeon.hero) {
		//           Badges.validateDeathFromEnemyMagic();
		//           Dungeon.fail( this );
		//           GLog.n( Messages.get(this, "bolt_kill") );
		//       } (:129-133)
		// Dungeon.hero is read again here, after the damage, like Java.
		if (!foe->isAlive() && foe == Dungeon::heroChar()) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Shaman::zap() is not implemented yet: it needs "
				"Badges::validateDeathFromEnemyMagic, Dungeon::fail and GLog "
				"(Shaman.java:129-133), which are not ported");
		}

	} else {
		// Java: enemy.sprite.showStatus( CharSprite.NEUTRAL,
		//                                enemy.defenseVerb() ); (:135)
		// The headless sprite is null, so there is nothing to draw; a real
		// sprite would need CharSprite::showStatus, which is unported.
		if (foe->sprite != nullptr) {
			unportedMethod("Shaman::zap()",
			               "CharSprite::showStatus and enemy.defenseVerb() "
			               "(Shaman.java:135)");
		}
	}
}

// Java: public void onZapComplete() (:141-144)
//   zap();
//   next();
void Shaman::onZapComplete() {
	zap();
	next();
}

// Java: @Override public String description() (:146-149)
//   return super.description() + "\n\n" + Messages.get(this, "spell_desc");
// Mob::description() is already the documented refusal for the mob Messages
// chain, so the append is unreachable; the refusal is delegated unchanged.
spd::String Shaman::description() {
	return Mob::description();
}

// Java: public static Class<? extends Shaman> random() (:184-193)
//   float roll = Random.Float();
//   if (roll < 0.4f) return RedShaman.class;
//   else if (roll < 0.8f) return BlueShaman.class;
//   else return PurpleShaman.class;
const spd::Class* Shaman::random() {
	const float roll = Random::Float();

	const char* name;
	if (roll < 0.4f) {
		name = kRedShamanName;
	} else if (roll < 0.8f) {
		name = kBlueShamanName;
	} else {
		name = kPurpleShamanName;
	}

	const spd::Class* const cls = spd::findClass(name);
	if (cls == nullptr) {
		// Java's Class object always exists; a missing registry entry means
		// this port's registration was dropped, never a game state.
		spd::throwJavaException(
			"IllegalStateException",
			"Shaman::random(): %s is not registered", name);
	}
	return cls;
}

// ---------------------------------------------------------------------------
// Shaman$RedShaman (:151-160), $BlueShaman (:162-171), $PurpleShaman
// (:173-182).
// ---------------------------------------------------------------------------

// Java's instance initializer: spriteClass = ShamanSprite.Red.class. The
// nested sprite's JVM binary name uses '$'.
Shaman::RedShaman::RedShaman() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ShamanSprite$Red";
}

const char* Shaman::RedShaman::javaClassName() const {
	return kRedShamanName;
}

// Java: Buff.prolong( enemy, Weakness.class, Weakness.DURATION ); (:158)
void Shaman::RedShaman::debuff(Char* enemy) {
	buffs::Buff::prolong<buffs::Weakness>(refOf(enemy), kWeakness,
	                                     buffs::Weakness::DURATION);
	// Linker anchor, not a call: see kLinkWeakness. The volatile load is what
	// keeps Weakness.cpp.obj (and its registration) in the link.
	(void)kLinkWeakness;
}

Shaman::BlueShaman::BlueShaman() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ShamanSprite$Blue";
}

const char* Shaman::BlueShaman::javaClassName() const {
	return kBlueShamanName;
}

// Java: Buff.prolong( enemy, Vulnerable.class, Vulnerable.DURATION ); (:169)
void Shaman::BlueShaman::debuff(Char* enemy) {
	buffs::Buff::prolong<buffs::Vulnerable>(refOf(enemy), kVulnerable,
	                                       buffs::Vulnerable::DURATION);
	// Linker anchor, not a call: see kLinkVulnerable.
	(void)kLinkVulnerable;
}

Shaman::PurpleShaman::PurpleShaman() {
	spriteClass = "com.shatteredpixel.shatteredpixeldungeon.sprites."
	              "ShamanSprite$Purple";
}

const char* Shaman::PurpleShaman::javaClassName() const {
	return kPurpleShamanName;
}

// Java: Buff.prolong( enemy, Hex.class, Hex.DURATION ); (:180)
void Shaman::PurpleShaman::debuff(Char* enemy) {
	buffs::Buff::prolong<buffs::Hex>(refOf(enemy), kHex,
	                                 buffs::Hex::DURATION);
	// Linker anchor, not a call: see kLinkHex.
	(void)kLinkHex;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
