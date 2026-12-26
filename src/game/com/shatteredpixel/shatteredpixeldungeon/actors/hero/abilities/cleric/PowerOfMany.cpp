// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.cleric.PowerOfMany (SPN v4.0.3), implementation. The header owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/PowerOfMany.h"

#include <cstddef>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PrismaticGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLivingEarth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace cleric {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany";
const char* const kPowerBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLightAllyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$LightAlly";

// Java class names the ported bodies query by name (dotted).
const char* const kBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kPrismaticGuard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PrismaticGuard";
const char* const kRockArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$RockArmor";
const char* const kBeamingRayBoost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"BeamingRay$BeamingRayBoost";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";
const char* const kAllyBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";

// LightAlly's save keys, Java's verbatim: DirectableAlly.java:100-101 and
// PowerOfMany.java:337-338.
const char* const DEFEND_POS = "defend_pos";
const char* const MOVING_TO_DEFEND = "moving_to_defend";
const char* const HERO_CLS = "hero_cls";
const char* const DEF_SKILL = "def_skill";

// Buff::affect takes a Ref<Char> because Char is Ref-owned (the
// NaturesPower.cpp convention): a Char without a shared owner refuses instead
// of letting shared_from_this terminate.
spd::Ref<Char> refOf(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>", where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Dungeon.level for Java's direct dereference. Named levelOrThrow, never
// requireLevel: Mob's private requireLevel() would hide a same-named helper
// (the Mob-subclass naming rule).
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// PowerOfMany (:62-199)
// ---------------------------------------------------------------------------

// Java (:64-70): no charge while the empowered ally is the LightAlly.
float PowerOfMany::chargeUse(Hero& hero) {
	Char* const ally = getPoweredAlly();
	// Java: getPoweredAlly() instanceof LightAlly. LightAlly has no
	// subclasses, so the exact class-name compare is faithful (Char::asHero's
	// -fno-rtti rule).
	if (ally != nullptr &&
	    std::strcmp(ally->javaClassName(), kLightAllyName) == 0) {
		return 0.0f;
	}
	return ArmorAbility::chargeUse(hero);
}

// Java (:72-99).
spd::String PowerOfMany::targetingPrompt() {
	Char* const ally = getPoweredAlly();
	bool allyExists = ally != nullptr;

	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"PowerOfMany::targetingPrompt(): Dungeon.hero is null (Java NPEs "
			"at Dungeon.hero.buff, PowerOfMany.java:78)");
	}
	Hero& dungeonHero = *Dungeon::hero;
	// buff(name) matches the exact class, so the downcast is Java's checked
	// cast after buff(PrismaticGuard.class).
	if (spd::Ref<buffs::Buff> pg = dungeonHero.buff(kPrismaticGuard)) {
		if (static_cast<buffs::PrismaticGuard*>(pg.get())->isEmpowered()) {
			allyExists = true;
		}
	}
	if (spd::Ref<buffs::Buff> ra = dungeonHero.buff(kRockArmor)) {
		if (static_cast<items::wands::WandOfLivingEarth::RockArmor*>(ra.get())
		        ->isEmpowered()) {
			allyExists = true;
		}
	}
	// Java: if (Stasis.getStasisAlly() != null) allyExists = true;
	if (spells::Stasis::getStasisAlly() != nullptr) {
		allyExists = true;
	}

	if (ally != nullptr &&
	    std::strcmp(ally->javaClassName(), kLightAllyName) == 0) {
		return messages::Messages::get(messageClass(), "prompt_ally");
	} else if (!allyExists) {
		return messages::Messages::get(messageClass(), "prompt_default");
	}
	// Java: return null -- the empty String is the port's null (ArmorAbility.h).
	return spd::String();
}

// Java (:101-103). C++ SHADOW of the non-virtual ArmorAbility::useTargeting
// (documented in the header): a PowerOfMany-typed call returns false, an
// ArmorAbility-typed call binds the base.
bool PowerOfMany::useTargeting() {
	return false;
}

// Java (:105-180). The GLog messages are skipped; the armor lines are real.
void PowerOfMany::activate(items::armor::ClassArmor& armor, Hero& hero,
                           int32_t target) {
	Char* const ally = getPoweredAlly();
	bool allyExists = ally != nullptr;

	if (spd::Ref<buffs::Buff> pg = hero.buff(kPrismaticGuard)) {
		if (static_cast<buffs::PrismaticGuard*>(pg.get())->isEmpowered()) {
			allyExists = true;
		}
	}
	if (spd::Ref<buffs::Buff> ra = hero.buff(kRockArmor)) {
		if (static_cast<items::wands::WandOfLivingEarth::RockArmor*>(ra.get())
		        ->isEmpowered()) {
			allyExists = true;
		}
	}
	// Java: if (Stasis.getStasisAlly() != null) allyExists = true;
	if (spells::Stasis::getStasisAlly() != nullptr) {
		allyExists = true;
	}

	if (ally != nullptr &&
	    std::strcmp(ally->javaClassName(), kLightAllyName) == 0) {
		// Java: if (target == null) return; -- -1 is the null sentinel.
		if (target < 0) {
			return;
		}
		static_cast<LightAlly*>(ally)->directTocell(target);
	} else if (allyExists) {
		// Java: GLog.w(Messages.get(this, "ally_exists")); -- GLog is
		// unported; the message-only branch is skipped (Mageroyal precedent)
		// and the control flow kept.
	} else {
		if (target < 0) {
			return;
		}

		levels::Level& level = levelOrThrow("PowerOfMany::activate");
		if (!heroFovAt(level, target, "PowerOfMany::activate")) {
			// Java: GLog.w(Messages.get(this, "no_vision")); -- skipped.
			return;
		}

		// pre-calculate as cost becomes 0 if light ally starts to exist.
		const float chargeCost = chargeUse(hero);

		Char* ch = Actor::findChar(target);
		if (ch != nullptr) {
			// Java: ch == Dungeon.hero -- `hero` is that same hero here.
			if (ch->alignment != Char::Alignment::ALLY || ch == &hero) {
				// Java: GLog.w(Messages.get(this, "only_allies")); -- skipped.
				return;
			}
		} else {
			if (!level.passable[static_cast<size_t>(target)] ||
			    level.avoid[static_cast<size_t>(target)]) {
				// Java: GLog.w(Messages.get(ClericSpell.class,
				// "invalid_target")); -- skipped.
				return;
			}

			const spd::Ref<LightAlly> summoned =
				spd::makeRef<LightAlly>(hero.lvl);
			summoned->pos = target;
			ch = summoned.get();
			// Java: GameScene.add((Mob) ch). In a headless world GameScene.scene
			// is null, so the Java body is only `Dungeon.level.mobs.add(ch)` --
			// the sprite, Actor.addDelayed and spendToWhole tail runs only with
			// a live scene and is unported here (the CavesBossLevel::seal
			// precedent).
			level.mobs.add(spd::Ref<mobs::Mob>(summoned));
			items::scrolls::ScrollOfTeleportation::appear(*ch, ch->pos);
		}

		// Java: Buff.affect(ch, PowerBuff.class, 100f);
		buffs::Buff::affect<PowerBuff>(refOf(*ch, "PowerOfMany::activate"),
		                               kPowerBuffName, 100.0f);
		// Java: Buff.affect(ch, Barrier.class).setShield(25);
		buffs::Buff::affect<buffs::Barrier>(refOf(*ch, "PowerOfMany::activate"),
		                                    kBarrierName)
			->setShield(25);

		// Java (:169-170).
		armor.charge -= chargeCost;
		items::Item::updateQuickslot();

		// Java (:172-176): hero.sprite.zap and Sample CHARGEUP are visual/audio.
		buffs::Invisibility::dispel();
		hero.spendAndNext(Actor::TICK);
	}
}

// Java (:187-190), declaration order.
// Java (:183): HeroIcon::POWER_OF_MANY.
int32_t PowerOfMany::icon() {
	return ui::HeroIcon::POWER_OF_MANY;
}

std::vector<Talent> PowerOfMany::talents() {
	return {Talent::BEAMING_RAY, Talent::LIFE_LINK, Talent::STASIS,
	        Talent::HEROIC_ENERGY};
}

// Java (:192-199): the first char carrying a PowerBuff, or null.
Char* PowerOfMany::getPoweredAlly() {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuffName) != nullptr) {
			return ch;
		}
	}
	return nullptr;
}

// Java's getClass().getName() for this concrete ability.
const char* PowerOfMany::javaClassName() const {
	return kName;
}

const messages::MessageClass* PowerOfMany::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// PowerOfMany$PowerBuff (:201-242)
// ---------------------------------------------------------------------------

// Java: public static float DURATION = 100f; (:203).
float PowerBuff::DURATION = 100.0f;

// Java's instance initializer (:205-208).
PowerBuff::PowerBuff() {
	type = buffs::Buff::buffType::POSITIVE;
	announced = true;
}

// Java (:210-213): BuffIndicator.MANY_POWER.
int32_t PowerBuff::icon() {
	return ui::BuffIndicator::MANY_POWER;
}

// Java (:215-218), float arithmetic end to end.
float PowerBuff::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:220-224): CharSprite add/remove(GLOWING). CharSprite is unported; a
// null sprite is a no-op (Java would NPE), a real one refuses loudly.
void PowerBuff::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(actors::sprites::CharSprite::State::GLOWING);
	} else {
		target->sprite->remove(actors::sprites::CharSprite::State::GLOWING);
	}
}

// Java (:226-234): the timer is held while the target carries a BeamingRay or
// LifeLink spell buff (both unported; queried through the name seam).
bool PowerBuff::act() {
	if (target != nullptr &&
	    (target->buff(kBeamingRayBoost) != nullptr ||
	     target->buff(kLifeLinkSpellBuff) != nullptr)) {
		spend(TICK);
		return true;
	}
	return FlavourBuff::act();
}

// Java (:236-241).
void PowerBuff::detach() {
	FlavourBuff::detach();
	// Java (:239-240): Dungeon.observe(); GameScene.updateFog();
	// observe() keeps Java's call (it is a loud stub in this build, with a
	// test hook); updateFog is rendering only and skipped (Awareness
	// precedent).
	Dungeon::observe();
}

const char* PowerBuff::javaClassName() const {
	return kPowerBuffName;
}

bool PowerBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPowerBuffName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* PowerBuff::messageClass() const {
	static const messages::MessageClass kChain{kPowerBuffName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// PowerOfMany$LightAlly (:244-353) -- the DirectableAlly subset, see the
// header note for the unported base.
// ---------------------------------------------------------------------------

// Java's instance initializer (:246-254), then DirectableAlly's
// (DirectableAlly.java:32-42), then the no-arg constructor body (:258-261).
LightAlly::LightAlly() {
	// Java: spriteClass = LightAllySprite.class; -- the sprite class is
	// unported, so the field stays null (Mob::sprite() already refuses).
	HP = HT = 80;

	// Java: immunities.add(AllyBuff.class); -- the port's immunity set holds
	// dotted Java names (Buff.h's representation rule).
	immunities.add(spd::String(kAllyBuffName));

	// Java: properties.add(Property.INORGANIC);
	properties_.add(Char::Property::INORGANIC);

	// DirectableAlly's instance initializer (DirectableAlly.java:32-42).
	alignment = Char::Alignment::ALLY;
	intelligentAlly = true;
	WANDERING = spd::makeRef<Wandering>(*this);
	HUNTING = spd::makeRef<Hunting>(*this);
	state = WANDERING;
	// before other mobs
	actPriority_ = MOB_PRIO + 1;

	// NPC's instance initializer (NPC.java:30-36): HP/HT = 1 and the
	// NEUTRAL/PASSIVE alignment/state are overridden above, but EXP = 0 is
	// not, and Java's LightAlly inherits it through DirectableAlly.
	EXP = 0;

	// Java: cls = HeroClass.values()[Random.Int(5)]; -- 5 is exclusive, so the
	// sixth class (CLERIC) is never picked, faithfully.
	cls = static_cast<HeroClass>(Random::Int(5));
}

// Java (:263-266): `this(); defenseSkill = heroLevel + 4;`.
LightAlly::LightAlly(int32_t heroLevel) : LightAlly() {
	defenseSkill_ = heroLevel + 4;  // equal to base hero defense skill
}

// Java (:268-281).
bool LightAlly::act() {
	if (buff(kPowerBuffName) == nullptr) {
		// Java: die(null) -- the cause parameter is gone with Char's die().
		die();
		return true;
	}
	const int oldPos = pos;
	const bool result = Mob::act();
	// Java (:276-280): `if ((pos == target || oldPos == pos) &&
	// sprite.looping()) sprite.idle();` -- CharSprite is unported; oldPos
	// existed only for that visual.
	(void)oldPos;
	return result;
}

// Java (:283-287).
void LightAlly::defendPos(int cell) {
	static const messages::MessageClass kLightAllyMsg{
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		"cleric.PowerOfMany$LightAlly",
		nullptr};
	utils::GLog::i(messages::Messages::get(&kLightAllyMsg, "direct_defend"));
	defendingPos = cell;
	movingToDefendPos = true;
	aggro(nullptr);
	state = WANDERING;
}

// Java (DirectableAlly.java:56-59).
void LightAlly::clearDefensingPos() {
	defendingPos = -1;
	movingToDefendPos = false;
}

// Java (:289-293).
void LightAlly::followHero() {
	// Java: GLog.i(Messages.get(this, "direct_follow")); -- skipped.
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(nullptr);
	state = WANDERING;
}

// Java (:295-299).
void LightAlly::targetChar(Char* ch) {
	// Java: GLog.i(Messages.get(this, "direct_attack")); -- skipped.
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LightAlly::targetChar(): ch is null (Java NPEs at ch.pos, "
			"PowerOfMany.java:298)");
	}
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(ch);
	target = ch->pos;
}

// Java (DirectableAlly.java:75-81). C++ SHADOW of the non-virtual Mob::aggro
// (documented in the header): calls written inside LightAlly bind this one,
// Mob-typed calls skip it.
void LightAlly::aggro(Char* ch) {
	enemy = ch;
	if (!movingToDefendPos && state != PASSIVE) {
		state = HUNTING;
	}
}

// Java (DirectableAlly.java:83-98). The repeated Actor.findChar(cell) calls
// are pure within one call, so they are cached here; the hero compare keeps
// Java's order (heroFOV, findChar, Dungeon.hero).
void LightAlly::directTocell(int cell) {
	levels::Level& level = levelOrThrow("LightAlly::directTocell");
	const bool inFov = heroFovAt(level, cell, "LightAlly::directTocell");
	Char* const found = Actor::findChar(cell);
	if (!inFov || found == nullptr) {
		defendPos(cell);
		return;
	}

	Char* const dungeonHero = Dungeon::heroChar();
	if (dungeonHero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LightAlly::directTocell(): Dungeon.hero is null (Java NPEs at "
			"Actor.findChar(cell) != Dungeon.hero, DirectableAlly.java:86)");
	}

	if (found != dungeonHero &&
	    found->alignment != Char::Alignment::ENEMY) {
		defendPos(cell);
		return;
	}

	if (found == dungeonHero) {
		followHero();
	} else if (found->alignment == Char::Alignment::ENEMY) {
		targetChar(found);
	}
}

// Java (:301-304): equal to base hero attack skill; the target is unused.
int32_t LightAlly::attackSkill(Char* target) {
	(void)target;
	return defenseSkill_ + 5;
}

// Java (:306-309): +0 greatsword.
int32_t LightAlly::damageRoll() {
	return Random::NormalIntRange(5, 30);
}

// Java (:311-314): +0 plate.
int32_t LightAlly::drRoll() {
	return Mob::drRoll() + Random::NormalIntRange(1, 5);
}

// Java (:316-328): moves 2 tiles at a time when returning to the hero.
float LightAlly::speed() {
	float moveSpeed = Mob::speed();

	if (state == WANDERING && defendingPos == -1) {
		Char* const dungeonHero = Dungeon::heroChar();
		if (dungeonHero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"LightAlly::speed(): Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.pos, PowerOfMany.java:323)");
		}
		if (levelOrThrow("LightAlly::speed").distance(pos, dungeonHero->pos) >
		    1) {
			moveSpeed *= 2.0f;
		}
	}

	return moveSpeed;
}

// Java: Mob.description() -> Messages.get(this, "desc"). Mob has no
// messageClass() seam in the port, so only the LightAlly class is in the
// chain; none of its superclasses defines lightally keys.
spd::String LightAlly::description() {
	static const messages::MessageClass kChain{kLightAllyName, nullptr};
	return messages::Messages::get(&kChain, "desc");
}

// Java (:340-345), after DirectableAlly's (:103-108). The merged override
// keeps Java's key order: Mob's keys, then defend_pos/moving_to_defend, then
// hero_cls/def_skill.
void LightAlly::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(DEFEND_POS, defendingPos);
	bundle.putBool(MOVING_TO_DEFEND, movingToDefendPos);
	bundle.putEnum(HERO_CLS, heroClassName(cls));
	bundle.putInt(DEF_SKILL, defenseSkill_);
}

void LightAlly::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	// DirectableAlly.java:111-115: only defend_pos is conditional.
	if (bundle.contains(DEFEND_POS)) {
		defendingPos = bundle.getInt(DEFEND_POS);
	}
	movingToDefendPos = bundle.getBoolean(MOVING_TO_DEFEND);
	cls = static_cast<HeroClass>(
		bundle.getEnum(HERO_CLS, HERO_CLASS_NAMES, HERO_CLASS_COUNT));
	defenseSkill_ = bundle.getInt(DEF_SKILL);
}

const char* LightAlly::javaClassName() const {
	return kLightAllyName;
}

// ---------------------------------------------------------------------------
// LightAlly$Wandering / LightAlly$Hunting (DirectableAlly.java:117-171)
// ---------------------------------------------------------------------------

LightAlly::Wandering::Wandering(LightAlly& ally)
    : mobs::Mob::Wandering(ally), ally_(ally) {}

// Java (DirectableAlly.java:119-155).
bool LightAlly::Wandering::act(bool enemyInFOV, bool justAlerted) {
	(void)justAlerted;

	// Java: defendingPos == -1 || !Dungeon.level.heroFOV[defendingPos]
	bool defendingBlocked = true;
	if (ally_.defendingPos != -1) {
		defendingBlocked =
			!heroFovAt(levelOrThrow("LightAlly::Wandering::act"),
			           ally_.defendingPos, "LightAlly::Wandering::act");
	}

	if (enemyInFOV && ally_.attacksAutomatically && !ally_.movingToDefendPos &&
	    (defendingBlocked || ally_.canAttack(ally_.enemy))) {
		if (ally_.enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"LightAlly::Wandering::act(): enemy is null (Java NPEs at "
				"enemy.pos, DirectableAlly.java:128)");
		}
		ally_.enemySeen = true;
		ally_.notice();
		ally_.alerted = true;
		ally_.state = ally_.HUNTING;
		ally_.target = ally_.enemy->pos;
	} else {
		ally_.enemySeen = false;

		const int oldPos = ally_.pos;
		Char* const dungeonHero = Dungeon::heroChar();
		if (dungeonHero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"LightAlly::Wandering::act(): Dungeon.hero is null (Java "
				"NPEs at Dungeon.hero.pos, DirectableAlly.java:138)");
		}
		ally_.target =
			ally_.defendingPos != -1 ? ally_.defendingPos : dungeonHero->pos;
		// always move towards the hero when wandering
		if (ally_.getCloser(ally_.target)) {
			ally_.spend(1.0f / ally_.speed());
			if (ally_.pos == ally_.defendingPos) {
				ally_.movingToDefendPos = false;
			}
			return ally_.moveSprite(oldPos, ally_.pos);
		} else {
			// if it can't move closer to defending pos, then give up and
			// defend current position
			if (ally_.movingToDefendPos) {
				ally_.defendingPos = ally_.pos;
				ally_.movingToDefendPos = false;
			}
			ally_.spend(Actor::TICK);
		}
	}
	return true;
}

LightAlly::Hunting::Hunting(LightAlly& ally)
    : mobs::Mob::Hunting(ally), ally_(ally) {}

// Java (DirectableAlly.java:161-169).
bool LightAlly::Hunting::act(bool enemyInFOV, bool justAlerted) {
	if (enemyInFOV && ally_.defendingPos != -1 &&
	    heroFovAt(levelOrThrow("LightAlly::Hunting::act"), ally_.defendingPos,
	              "LightAlly::Hunting::act") &&
	    !ally_.canAttack(ally_.enemy)) {
		ally_.target = ally_.defendingPos;
		ally_.state = ally_.WANDERING;
		return true;
	}
	return mobs::Mob::Hunting::act(enemyInFOV, justAlerted);
}

// ---------------------------------------------------------------------------
// Registry: the ability and its two nested helpers, under their JVM names.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredPowerOfMany = SPD_REGISTER_CLASS(kName, PowerOfMany);
const bool kRegisteredPowerBuff = SPD_REGISTER_CLASS(kPowerBuffName, PowerBuff);
const bool kRegisteredLightAlly = SPD_REGISTER_CLASS(kLightAllyName, LightAlly);

}  // namespace

}  // namespace cleric
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
