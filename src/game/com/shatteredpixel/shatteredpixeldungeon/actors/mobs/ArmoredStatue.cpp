// SPD-MCU -- port of ...actors.mobs.ArmoredStatue. See ArmoredStatue.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/ArmoredStatue.h"

#include <cstring>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue";

// Java: private static final String ARMOR = "armor"; (:59)
const char* const ARMOR = "armor";

// -fno-rtti: exact dotted class names stand in for Java's instanceof.
const char* const kCorruptingTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting$CorruptingTracker";
const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";
const char* const kArmorClassName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

// Loud refusal for a dependency that has no port yet (same policy as Mob.cpp's
// unportedMethod).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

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

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue",
	ArmoredStatue);

}  // namespace

// Java's initializer (:37-39) repeats spriteClass = StatueSprite.class, which
// Statue's constructor already set; then the constructor doubles HP (:43-48).
// Java: public ArmoredStatue() (:43-48)
//   super();
//   //double HP
//   HP = HT = 30 + Dungeon.depth * 10;
ArmoredStatue::ArmoredStatue() {
	HP = HT = 30 + Dungeon::depth * 10;
}

const char* ArmoredStatue::javaClassName() const {
	return kName;
}

// Java: @Override public void createWeapon(boolean useDecks) (:50-57)
//   super.createWeapon(useDecks);
//   armor = Generator.randomArmor();
//   armor.cursed = false;
//   armor.inscribe(Armor.Glyph.random());
void ArmoredStatue::createWeapon(bool useDecks) {
	Statue::createWeapon(useDecks);
	armor_ = std::static_pointer_cast<items::armor::Armor>(
		items::Generator::randomArmor());
	requireArmor().cursed = false;
	// Glyph::random() is a loud stub in this build (no glyph is ported); the
	// argument is evaluated before inscribe(), exactly like Java.
	requireArmor().inscribe(items::armor::Armor::Glyph::random());
}

// Java NPEs at armor.xxx when no armor was generated; the port refuses.
items::armor::Armor& ArmoredStatue::requireArmor() {
	if (armor_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ArmoredStatue: the armor is null (Java NPEs at armor, "
			"ArmoredStatue.java)");
	}
	return *armor_;
}

// Java: storeInBundle (:61-65)
void ArmoredStatue::storeInBundle(spd::Bundle& bundle) const {
	Statue::storeInBundle(bundle);
	// Java's put(key, null) writes nothing, which putBundlable reproduces.
	bundle.putBundlable(ARMOR, armor_.get());
}

// Java: restoreFromBundle (:67-71)
//   super.restoreFromBundle(bundle);
//   armor = (Armor)bundle.get( ARMOR );
void ArmoredStatue::restoreFromBundle(spd::Bundle& bundle) {
	Statue::restoreFromBundle(bundle);

	spd::Bundlable* const raw = bundle.get(ARMOR);
	if (raw == nullptr) {
		// A missing key is Java's null.
		armor_ = nullptr;
		return;
	}

	// The Thief::restore rule: package sanity check, then Armor's class
	// contract, before adopting the Ref.
	if (std::strncmp(raw->javaClassName(), kItemsPrefix,
	                 std::strlen(kItemsPrefix)) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"ArmoredStatue::restoreFromBundle(): %s cannot be cast to Armor",
			raw->javaClassName());
	}
	items::Item* const asItem = static_cast<items::Item*>(raw);
	if (!asItem->isInstanceOf(kArmorClassName)) {
		spd::throwJavaException(
			"ClassCastException",
			"ArmoredStatue::restoreFromBundle(): %s cannot be cast to Armor",
			raw->javaClassName());
	}
	armor_ = spd::Ref<items::armor::Armor>(
		static_cast<items::armor::Armor*>(asItem));
}

// Java: return super.drRoll() + Random.NormalIntRange( armor.DRMin(),
// armor.DRMax() ); (:75)
int32_t ArmoredStatue::drRoll() {
	const int32_t base = Statue::drRoll();
	return base + Random::NormalIntRange(requireArmor().DRMin(),
	                                     requireArmor().DRMax());
}

// Java: public Armor armor() (:78-81)
items::armor::Armor* ArmoredStatue::armor() {
	return armor_.get();
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:83-87)
//   damage = armor.proc(enemy, this, damage);
//   return super.defenseProc(enemy, damage);
int32_t ArmoredStatue::defenseProc(Char* enemy, int32_t damage) {
	damage = requireArmor().proc(enemy, this, damage);
	return Mob::defenseProc(enemy, damage);
}

// Java: @Override public int glyphLevel(Class<? extends Armor.Glyph> cls)
// (:89-96)
//   if (armor != null && armor.hasGlyph(cls, this)){
//       return Math.max(super.glyphLevel(cls), armor.buffedLvl());
//   } else {
//       return super.glyphLevel(cls);
//   }
int32_t ArmoredStatue::glyphLevel(const char* glyphClassName) {
	if (armor_ != nullptr && armor_->hasGlyph(glyphClassName, this)) {
		return spd::Math::max(Mob::glyphLevel(glyphClassName),
		                      armor_->buffedLvl());
	}
	return Mob::glyphLevel(glyphClassName);
}

// Java: @Override public CharSprite sprite() (:98-107) -- gets super.sprite()
// (StatueSprite) and calls setArmor(armor.tier), or setArmor(3) without armor.
// CharSprite is unported, so Mob::sprite() is the loud refusal for the whole
// visual.
actors::sprites::CharSprite* ArmoredStatue::sprite() {
	return Mob::sprite();
}

// Java: @Override public int defenseSkill(Char enemy) (:109-112)
//   return Math.round(armor.evasionFactor(this, super.defenseSkill(enemy)));
int32_t ArmoredStatue::defenseSkill(Char* enemy) {
	const float evasion =
		static_cast<float>(Mob::defenseSkill(enemy));
	return spd::Math::round(requireArmor().evasionFactor(*this, evasion));
}

// Java: @Override public void die( Object cause ) (:114-122)
//   // silently duplicated in this case, so don't drop original armor
//   if (buff(Corrupting.CorruptingTracker.class) == null) {
//       armor.identify(false);
//       Dungeon.level.drop(armor, pos).sprite.drop();
//   }
//   super.die(cause);
void ArmoredStatue::die() {
	if (buff(kCorruptingTracker) == nullptr) {
		requireArmor().identify(false);
		levelOrThrow("ArmoredStatue::die()").drop(armor_, pos);
		unportedMethod("ArmoredStatue::die()",
		               "Heap::sprite.drop (ArmoredStatue.java:119)");
	}
	Statue::die();
}

// Java: @Override public String description() (:124-131)
spd::String ArmoredStatue::description() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");
	if (weapon_ != nullptr && armor_ != nullptr) {
		desc = desc + "\n\n";
		desc = desc + messages::Messages::get(messageClass(), "desc_arm_wep",
		                                     weapon_->name(), armor_->name());
	}
	return desc;
}

const messages::MessageClass* ArmoredStatue::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           Statue::messageClass()};
	return &kChain;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
