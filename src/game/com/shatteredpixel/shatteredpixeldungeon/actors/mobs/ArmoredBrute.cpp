// SPD-MCU -- port of ...actors.mobs.ArmoredBrute. See ArmoredBrute.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/ArmoredBrute.h"

#include <cstring>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/generated_armor_pieces.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredBrute";
// The JVM binary name of the static nested class: '$', not '.'.
const char* const kArmoredRageName = "com.shatteredpixel.shatteredpixeldungeon."
                                    "actors.mobs.ArmoredBrute$ArmoredRage";

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredBrute",
	ArmoredBrute);
const bool kRageRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredBrute$"
	"ArmoredRage",
	ArmoredBrute::ArmoredRage);

}  // namespace

// Java's instance initializer (:39-45).
ArmoredBrute::ArmoredBrute() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ShieldedSprite";

	// Java: loot = Generator.Category.ARMOR; lootChance = 1f;
	// The port's split loot slots: Java reassigns the one Object that Brute's
	// initializer set to Gold.class, so the Class slot must be cleared.
	loot = nullptr;
	lootCategory = items::Generator::Category::ARMOR;
	lootChance_ = 1.0f;  // see createLoot
}

const char* ArmoredBrute::javaClassName() const {
	return kName;
}

// Java: @Override public int damageRoll() (:47-52)
//   return buff(ArmoredRage.class) != null ?
//           Random.NormalIntRange( 15, 40 ) :
//           Random.NormalIntRange( 5, 25 );
int32_t ArmoredBrute::damageRoll() {
	if (buff(kArmoredRageName) != nullptr) {
		return Random::NormalIntRange(15, 40);
	}
	return Random::NormalIntRange(5, 25);
}

// Java: @Override public int drRoll() (:54-57)
//   return super.drRoll() + 4; //4-12 DR total
// super is Brute's drRoll (Char's draw, then NormalIntRange(0, 8)).
int32_t ArmoredBrute::drRoll() {
	return Brute::drRoll() + 4;
}

// Java: @Override protected void triggerEnrage () (:59-68)
//   Buff.affect(this, ArmoredRage.class).setShield(HT/2 + 1);
//   sprite.showStatusWithIcon( CharSprite.POSITIVE,
//       Integer.toString(HT/2), FloatingText.SHIELDING );
//   if (Dungeon.level.heroFOV[pos]) {
//       sprite.showStatus( CharSprite.WARNING, Messages.get(this, "enraged") );
//   }
//   spend( TICK );
//   hasRaged = true;
//
// Note that Java does NOT store the buff in Brute's `rage` cache; isAlive()
// re-finds it through buffs(BruteRage.class), which ArmoredRage satisfies.
void ArmoredBrute::triggerEnrage() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ArmoredBrute::triggerEnrage(): this ArmoredBrute has no shared "
			"owner; construct it with spd::makeRef or the class registry");
	}

	buffs::Buff::affect<ArmoredRage>(shared_from_this(), kArmoredRageName)
		->setShield(HT / 2 + 1);

	// Java: sprite.showStatusWithIcon(...) -- CharSprite and FloatingText are
	// unported. The headless sprite is null; a real one refuses loudly.
	if (static_cast<Char&>(*this).sprite != nullptr) {
		unportedMethod("ArmoredBrute::triggerEnrage()",
		               "CharSprite::showStatusWithIcon and FloatingText."
		               "SHIELDING (ArmoredBrute.java:62)");
	}

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"ArmoredBrute::triggerEnrage(): Dungeon.level is null (Java NPEs "
			"at Dungeon.level.heroFOV, ArmoredBrute.java:63)");
	}
	levels::Level& level = *Dungeon::level;
	if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ArmoredBrute::triggerEnrage(): pos %d outside heroFOV (length "
			"%d; Java threw at ArmoredBrute.java:63)",
			pos, static_cast<int>(level.heroFOV.size()));
	}
	if (level.heroFOV[static_cast<size_t>(pos)] != 0) {
		// Java: sprite.showStatus(WARNING, Messages.get(this, "enraged")).
		// Sprite-only: skipped headless (null sprite, like Healing.cpp:50);
		// a real sprite would need the unported CharSprite, so refuse it.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			unportedMethod("ArmoredBrute::triggerEnrage()",
			               "CharSprite::showStatus and Messages.get(this, "
			               "\"enraged\") (ArmoredBrute.java:63-65)");
		}
	}

	spend(TICK);
	hasRaged = true;
}

// Java: @Override public Item createLoot() (:70-76)
//   if (Random.Int( 4 ) == 0) {
//       return new PlateArmor().random();
//   }
//   return new ScaleArmor().random();
//
// The draw happens first, in Java's order. Armor::random() is itself a loud
// stub in this build (it needs ParchmentScrap and Glyph), so the method cannot
// return an item yet; when it lands this returns the same object Java did
// (Item.random() returns `this`).
spd::Ref<items::Item> ArmoredBrute::createLoot() {
	spd::Ref<items::Item> armor;
	if (Random::Int(4) == 0) {
		armor = spd::makeRef<items::armor::PlateArmor>();
	} else {
		armor = spd::makeRef<items::armor::ScaleArmor>();
	}
	armor->random();
	return armor;
}

// ---------------------------------------------------------------------------
// ArmoredBrute$ArmoredRage (:79-100).
// ---------------------------------------------------------------------------

// Java: @Override public boolean act() (:81-98)
//   if (target.HP > 0){
//       detach();
//       return true;
//   }
//   absorbDamage( Math.round(AscensionChallenge.statModifier(target)) );
//   if (shielding() <= 0){
//       target.die(null);
//   }
//   spend( 3*TICK );
//   return true;
bool ArmoredBrute::ArmoredRage::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ArmoredRage::act(): target is null (Java NPEs at target.HP, "
			"ArmoredBrute.java:84)");
	}

	if (target->HP > 0) {
		detach();
		return true;
	}

	absorbDamage(Brute::rageAbsorbAmount(*target, 1));

	if (shielding() <= 0) {
		target->die();
	}

	spend(3 * TICK);

	return true;
}

const char* ArmoredBrute::ArmoredRage::javaClassName() const {
	return kArmoredRageName;
}

bool ArmoredBrute::ArmoredRage::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kArmoredRageName) == 0 ||
	       Brute::BruteRage::isInstanceOf(javaClassName);
}

const messages::MessageClass* ArmoredBrute::ArmoredRage::messageClass() const {
	static const messages::MessageClass kChain{
		kArmoredRageName, Brute::BruteRage::messageClass()};
	return &kChain;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
