// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.huntress.SpiritHawk (SPN v4.0.3), implementation. The header owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/SpiritHawk.h"

#include <cstring>

#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace huntress {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress."
	"SpiritHawk";
const char* const kHawkAllyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress."
	"SpiritHawk$HawkAlly";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kAllyBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";

// Java dereferences Dungeon.level directly; a missing level is Java's NPE.
levels::Level& levelOrRefuse() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpiritHawk: Dungeon.level is null (SpiritHawk.java:98)");
	}
	return *Dungeon::level;
}

// Buff factories take a Ref<Char> because Char is Ref-owned (the Guard.cpp
// convention): a Char without a shared owner refuses instead of letting
// shared_from_this terminate.
spd::Ref<Char> refOf(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::prolong cannot take a "
			"Ref<Char>", where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// ---------------------------------------------------------------------------
// HawkAlly (:143-293)
// ---------------------------------------------------------------------------

// Java's initializer (:145-163) plus DirectableAlly's (:32-42).
HawkAlly::HawkAlly() {
	// Java: spriteClass = HawkSprite.class; -- the sprite package is
	// unported, so the field stays null (documented in the header).

	HP = HT = 10;
	defenseSkill_ = 60;

	flying = true;
	if (Dungeon::hero != nullptr) {
		viewDistance = Math::toInt(watabou::utils::GameMath::gate(
			6.0f,
			6.0f + static_cast<float>(
			              Dungeon::hero->pointsInTalent(Talent::EAGLE_EYE)),
			8.0f));
		baseSpeed = 2.0f + static_cast<float>(
		                       Dungeon::hero->pointsInTalent(
		                           Talent::SWIFT_SPIRIT)) /
		                      2.0f;
	} else {
		viewDistance = 6;
		baseSpeed = 2.0f;
	}
	attacksAutomatically = false;

	// DirectableAlly's instance initializer (DirectableAlly.java:32-42).
	// Its own Wandering/Hunting inner states are not ported (header note).
	// NPC's initializer (NPC.java:30-36) is carried here too because the NPC
	// ancestor is unported: EXP = 0 (HP/HT and the PASSIVE state it sets are
	// overwritten by the lines above, exactly as in Java).
	EXP = 0;
	alignment = Char::Alignment::ALLY;
	intelligentAlly = true;
	actPriority_ = MOB_PRIO + 1;
	state = WANDERING;

	// Java (:161-162): immunities.addAll(new BlobImmunity().immunities());
	//                  immunities.add(AllyBuff.class);
	buffs::BlobImmunity blobImmunity;
	immunities.addAll(blobImmunity.immunities());
	immunities.add(spd::String(kAllyBuffName));
}

// Java (:165-168).
int32_t HawkAlly::attackSkill(Char* target) {
	(void)target;
	return 60;
}

// Java (:173-181).
int32_t HawkAlly::defenseSkill(Char* enemy) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HawkAlly::defenseSkill: Dungeon.hero is null "
			"(SpiritHawk.java:175)");
	}
	if (Dungeon::hero->hasTalent(Talent::SWIFT_SPIRIT) &&
	    dodgesUsed <
	        2 * Dungeon::hero->pointsInTalent(Talent::SWIFT_SPIRIT)) {
		dodgesUsed++;
		return Char::INFINITE_EVASION;
	}
	return Mob::defenseSkill(enemy);
}

// Java (:183-186).
int32_t HawkAlly::damageRoll() {
	return watabou::utils::Random::NormalIntRange(5, 10);
}

// Java (:188-211).
int32_t HawkAlly::attackProc(Char* enemy, int32_t damage) {
	damage = Mob::attackProc(enemy, damage);
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HawkAlly::attackProc: Dungeon.hero is null "
			"(SpiritHawk.java:191)");
	}
	switch (Dungeon::hero->pointsInTalent(Talent::GO_FOR_THE_EYES)) {
	case 1:
		buffs::Buff::prolong<buffs::Blindness>(
			refOf(*enemy, "HawkAlly::attackProc"), kBlindnessName, 2.0f);
		break;
	case 2:
		buffs::Buff::prolong<buffs::Blindness>(
			refOf(*enemy, "HawkAlly::attackProc"), kBlindnessName, 5.0f);
		break;
	case 3:
		buffs::Buff::prolong<buffs::Blindness>(
			refOf(*enemy, "HawkAlly::attackProc"), kBlindnessName, 5.0f);
		buffs::Buff::prolong<buffs::Cripple>(
			refOf(*enemy, "HawkAlly::attackProc"), kCrippleName, 2.0f);
		break;
	case 4:
		buffs::Buff::prolong<buffs::Blindness>(
			refOf(*enemy, "HawkAlly::attackProc"), kBlindnessName, 5.0f);
		buffs::Buff::prolong<buffs::Cripple>(
			refOf(*enemy, "HawkAlly::attackProc"), kCrippleName, 5.0f);
		break;
	default:
		// do nothing
		break;
	}

	return damage;
}

// Java (:213-226).
bool HawkAlly::act() {
	if (timeRemaining <= 0) {
		die();
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HawkAlly::act: Dungeon.hero is null (SpiritHawk.java:217)");
		}
		Dungeon::hero->interrupt();
		return true;
	}
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HawkAlly::act: Dungeon.hero is null (SpiritHawk.java:220)");
	}
	viewDistance =
		6 + Dungeon::hero->pointsInTalent(Talent::EAGLE_EYE);
	baseSpeed = 2.0f +
	            static_cast<float>(
	                Dungeon::hero->pointsInTalent(Talent::SWIFT_SPIRIT)) /
	                2.0f;
	bool result = Mob::act();
	levels::Level& level = levelOrRefuse();
	level.updateFieldOfView(*this, fieldOfView);
	// Java: GameScene.updateFog(pos, viewDistance+(int)Math.ceil(speed()));
	// (:224) -- rendering only, skipped (the Awareness precedent).
	return result;
}

// Java (:228-232).
void HawkAlly::die() {
	flying = false;
	Mob::die();
}

// Java (:240-245).
void HawkAlly::destroy() {
	Mob::destroy();
	// Java: Dungeon.observe(); GameScene.updateFog();
	Dungeon::observe();
	// GameScene.updateFog() is rendering only, skipped.
}

void HawkAlly::defendPos(int32_t cell) {
	utils::GLog::i(messages::Messages::get(messageClass(), "direct_defend"));
	defendingPos = cell;
	movingToDefendPos = true;
	aggro(nullptr);
	state = WANDERING;
}

void HawkAlly::followHero() {
	utils::GLog::i(messages::Messages::get(messageClass(), "direct_follow"));
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(nullptr);
	state = WANDERING;
}

void HawkAlly::targetChar(Char* ch) {
	utils::GLog::i(messages::Messages::get(messageClass(), "direct_attack"));
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(ch);
	target = ch->pos;
}

// Java: DirectableAlly.directTocell (DirectableAlly.java:83-98), carried here
// because the base class is unported (header note).
void HawkAlly::directTocell(int32_t cell) {
	levels::Level& level = levelOrRefuse();
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"HawkAlly::directTocell: cell %d is outside heroFOV "
			"(DirectableAlly.java:84)", cell);
	}
	if (level.heroFOV[static_cast<size_t>(cell)] == 0 ||
	    Actor::findChar(cell) == nullptr ||
	    (Actor::findChar(cell) != Dungeon::hero.get() &&
	     Actor::findChar(cell)->alignment != Char::Alignment::ENEMY)) {
		defendPos(cell);
		return;
	}

	if (Actor::findChar(cell) == Dungeon::hero.get()) {
		followHero();
	} else if (Actor::findChar(cell)->alignment ==
	           Char::Alignment::ENEMY) {
		targetChar(Actor::findChar(cell));
	}
}

// Java: DirectableAlly.aggro (DirectableAlly.java:75-81). C++ shadow of the
// non-virtual Mob::aggro (header note).
void HawkAlly::aggro(Char* ch) {
	enemy = ch;
	if (!movingToDefendPos && state != PASSIVE) {
		state = HUNTING;
	}
}

// Java (:265-275). The Messages chain is the full Java hierarchy; the
// unported ancestors are listed because the lookup only ever walks names.
spd::String HawkAlly::description() {
	const int32_t turns = Math::toInt(timeRemaining);
	spd::String message =
		messages::Messages::get(messageClass(), "desc", turns);
	if (Actor::chars().contains(shared_from_this())) {
		message = message + "\n\n" +
		          messages::Messages::get(messageClass(), "desc_remaining",
		                                  turns);
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HawkAlly::description: Dungeon.hero is null "
				"(SpiritHawk.java:270)");
		}
		const int32_t dodges =
			2 * Dungeon::hero->pointsInTalent(Talent::SWIFT_SPIRIT);
		if (dodgesUsed < dodges) {
			message = message + "\n" +
			          messages::Messages::get(messageClass(), "desc_dodges",
			                                  dodges - dodgesUsed);
		}
	}
	return message;
}

const messages::MessageClass* HawkAlly::messageClass() const {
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
	static const messages::MessageClass kNpcClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
		&kMobClass};
	static const messages::MessageClass kDirectableClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
		"DirectableAlly",
		&kNpcClass};
	static const messages::MessageClass kHawkClass{kHawkAllyName,
	                                               &kDirectableClass};
	return &kHawkClass;
}

// Java: private static final String DODGES_USED = "dodges_used"; (:277)
//         private static final String TIME_REMAINING = "time_remaining";
//         (:278), after DirectableAlly's "defend_pos"/"moving_to_defend".
namespace {
const char* const DEFEND_POS = "defend_pos";
const char* const MOVING_TO_DEFEND = "moving_to_defend";
const char* const DODGES_USED = "dodges_used";
const char* const TIME_REMAINING = "time_remaining";
}  // namespace

void HawkAlly::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(DEFEND_POS, defendingPos);
	bundle.putBool(MOVING_TO_DEFEND, movingToDefendPos);
	bundle.putInt(DODGES_USED, dodgesUsed);
	bundle.putFloat(TIME_REMAINING, timeRemaining);
}

void HawkAlly::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	if (bundle.contains(DEFEND_POS)) {
		defendingPos = bundle.getInt(DEFEND_POS);
	}
	movingToDefendPos = bundle.getBoolean(MOVING_TO_DEFEND);
	dodgesUsed = bundle.getInt(DODGES_USED);
	timeRemaining = bundle.getFloat(TIME_REMAINING);
}

// Java (:234-238). C++ shadow, see the header note.
void HawkAlly::spend(float time) {
	Char::spend(time);
	timeRemaining -= time;
}

const char* HawkAlly::javaClassName() const {
	return kHawkAllyName;
}

// ---------------------------------------------------------------------------
// SpiritHawk (:55-141)
// ---------------------------------------------------------------------------

// Java (:71-73).
SpiritHawk::SpiritHawk() {
	baseChargeUse = 35.0f;
}

// Java (:57-64).
spd::String SpiritHawk::targetingPrompt() {
	if (getHawk() == nullptr) {
		return ArmorAbility::targetingPrompt();
	}
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:66-69). C++ shadow, see the header note.
bool SpiritHawk::useTargeting() {
	return false;
}

// Java (:75-82).
float SpiritHawk::chargeUse(Hero& hero) {
	if (getHawk() == nullptr) {
		return ArmorAbility::chargeUse(hero);
	}
	return 0.0f;
}

// Java (:84-122). The hawk branch's direction call is real through the
// DirectableAlly subset; the summon branch stops at the armor lines.
void SpiritHawk::activate(items::armor::ClassArmor& armor, Hero& hero,
                          int32_t target) {
	HawkAlly* ally = getHawk();

	if (ally != nullptr) {
		if (target == -1) {
			return;
		}
		ally->directTocell(target);
	} else {
		spd::ArrayList<int32_t> spawnPoints;
		levels::Level& level = levelOrRefuse();
		for (size_t i = 0; i < watabou::utils::PathFinder::NEIGHBOURS8.size();
		     i++) {
			const int32_t p =
				hero.pos + watabou::utils::PathFinder::NEIGHBOURS8[i];
			if (p < 0 || static_cast<size_t>(p) >= level.passable.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"SpiritHawk::activate: spawn cell %d is outside the "
					"level (SpiritHawk.java:97-98)", p);
			}
			if (Actor::findChar(p) == nullptr &&
			    (level.passable[static_cast<size_t>(p)] != 0 ||
			     level.avoid[static_cast<size_t>(p)] != 0)) {
				spawnPoints.add(p);
			}
		}

		if (!spawnPoints.isEmpty()) {
			// Java (:104-105).
			armor.charge -= chargeUse(hero);
			items::Item::updateQuickslot();

			// Java (:107-110): ally = new HawkAlly(); ally.pos =
			// Random.element(spawnPoints); GameScene.add(ally). Headlessly the
			// scene add is the level's mob list (the PowerOfMany precedent);
			// the sprite half of GameScene.add is unported.
			const spd::Ref<HawkAlly> allyRef = spd::makeRef<HawkAlly>();
			allyRef->pos =
				*watabou::utils::Random::element(spawnPoints.vec());
			level.mobs.add(spd::Ref<mobs::Mob>(allyRef));

			// Java (:112-115).
			items::scrolls::ScrollOfTeleportation::appear(*allyRef,
			                                             allyRef->pos);
			Dungeon::observe();

			buffs::Invisibility::dispel();
			hero.spendAndNext(Actor::TICK);
		} else {
			utils::GLog::w(messages::Messages::get(messageClass(), "no_space"));
		}
	}
}

// Java (:129-132).
// Java (:125): HeroIcon::SPIRIT_HAWK.
int32_t SpiritHawk::icon() {
	return ui::HeroIcon::SPIRIT_HAWK;
}

std::vector<Talent> SpiritHawk::talents() {
	return {Talent::EAGLE_EYE, Talent::GO_FOR_THE_EYES, Talent::SWIFT_SPIRIT,
	        Talent::HEROIC_ENERGY};
}

// Java (:134-141): `ch instanceof HawkAlly`, answered by the exact class name
// (HawkAlly has no subclasses in the Java tree).
HawkAlly* SpiritHawk::getHawk() {
	const spd::HashSet<spd::Ref<Actor>> chars = Actor::chars();
	for (const spd::Ref<Actor>& ch : chars) {
		Char* const c = ch->asChar();
		if (c != nullptr &&
		    std::strcmp(c->javaClassName(), kHawkAllyName) == 0) {
			return static_cast<HawkAlly*>(c);
		}
	}
	return nullptr;
}

// Java's getClass().getName() for this concrete ability.
const char* SpiritHawk::javaClassName() const {
	return kName;
}

const messages::MessageClass* SpiritHawk::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredSpiritHawk = SPD_REGISTER_CLASS(kName, SpiritHawk);
const bool kRegisteredHawkAlly =
	SPD_REGISTER_CLASS(kHawkAllyName, HawkAlly);

}  // namespace

}  // namespace huntress
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
