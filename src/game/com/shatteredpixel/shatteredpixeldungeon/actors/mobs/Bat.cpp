// SPD-MCU -- port of ...actors.mobs.Bat. See Bat.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bat.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bat";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bat", Bat);
}  // namespace

// Java's instance initializer (:35-49).
Bat::Bat() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.BatSprite";

	HP = HT = 30;
	defenseSkill_ = 15;
	baseSpeed = 2.0f;

	EXP = 7;
	maxLvl = 15;

	flying = true;

	loot =
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
	lootChance_ = 0.1667f;  // by default, see lootChance()
}

const char* Bat::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 5, 18 ); (:53)
int32_t Bat::damageRoll() {
	return Random::NormalIntRange(5, 18);
}

// Java: return 16; (:58)
int32_t Bat::attackSkill(Char* target) {
	(void)target;
	return 16;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 4); (:63)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right. Mob does not override
// drRoll(), so super.drRoll() is Char's.
int32_t Bat::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 4);
}

// Java: @Override public void die(Object cause) (:67-70)
//   flying = false;
//   super.die(cause);
void Bat::die() {
	flying = false;
	Mob::die();
}

// Java: @Override public int attackProc(Char enemy, int damage) (:73-83)
//   damage = super.attackProc( enemy, damage );
//   int reg = Math.min( damage - 4, HT - HP );
//   if (reg > 0) {
//       HP += reg;
//       sprite.showStatusWithIcon(CharSprite.POSITIVE, Integer.toString(reg),
//                                 FloatingText.HEALING);
//   }
//   return damage;
int32_t Bat::attackProc(Char* enemy, int32_t damage) {
	// Mob does not override attackProc(), so super.attackProc() is Char's.
	damage = Mob::attackProc(enemy, damage);

	const int32_t reg = spd::Math::min(damage - 4, HT - HP);
	if (reg > 0) {
		HP += reg;
		// Java: sprite.showStatusWithIcon(...). The sprite package is
		// unported: with the headless null sprite there is nothing to draw,
		// and a real sprite would need CharSprite (which does not exist yet),
		// so refuse loudly rather than drop the visual silently.
		// Mob::sprite() (Java's method) hides Char's `sprite` field, so the
		// field is read through a base-qualified cast, like Mob::spriteField.
		if (static_cast<const Char&>(*this).sprite != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Bat::attackProc() is not implemented yet: it needs "
				"CharSprite::showStatusWithIcon and FloatingText.HEALING "
				"(Bat.java:79), which are not ported");
		}
	}

	return damage;
}

// Java: @Override public float lootChance() (:86-88)
//   return super.lootChance() * ((7f - Dungeon.LimitedDrops.BAT_HP.count) / 7f);
// The inner parentheses are load-bearing: Java divides before multiplying.
// Mob::lootChance() is the hero-less field read; with a hero it refuses
// (RingOfWealth/talents/trinkets are unported). The receiver is evaluated
// first, like Java, so a refusal happens before the counter is read.
float Bat::lootChance() {
	const float base = Mob::lootChance();
	return base *
	       ((7.0f - static_cast<float>(Dungeon::LimitedDrops::BAT_HP.count)) /
	        7.0f);
}

// Java: @Override public Item createLoot() (:91-94)
//   Dungeon.LimitedDrops.BAT_HP.count++;
//   return super.createLoot();
spd::Ref<items::Item> Bat::createLoot() {
	Dungeon::LimitedDrops::BAT_HP.count++;
	return Mob::createLoot();
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
