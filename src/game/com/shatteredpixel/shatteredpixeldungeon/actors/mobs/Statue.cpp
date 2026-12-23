// SPD-MCU -- port of ...actors.mobs.Statue. See Statue.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"

#include <cstring>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/ArmoredStatue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/RatSkull.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";

// -fno-rtti: exact dotted class names stand in for Java's instanceof.
const char* const kGrim =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Grim";
const char* const kCorruptingTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting$CorruptingTracker";
const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";
const char* const kWeaponClassName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";

// Java: private static final String WEAPON = "weapon"; (:78)
const char* const WEAPON = "weapon";

// Dungeon.level for Java's direct dereferences. Named levelOrThrow, never
// requireLevel: Mob's private requireLevel() would hide a same-named helper
// (the Mob-subclass naming rule).
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException", "%s: Dungeon.level is null",
		                        method);
	}
	return *Dungeon::level;
}

// Java: Messages.get(Char.class, ...) -- the Char -> Actor -> Object chain.
const messages::MessageClass* charMessageClass() {
	static const messages::MessageClass kObject{"java.lang.Object", nullptr};
	static const messages::MessageClass kActor{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObject};
	static const messages::MessageClass kChar{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActor};
	return &kChar;
}

// Java's Messages.get(this, ...) walks getClass()'s superclass chain. The port
// has no class object (-fno-rtti), so the chain is spelled out once:
// Statue -> Mob -> Char -> Actor -> Object, exactly the Java hierarchy.
const messages::MessageClass* statueMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kStatueClass{kName, &kMobClass};
	return &kStatueClass;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue", Statue);

}  // namespace

// Java's instance initializers (:43-50 and :198-200). Both run before the
// constructor body in Java, in textual order.
Statue::Statue() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.StatueSprite";

	EXP = 0;
	state = PASSIVE;

	properties_.add(Char::Property::INORGANIC);

	// The second initializer (:198-200): resistances.add(Grim.class).
	resistances.add(spd::String(kGrim));

	HP = HT = 15 + Dungeon::depth * 5;
	defenseSkill_ = 4 + Dungeon::depth;
}

const char* Statue::javaClassName() const {
	return kName;
}

// Java: public void createWeapon( boolean useDecks ) (:63-72)
//   if (useDecks) weapon = (MeleeWeapon) Generator.random(WEAPON);
//   else weapon = (MeleeWeapon) Generator.randomUsingDefaults(WEAPON);
//   levelGenStatue = useDecks;
//   weapon.cursed = false;
//   weapon.enchant( Enchantment.random() );
void Statue::createWeapon(bool useDecks) {
	if (useDecks) {
		weapon_ = std::static_pointer_cast<items::weapon::melee::MeleeWeapon>(
			items::Generator::random(items::Generator::Category::WEAPON));
	} else {
		weapon_ = std::static_pointer_cast<items::weapon::melee::MeleeWeapon>(
			items::Generator::randomUsingDefaults(
				items::Generator::Category::WEAPON));
	}
	levelGenStatue = useDecks;
	requireWeapon().cursed = false;
	// Enchantment::random() is fully ported (the whole weapon-enchantment
	// family is registered); the argument is evaluated before enchant(),
	// exactly like Java.
	requireWeapon().enchant(items::weapon::Weapon::Enchantment::random());
}

// Java: public Weapon weapon() (:74-76)
items::weapon::Weapon* Statue::weapon() {
	return weapon_.get();
}

// Java NPEs at weapon.xxx when no weapon was generated; the port refuses.
items::weapon::Weapon& Statue::requireWeapon() {
	if (weapon_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Statue: the weapon is null (Java NPEs at weapon, Statue.java)");
	}
	return *weapon_;
}

// Java: storeInBundle (:80-84)
void Statue::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	// Java's put(key, null) writes nothing, which putBundlable reproduces.
	bundle.putBundlable(WEAPON, weapon_.get());
}

// Java: restoreFromBundle (:86-90)
//   super.restoreFromBundle(bundle);
//   weapon = (Weapon)bundle.get( WEAPON );
void Statue::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);

	spd::Bundlable* const raw = bundle.get(WEAPON);
	if (raw == nullptr) {
		// A missing key is Java's null.
		weapon_ = nullptr;
		return;
	}

	// -fno-rtti has no runtime hierarchy table, so Java's blind (Weapon) cast
	// is the port's established blind Bundlable downcast (the Thief::restore
	// rule): the package check rejects the common corrupt case, then Weapon's
	// class contract is checked before the Ref is adopted.
	if (std::strncmp(raw->javaClassName(), kItemsPrefix,
	                 std::strlen(kItemsPrefix)) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"Statue::restoreFromBundle(): %s cannot be cast to Weapon",
			raw->javaClassName());
	}
	items::Item* const asItem = static_cast<items::Item*>(raw);
	if (!asItem->isInstanceOf(kWeaponClassName)) {
		spd::throwJavaException(
			"ClassCastException",
			"Statue::restoreFromBundle(): %s cannot be cast to Weapon",
			raw->javaClassName());
	}
	weapon_ = spd::Ref<items::weapon::Weapon>(
		static_cast<items::weapon::Weapon*>(asItem));
}

// Java: return weapon.damageRoll(this); (:93)
int32_t Statue::damageRoll() {
	return requireWeapon().damageRoll(this);
}

// Java: return (int)((9 + Dungeon.depth) * weapon.accuracyFactor( this,
// target )); (:98-99)
int32_t Statue::attackSkill(Char* target) {
	const int32_t base = 9 + Dungeon::depth;
	return static_cast<int32_t>(
		static_cast<float>(base) * requireWeapon().accuracyFactor(this, target));
}

// Java: return super.attackDelay()*weapon.delayFactor( this ); (:103-104)
float Statue::attackDelay() {
	const float base = Mob::attackDelay();
	return base * requireWeapon().delayFactor(this);
}

// Java: return super.canAttack(enemy) || weapon.canReach(this, enemy.pos);
// (:108-109). The short-circuit is preserved: an adjacent target never
// reaches canReach.
bool Statue::canAttack(Char* enemy) {
	if (Mob::canAttack(enemy)) {
		return true;
	}
	return requireWeapon().canReach(this, enemy->pos);
}

// Java: return super.drRoll() + Random.NormalIntRange(0, Dungeon.depth +
// weapon.defenseFactor(this)); (:114)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right.
int32_t Statue::drRoll() {
	const int32_t base = Char::drRoll();
	return base +
	       Random::NormalIntRange(0, Dungeon::depth +
	                                    requireWeapon().defenseFactor(this));
}

// Java: @Override public boolean add(Buff buff) (:117-126)
//   if (super.add(buff)) {
//       if (state == PASSIVE && buff.type == Buff.buffType.NEGATIVE) {
//           state = HUNTING;
//       }
//       return true;
//   }
//   return false;
bool Statue::add(const spd::Ref<buffs::Buff>& buff) {
	if (Mob::add(buff)) {
		if (state == PASSIVE &&
		    buff->type == buffs::Buff::buffType::NEGATIVE) {
			state = HUNTING;
		}
		return true;
	}
	return false;
}

// Java: @Override public void damage( int dmg, Object src ) (:128-136)
void Statue::damage(int32_t dmg, const Char::DamageSource& src) {
	if (state == PASSIVE) {
		state = HUNTING;
	}
	Mob::damage(dmg, src);
}

// Java: @Override public int attackProc( Char enemy, int damage ) (:138-147)
int32_t Statue::attackProc(Char* enemy, int32_t damage) {
	damage = Mob::attackProc(enemy, damage);
	damage = requireWeapon().proc(this, enemy, damage);
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Statue::attackProc(): enemy is null (Java NPEs at "
			"enemy.isAlive, Statue.java:142)");
	}
	if (!enemy->isAlive() && enemy == Dungeon::heroChar()) {
		// Java: Dungeon.fail(this);
		//       GLog.n( Messages.capitalize(Messages.get(Char.class, "kill",
		//                                        name())) );
		Dungeon::fail(spd::findClass(javaClassName()));
		utils::GLog::n(messages::Messages::capitalize(
			messages::Messages::get(charMessageClass(), "kill", name())));
	}
	return damage;
}

// Java: @Override public void beckon( int cell ) (:149-154)
//   if (state != PASSIVE) super.beckon(cell);
//
// C++ SHADOW of the non-virtual Mob::beckon -- see Statue.h.
void Statue::beckon(int cell) {
	if (state != PASSIVE) {
		Mob::beckon(cell);
	}
}

// Java: @Override public void die( Object cause ) (:156-164)
//   // silently duplicated in this case, so don't drop original weapon
//   if (buff(Corrupting.CorruptingTracker.class) == null) {
//       weapon.identify(false);
//       Dungeon.level.drop(weapon, pos).sprite.drop();
//   }
//   super.die(cause);
void Statue::die() {
	if (buff(kCorruptingTracker) == nullptr) {
		requireWeapon().identify(false);
		const spd::Ref<items::Heap> heap =
			levelOrThrow("Statue::die()").drop(weapon_, pos);
		// Java: .sprite.drop(); -- a null sprite is a no-op headless (Java
		// would NPE).
		if (heap->sprite != nullptr) {
			heap->sprite->drop();
		}
	}
	Mob::die();
}

// Java: @Override public Notes.Landmark landmark() (:166-169)
//   return levelGenStatue ? Notes.Landmark.STATUE : null;
const char* Statue::landmark() {
	return levelGenStatue
	           ? "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	             "Landmark.STATUE"
	           : nullptr;
}

// Java: @Override public void destroy() (:171-177)
//   if (landmark() != null) Notes.remove(landmark());
//   super.destroy();
void Statue::destroy() {
	// Java: Notes.remove(landmark()); -- a null landmark never matches a
	// record, so skipping it is Java's no-op.
	if (landmark() != nullptr) {
		journal::Notes::remove(journal::Notes::landmarkValueOf(landmark()));
	}
	Mob::destroy();
}

// Java: @Override public float spawningWeight() (:179-182) -- return 0f;
float Statue::spawningWeight() {
	return 0.0f;
}

// Java: @Override public boolean reset() (:184-187) -- return true;
bool Statue::reset() {
	return true;
}

// Java: @Override public String description() (:189-196)
spd::String Statue::description() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");
	if (weapon_ != nullptr) {
		desc = desc + "\n\n";
		desc = desc + messages::Messages::get(messageClass(), "desc_weapon",
		                                     weapon_->name());
	}
	return desc;
}

const messages::MessageClass* Statue::messageClass() const {
	return statueMessageClass();
}

// Java: public static Statue random() (:202-204) -- return random( true );
spd::Ref<Statue> Statue::random() {
	return random(true);
}

// Java: public static Statue random( boolean useDecks ) (:206-222)
spd::Ref<Statue> Statue::random(bool useDecks) {
	spd::Ref<Statue> statue;
	float altChance =
		1 / 10.0f * items::trinkets::RatSkull::exoticChanceMultiplier();
	// rat skull is 1/2 as effective here
	if (altChance > 0.1f) altChance = (altChance + 0.1f) / 2.0f;
	if (Random::Float() < altChance) {
		statue = spd::makeRef<ArmoredStatue>();
	} else {
		statue = spd::makeRef<Statue>();
	}

	// calls to RNG vary based on statue type, which is influenced by rat skull
	Random::pushGenerator(Random::Long());
	statue->createWeapon(useDecks);
	Random::popGenerator();

	return statue;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
