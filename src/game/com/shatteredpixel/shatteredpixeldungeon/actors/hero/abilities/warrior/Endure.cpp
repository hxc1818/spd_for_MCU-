// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.warrior.Endure (SPN v4.0.3), implementation. Endure.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Endure.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace warrior {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Endure";
const char* const kEndureTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Endure$EndureTracker";
// Combo is unported; the dotted name is how the port asks a Char for it.
const char* const kCombo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo";

// Java: public static String ENDURING/DAMAGE_BONUS/HITS_LEFT (:159-161).
const char* const ENDURING = "enduring";
const char* const DAMAGE_BONUS = "damage_bonus";
const char* const HITS_LEFT = "hits_left";

// Buff::prolong needs the shared reference Java's GC always had.
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); the buff factory needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// Java dereferences Dungeon.hero directly (NPE when null).
Hero& requireHero(const char* where) {
	if (!Dungeon::hero) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:73-75).
EndureTracker::EndureTracker() {
	type = buffType::POSITIVE;
}

// Java (:82-85).
int32_t EndureTracker::icon() {
	return enduring ? ui::BuffIndicator::NONE : ui::BuffIndicator::ARMOR;
}

// Java (:87-90): icon.hardlight(1, 0, 0).
void EndureTracker::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.0f, 0.0f);
}

// Java (:92-95).
float EndureTracker::iconFadePercent() {
	return spd::Math::max(0.0f, (10.0f - visualcooldown()) / 10.0f);
}

// Java (:97-100).
spd::String EndureTracker::desc() {
	return messages::Messages::get(messageClass(), "desc", damageBonus,
	                              hitsLeft);
}

// Java (:102-115). `damageBonus += damage/2` is an int compound assignment in
// Java: the sum is computed in float and truncated back to int.
float EndureTracker::adjustDamageTaken(float damage) {
	if (enduring) {
		damageBonus = static_cast<int32_t>(damageBonus + damage / 2.0f);

		float damageMulti = 0.5f;
		Hero& hero = requireHero("Endure$EndureTracker::adjustDamageTaken");
		if (hero.hasTalent(Talent::SHRUG_IT_OFF)) {
			// total damage reduction is 60%/68%/74%/80%, based on points in
			// talent. Java widens the float literal 0.8f to double before
			// Math.pow, and the compound assignment narrows the product back.
			damageMulti = static_cast<float>(
				static_cast<double>(damageMulti) *
				spd::Math::pow(static_cast<double>(0.8f),
				               static_cast<double>(
					               hero.pointsInTalent(Talent::SHRUG_IT_OFF))));
		}

		return damage * damageMulti;
	}
	return damage;
}

// Java (:117-143). The Speck/SpellSprite/Sample tail is sprite/audio-only and
// skipped (CharSprite is unported, the only representable sprite is null).
void EndureTracker::endEnduring() {
	if (!enduring) {
		return;
	}

	enduring = false;
	Hero& hero = requireHero("Endure$EndureTracker::endEnduring");
	damageBonus = static_cast<int32_t>(
		damageBonus *
		(1.0f + 0.15f * hero.pointsInTalent(Talent::SUSTAINED_RETRIBUTION)));

	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Endure$EndureTracker::endEnduring: target is null (Java NPE'd at "
			"target.pos, Endure.java:127)");
	}
	levels::Level& level = requireLevel("Endure$EndureTracker::endEnduring");

	int nearby = 0;
	for (const spd::Ref<Actor>& actor : Actor::chars()) {
		Char* const ch = actor->asChar();
		if (ch != nullptr && ch->alignment == Char::Alignment::ENEMY &&
		    level.distance(target->pos, ch->pos) <= 2) {
			nearby++;
		}
	}
	damageBonus = static_cast<int32_t>(
		damageBonus *
		(1.0f + (nearby * 0.05f *
		         hero.pointsInTalent(Talent::EVEN_THE_ODDS))));

	hitsLeft = 1 + hero.pointsInTalent(Talent::SUSTAINED_RETRIBUTION);
	damageBonus /= hitsLeft;

	if (damageBonus > 0) {
		// Java: target.sprite.centerEmitter().start(Speck.SCREAM...);
		// Sample.INSTANCE.play(Assets.Sounds.CHALLENGE);
		// SpellSprite.show(target, SpellSprite.BERSERK); -- visuals only.
	} else {
		detach();
	}
}

// Java (:145-157).
float EndureTracker::damageFactor(float damage) {
	if (enduring) {
		return damage;
	}
	const int32_t bonusDamage = damageBonus;
	hitsLeft--;

	if (hitsLeft <= 0) {
		detach();
	}
	return damage + bonusDamage;
}

// Java (:159-177).
void EndureTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putBool(ENDURING, enduring);
	bundle.putInt(DAMAGE_BONUS, damageBonus);
	bundle.putInt(HITS_LEFT, hitsLeft);
}

void EndureTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	enduring = bundle.getBoolean(ENDURING);
	damageBonus = bundle.getInt(DAMAGE_BONUS);
	hitsLeft = bundle.getInt(HITS_LEFT);
}

const char* EndureTracker::javaClassName() const {
	return kEndureTracker;
}

bool EndureTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kEndureTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* EndureTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kEndureTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java's instance initializer (:47-49).
Endure::Endure() {
	baseChargeUse = 50.0f;
}

// Java (:51-69).
//
// ORDER NOTE: Java charges the armor before the Invisibility dispel and the
// turn advance. ClassArmor is unported, so the armor statements are a loud
// refusal; it is emitted after the representable hero-side statements so they
// still run (see Endure.h). The trailing hero.spendAndNext(3f) is therefore
// unreachable until ClassArmor lands.
void Endure::activate(items::armor::ClassArmor& armor, Hero& hero,
                      int32_t target) {
	(void)target;  // Java never reads the Integer target.
	(void)armor;   // only the loud refusal below would touch it.

	if (hero.buff(kEndureTracker) != nullptr) {
		hero.buff(kEndureTracker)->detach();
	}
	buffs::Buff::prolong<EndureTracker>(requireCharRef(hero, "Endure::activate"),
	                                    kEndureTracker, 12.0f);

	if (hero.buff(kCombo) != nullptr) {
		// Java: combo.addTime(3f). Combo is unported; nothing in this build
		// can attach it, but a test double could, so the branch refuses.
		items::unportedMethod("Endure::activate(Combo)", "Combo::addTime");
	}
	// Java: hero.sprite.operate(hero.pos); -- CharSprite is unported, the
	// only representable sprite state is null, so the visual is skipped.

	buffs::Invisibility::dispel();

	// LOUD STUB: armor.charge -= chargeUse(hero); armor.updateQuickslot();
	items::unportedMethod("Endure::activate(armor)",
	                      "ClassArmor::charge and ClassArmor::updateQuickslot");

	// Java: hero.spendAndNext(3f); -- unreachable until ClassArmor lands.
}

// Java (:186-188).
std::vector<Talent> Endure::talents() {
	return {Talent::SUSTAINED_RETRIBUTION, Talent::SHRUG_IT_OFF,
	        Talent::EVEN_THE_ODDS, Talent::HEROIC_ENERGY};
}

const char* Endure::javaClassName() const {
	return kName;
}

const messages::MessageClass* Endure::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredEndure = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Endure",
	Endure);
const bool kRegisteredEndureTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Endure$EndureTracker",
	EndureTracker);

}  // namespace

}  // namespace warrior
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
