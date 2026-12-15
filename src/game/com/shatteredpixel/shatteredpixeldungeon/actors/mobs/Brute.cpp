// SPD-MCU -- port of ...actors.mobs.Brute. See Brute.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Brute.h"

#include <cmath>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute";
// The JVM binary name of the static nested class: '$', not '.'.
const char* const kRageName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute$BruteRage";

// Java: private static final String HAS_RAGED = "has_raged"; (:114)
const char* const HAS_RAGED = "has_raged";

// -fno-rtti: exact dotted names stand in for Java's instanceof / class tests.
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";
const char* const kAscensionBuffBlocker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge$AscensionBuffBlocker";
const char* const kTransmogRat =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify$TransmogRat";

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute", Brute);
const bool kRageRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute$BruteRage",
	Brute::BruteRage);

}  // namespace

// Java's instance initializer (:42-53).
Brute::Brute() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.BruteSprite";

	HP = HT = 40;
	defenseSkill_ = 15;

	EXP = 8;
	maxLvl = 16;

	loot = "com.shatteredpixel.shatteredpixeldungeon.items.Gold";
	lootChance_ = 0.5f;
}

const char* Brute::javaClassName() const {
	return kName;
}

// Java: return buff(BruteRage.class) != null ?
//         Random.NormalIntRange( 15, 40 ) :
//         Random.NormalIntRange( 5, 25 ); (:58-61)
// Char::buff is Java's exact-class match (Char.java:1203), so ArmoredRage
// does NOT satisfy this check -- exactly like Java.
int32_t Brute::damageRoll() {
	if (buff(kRageName) != nullptr) {
		return Random::NormalIntRange(15, 40);
	}
	return Random::NormalIntRange(5, 25);
}

// Java: return 20; (:66)
int32_t Brute::attackSkill(Char* target) {
	(void)target;
	return 20;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 8); (:71)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll, so super is Char's.
int32_t Brute::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 8);
}

// Java: @Override public void die(Object cause) (:74-81)
//   super.die(cause);
//   if (cause == Chasm.class){ hasRaged = true; }
//
// The cause parameter is gone with Char's (Char.h documents the same drop).
// Chasm is unported, and every death this build can produce comes from the
// ported paths, which never carry Chasm as a cause -- Char::die's falling
// visual is unported too. So falling through equals Java for every reachable
// cause; the one unrepresentable case is documented rather than guessed
// (setting hasRaged unconditionally would change non-Chasm deaths).
void Brute::die() {
	Mob::die();
}

// Java: @Override public boolean isAlive() (:86-101)
//   if (super.isAlive()){
//       return true;
//   } else {
//       if (!hasRaged){
//           triggerEnrage();
//       }
//       if (rage == null){
//           for (BruteRage b : buffs(BruteRage.class)){
//               rage = b;
//           }
//       }
//       return rage != null && rage.shielding() > 0;
//   }
//
// C++ const because the frozen Char.h declares isAlive() const. Java mutates
// here (the enrage), and omitting that would silently lose the mechanic, so
// the mutation goes through exactly one const_cast on an object that is never
// actually const (mobs are always heap-allocated through Refs).
bool Brute::isAlive() const {
	if (Char::isAlive()) {
		return true;
	}

	Brute& self = const_cast<Brute&>(*this);

	if (!self.hasRaged) {
		self.triggerEnrage();
	}
	if (self.rage == nullptr) {
		// buffs(name) is Java's Class.isInstance filter, so an ArmoredRage
		// (a BruteRage subclass) is found too, exactly like Java.
		for (const spd::Ref<buffs::Buff>& b : self.buffs(kRageName)) {
			self.rage = std::static_pointer_cast<BruteRage>(b);
		}
	}
	return self.rage != nullptr && self.rage->shielding() > 0;
}

// Java: protected void triggerEnrage() (:103-112)
//   rage = Buff.affect(this, BruteRage.class);
//   rage.setShield(HT/2 + 4);
//   sprite.showStatusWithIcon( CharSprite.POSITIVE,
//       Integer.toString(HT/2), FloatingText.SHIELDING );
//   if (Dungeon.level.heroFOV[pos]) {
//       SpellSprite.show( this, SpellSprite.BERSERK);
//   }
//   spend( TICK );
//   hasRaged = true;
void Brute::triggerEnrage() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Brute::triggerEnrage(): this Brute has no shared owner; "
			"construct it with spd::makeRef or the class registry");
	}

	rage = buffs::Buff::affect<BruteRage>(shared_from_this(), kRageName);
	rage->setShield(HT / 2 + 4);

	// Java: sprite.showStatusWithIcon(...) -- CharSprite and FloatingText are
	// unported. The headless sprite is null; a real one refuses loudly.
	if (static_cast<Char&>(*this).sprite != nullptr) {
		unportedMethod("Brute::triggerEnrage()",
		               "CharSprite::showStatusWithIcon and FloatingText."
		               "SHIELDING (Brute.java:106)");
	}

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Brute::triggerEnrage(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.heroFOV, Brute.java:107)");
	}
	levels::Level& level = *Dungeon::level;
	if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Brute::triggerEnrage(): pos %d outside heroFOV (length %d; "
			"Java threw at Brute.java:107)",
			pos, static_cast<int>(level.heroFOV.size()));
	}
	if (level.heroFOV[static_cast<size_t>(pos)] != 0) {
		// Java: SpellSprite.show(this, SpellSprite.BERSERK) -- unported VFX.
		// Skipped headless like every other visual (Healing.cpp:50); a real
		// sprite would need the unported SpellSprite, so refuse that loudly.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			unportedMethod("Brute::triggerEnrage()",
			               "SpellSprite::show(SpellSprite.BERSERK) "
			               "(Brute.java:107-109)");
		}
	}

	spend(TICK);
	hasRaged = true;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:116-120)
void Brute::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putBool(HAS_RAGED, hasRaged);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:122-126)
// Java's JSONObject.getBoolean throws when the key is missing; the port's
// Bundle::getBoolean follows org.json's opt-style fallback and returns false
// (compat/Bundle.cpp). A save written by the game always carries the key.
void Brute::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	hasRaged = bundle.getBoolean(HAS_RAGED);
}

// Port seam: AscensionChallenge.statModifier(Char) (AscensionChallenge.java:
// 105-125). The unported pieces are refused in Java's own order:
//   * no hero, or the hero has no AscensionChallenge -> exactly 1;
//   * TransmogRat remaps the char to its original -> unported;
//   * AscensionBuffBlocker -> exactly 1f;
//   * the modifiers map -> unported.
float Brute::ascensionStatModifier(Char& ch) {
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr || hero->buff(kAscensionChallenge) == nullptr) {
		return 1.0f;
	}

	// Java: if (ch instanceof Ratmogrify.TransmogRat) ch = ...getOriginal();
	// -fno-rtti: TransmogRat is unported, so an exact-name test covers every
	// representable instance (a test double can only claim the exact name).
	if (std::strcmp(ch.javaClassName(), kTransmogRat) == 0) {
		unportedMethod("AscensionChallenge::statModifier",
		               "Ratmogrify.TransmogRat::getOriginal "
		               "(AscensionChallenge.java:110-112)");
	}

	// Java: if (ch.buff(AscensionBuffBlocker.class) != null) return 1f;
	if (ch.buff(kAscensionBuffBlocker) != nullptr) {
		return 1.0f;
	}

	unportedMethod("AscensionChallenge::statModifier",
	               "the AscensionChallenge modifiers map "
	               "(AscensionChallenge.java:118-125)");
}

// Port seam: Math.round(base * statModifier(target)). `base` is 4 for
// BruteRage and 1 for ArmoredRage; the product is a float in Java, so
// Math.round(float) -- floor(x + 0.5f) -- is spd::Math::round's float overload.
int32_t Brute::rageAbsorbAmount(Char& target, int32_t base) {
	const float factor = ascensionStatModifier(target);
	return spd::Math::round(static_cast<float>(base) * factor);
}

// ---------------------------------------------------------------------------
// Brute$BruteRage (:128-169).
// ---------------------------------------------------------------------------

// Java's instance initializer (:130-132).
Brute::BruteRage::BruteRage() {
	type = buffType::POSITIVE;
}

// Java: @Override public boolean act() (:134-151)
bool Brute::BruteRage::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BruteRage::act(): target is null (Java NPEs at target.HP, "
			"Brute.java:137)");
	}

	if (target->HP > 0) {
		detach();
		return true;
	}

	absorbDamage(Brute::rageAbsorbAmount(*target, 4));

	if (shielding() <= 0) {
		target->die();
	}

	spend(TICK);

	return true;
}

// Java: @Override public void detach() (:153-157)
//   super.detach();
//   decShield(shielding()); //clear shielding to track that this was detached
void Brute::BruteRage::detach() {
	ShieldBuff::detach();
	decShield(shielding());
}

// Java: @Override public int icon() (:159-162)
int32_t Brute::BruteRage::icon() {
	return ui::BuffIndicator::FURY;
}

// Java: @Override public String desc() (:164-167)
spd::String Brute::BruteRage::desc() {
	return messages::Messages::get(messageClass(), "desc", shielding());
}

const char* Brute::BruteRage::javaClassName() const {
	return kRageName;
}

bool Brute::BruteRage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kRageName) == 0 ||
	       ShieldBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Brute::BruteRage::messageClass() const {
	static const messages::MessageClass kChain{
		kRageName, ShieldBuff::messageClass()};
	return &kChain;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
