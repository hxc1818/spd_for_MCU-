// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.rogue.ShadowClone (SPN v4.0.3), implementation. ShadowClone.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/ShadowClone.h"

#include <cstring>

#include "compat/java_math.h"
// Dungeon.h names GamesInProgress::Info without declaring it; include the
// declaration first (Dungeon.h is owned by another lane).
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace rogue {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone";
const char* const kShadowAllyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone$ShadowAlly";

const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";

// ShadowAlly's own key, plus DirectableAlly's two (inlined, see the .h).
const char* const DEF_SKILL = "def_skill";
const char* const DEFEND_POS = "defend_pos";
const char* const MOVING_TO_DEFEND = "moving_to_defend";

Hero& requireHero(const char* where) {
	if (!Dungeon::hero) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& levelFor(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool flagAt(const watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

int32_t pathDistanceAt(int32_t pos, const char* where) {
	if (pos < 0 ||
	    static_cast<size_t>(pos) >=
		    watabou::utils::PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d, length %d",
			where, pos,
			static_cast<int>(watabou::utils::PathFinder::distance.size()));
	}
	return watabou::utils::PathFinder::distance[static_cast<size_t>(pos)];
}

// GameScene.add(Mob) is level.mobs.add + Actor.add + the sprite; the sprite
// half is guarded when a scene exists (Burning.cpp's rule).
void addMob(const spd::Ref<mobs::Mob>& mob) {
	if (scenes::GameScene::scene != nullptr) {
		scenes::GameScene::add(mob);
		return;
	}
	levels::Level& level = levelFor("ShadowClone::activate");
	level.mobs.add(mob);
	Actor::add(mob);
}

const messages::MessageClass* shadowAllyMessageClass() {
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
	static const messages::MessageClass kShadowAllyClass{kShadowAllyName,
	                                                     &kDirectableClass};
	return &kShadowAllyClass;
}

}  // namespace

// Java's instance initializer (:146-154), plus the representable fields of
// the unported DirectableAlly initializer (see the header note).
ShadowAlly::ShadowAlly() {
	// Java: spriteClass = ShadowSprite.class; -- sprites are unported, the
	// field keeps its null default.

	HT = 80;
	HP = 80;

	immunities.add(spd::String(kAllyBuff));

	properties_.add(Char::Property::INORGANIC);

	// DirectableAlly: alignment ALLY, intelligent, acts before other mobs.
	// Its custom Wandering/Hunting AiStates are unported, so `state` stays
	// NPC's PASSIVE.
	alignment = Char::Alignment::ALLY;
	intelligentAlly = true;
	actPriority_ = Actor::MOB_PRIO + 1;
}

// Java (:160-169).
ShadowAlly::ShadowAlly(int32_t heroLevel) : ShadowAlly() {
	int32_t hpBonus = 15 + 5 * heroLevel;
	Hero& hero = requireHero("ShadowAlly::ShadowAlly");
	hpBonus = spd::Math::round(0.1f *
	                           hero.pointsInTalent(Talent::PERFECT_COPY) *
	                           hpBonus);
	if (hpBonus > 0) {
		HT += hpBonus;
		HP += hpBonus;
	}
	defenseSkill_ = heroLevel + 4;  // equal to base hero defense skill
}

// Java (:171-180).
bool ShadowAlly::act() {
	const int32_t oldPos = pos;
	const bool result = mobs::npcs::NPC::act();
	if (pos == target || oldPos == pos) {
		actors::sprites::CharSprite* const spr =
			static_cast<Char&>(*this).sprite;
		if (spr != nullptr && spr->looping()) {
			spr->idle();
		}
	}
	return result;
}

// Java (:200-203).
int32_t ShadowAlly::attackSkill(Char* target) {
	(void)target;
	return defenseSkill_ + 5;  // equal to base hero attack skill
}

// Java (:205-215).
int32_t ShadowAlly::damageRoll() {
	int32_t damage = watabou::utils::Random::NormalIntRange(10, 20);
	Hero& hero = requireHero("ShadowAlly::damageRoll");
	int32_t heroDamage = hero.damageRoll();
	// Java: heroDamage /= Dungeon.hero.attackDelay(); -- int /= float
	// truncates back to int.
	heroDamage = static_cast<int32_t>(heroDamage / hero.attackDelay());
	heroDamage = spd::Math::round(0.08f * hero.pointsInTalent(
	                                            Talent::SHADOW_BLADE) *
	                               heroDamage);
	if (heroDamage > 0) {
		damage += heroDamage;
	}
	return damage;
}

// Java (:217-226).
int32_t ShadowAlly::attackProc(Char* enemy, int32_t damage) {
	const int32_t result = Char::attackProc(enemy, damage);
	Hero& hero = requireHero("ShadowAlly::attackProc");
	if (watabou::utils::Random::Int(4) <
	        hero.pointsInTalent(Talent::SHADOW_BLADE) &&
	    hero.belongings.weapon() != nullptr) {
		return hero.belongings.weapon()->proc(this, enemy, result);
	}
	return result;
}

// Java (:228-237).
int32_t ShadowAlly::drRoll() {
	int32_t dr = mobs::Mob::drRoll();
	Hero& hero = requireHero("ShadowAlly::drRoll");
	int32_t heroRoll = hero.drRoll();
	heroRoll = spd::Math::round(
		0.12f * hero.pointsInTalent(Talent::CLONED_ARMOR) * heroRoll);
	if (heroRoll > 0) {
		dr += heroRoll;
	}
	return dr;
}

// Java (:239-246).
int32_t ShadowAlly::glyphLevel(const char* glyphClassName) {
	if (Dungeon::hero != nullptr &&
	    watabou::utils::Random::Int(4) <
		    Dungeon::hero->pointsInTalent(Talent::CLONED_ARMOR)) {
		return spd::Math::max(Char::glyphLevel(glyphClassName),
		                      Dungeon::hero->glyphLevel(glyphClassName));
	}
	return Char::glyphLevel(glyphClassName);
}

// Java (:248-257).
int32_t ShadowAlly::defenseProc(Char* enemy, int32_t damage) {
	const int32_t result = mobs::Mob::defenseProc(enemy, damage);
	Hero& hero = requireHero("ShadowAlly::defenseProc");
	if (watabou::utils::Random::Int(4) <
	        hero.pointsInTalent(Talent::CLONED_ARMOR) &&
	    hero.belongings.armor() != nullptr) {
		return hero.belongings.armor()->proc(enemy, this, result);
	}
	return result;
}

// Java (:259-271).
float ShadowAlly::speed() {
	float speedValue = mobs::Mob::speed();

	// moves 2 tiles at a time when returning to the hero
	if (state == WANDERING && defendingPos == -1) {
		levels::Level& level = levelFor("ShadowAlly::speed");
		Hero& hero = requireHero("ShadowAlly::speed");
		if (level.distance(pos, hero.pos) > 1) {
			speedValue *= 2;
		}
	}

	return speedValue;
}

// Java (:273-282).
bool ShadowAlly::canInteract(Char* c) {
	if (mobs::npcs::NPC::canInteract(c)) {
		return true;
	} else if (levelFor("ShadowAlly::canInteract").distance(pos, c->pos) <=
	           requireHero("ShadowAlly::canInteract")
	               .pointsInTalent(Talent::PERFECT_COPY)) {
		return true;
	} else {
		return false;
	}
}

// Java (:284-312).
bool ShadowAlly::interact(Char* c) {
	Hero& hero = requireHero("ShadowAlly::interact");
	if (!hero.hasTalent(Talent::PERFECT_COPY)) {
		return mobs::npcs::NPC::interact(c);
	}

	// some checks from super.interact
	levels::Level& level = levelFor("ShadowAlly::interact");
	if (!flagAt(level.passable, pos, "ShadowAlly::interact(passable)") &&
	    !c->flying) {
		return true;
	}

	if ((properties().contains(Char::Property::LARGE) &&
	     !flagAt(level.openSpace, c->pos, "ShadowAlly::interact(openSpace)")) ||
	    (c->properties().contains(Char::Property::LARGE) &&
	     !flagAt(level.openSpace, pos, "ShadowAlly::interact(openSpace)"))) {
		return true;
	}

	const int32_t curPos = pos;

	// warp instantly with the clone
	watabou::utils::PathFinder::buildDistanceMap(
		c->pos,
		watabou::utils::BArray::or_(level.passable, level.avoid, nullptr));
	if (pathDistanceAt(pos, "ShadowAlly::interact(distance)") == INT32_MAX) {
		return true;
	}
	appear(*this, hero.pos);
	appear(hero, curPos);
	Dungeon::observe();
	// Java: GameScene.updateFog(); -- rendering only, skipped.
	return true;
}

// Java (:314-328). Sprite/audio statements skipped.
void ShadowAlly::appear(Char& ch, int32_t targetPos) {
	// Java: ch.sprite.interruptMotion(); -- skipped.
	ch.move(targetPos);
	// Java: if (ch.pos == pos) ch.sprite.place(pos); -- skipped.
}

// Java DirectableAlly.defendPos.
void ShadowAlly::defendPos(int32_t cell) {
	utils::GLog::i(
		messages::Messages::get(shadowAllyMessageClass(), "direct_defend"));
	defendingPos = cell;
	movingToDefendPos = true;
	aggro(nullptr);
	state = WANDERING;
}

// Java DirectableAlly.followHero.
void ShadowAlly::followHero() {
	utils::GLog::i(
		messages::Messages::get(shadowAllyMessageClass(), "direct_follow"));
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(nullptr);
	state = WANDERING;
}

// Java DirectableAlly.targetChar.
void ShadowAlly::targetChar(Char* ch) {
	utils::GLog::i(
		messages::Messages::get(shadowAllyMessageClass(), "direct_attack"));
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(ch);
	target = ch->pos;
}

// Java DirectableAlly.directTocell (:89-103).
void ShadowAlly::directTocell(int32_t cell) {
	levels::Level& level = levelFor("ShadowAlly::directTocell");
	Char* const existing = Actor::findChar(cell);
	if (!flagAt(level.heroFOV, cell, "ShadowAlly::directTocell(heroFOV)") ||
	    existing == nullptr ||
	    (existing != Dungeon::hero.get() &&
	     existing->alignment != Char::Alignment::ENEMY)) {
		defendPos(cell);
		return;
	}

	if (existing == Dungeon::hero.get()) {
		followHero();
	} else if (existing->alignment == Char::Alignment::ENEMY) {
		targetChar(existing);
	}
}

// Java DirectableAlly.aggro. A SHADOW: Mob::aggro is non-virtual in the port.
void ShadowAlly::aggro(Char* ch) {
	enemy = ch;
	if (!movingToDefendPos && state != PASSIVE) {
		state = HUNTING;
	}
}

// Java (:330-342), with DirectableAlly's two keys inlined before DEF_SKILL.
void ShadowAlly::storeInBundle(spd::Bundle& bundle) const {
	mobs::npcs::NPC::storeInBundle(bundle);
	bundle.putInt(DEFEND_POS, defendingPos);
	bundle.putBool(MOVING_TO_DEFEND, movingToDefendPos);
	bundle.putInt(DEF_SKILL, defenseSkill_);
}

void ShadowAlly::restoreFromBundle(spd::Bundle& bundle) {
	mobs::npcs::NPC::restoreFromBundle(bundle);
	if (bundle.contains(DEFEND_POS)) {
		defendingPos = bundle.getInt(DEFEND_POS);
	}
	movingToDefendPos = bundle.getBoolean(MOVING_TO_DEFEND);
	defenseSkill_ = bundle.getInt(DEF_SKILL);
}

const char* ShadowAlly::javaClassName() const {
	return kShadowAllyName;
}

// Java's instance initializer (:73-75).
ShadowClone::ShadowClone() {
	baseChargeUse = 35.0f;
}

// Java (:59-66).
spd::String ShadowClone::targetingPrompt() {
	if (getShadowAlly() == nullptr) {
		return ArmorAbility::targetingPrompt();
	}
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:68-71). A SHADOW: ArmorAbility::useTargeting is non-virtual.
bool ShadowClone::useTargeting() {
	return false;
}

// Java (:77-84).
float ShadowClone::chargeUse(Hero& hero) {
	if (getShadowAlly() == nullptr) {
		return ArmorAbility::chargeUse(hero);
	}
	return 0.0f;
}

// Java (:86-123).
void ShadowClone::activate(items::armor::ClassArmor& armor, Hero& hero,
                           int32_t target) {
	ShadowAlly* const ally = getShadowAlly();

	if (ally != nullptr) {
		// Java's `Integer target` is null or a cell; negative is the null.
		if (target < 0) {
			return;
		}
		ally->directTocell(target);
	} else {
		levels::Level& level = levelFor("ShadowClone::activate");
		spd::ArrayList<int32_t> spawnPoints;
		for (int32_t i : watabou::utils::PathFinder::NEIGHBOURS8) {
			const int32_t p = hero.pos + i;
			if (Actor::findChar(p) == nullptr &&
			    flagAt(level.passable, p, "ShadowClone::activate(passable)")) {
				spawnPoints.add(p);
			}
		}

		if (!spawnPoints.isEmpty()) {
			armor.charge -= chargeUse(hero);
			items::Item::updateQuickslot();

			const spd::Ref<ShadowAlly> shadow =
				spd::makeRef<ShadowAlly>(hero.lvl);
			shadow->pos = spawnPoints.get(watabou::utils::Random::index(
				static_cast<size_t>(spawnPoints.size())));
			addMob(shadow);

			ShadowAlly::appear(*shadow, shadow->pos);

			buffs::Invisibility::dispel();
			hero.spendAndNext(Actor::TICK);
		} else {
			static const messages::MessageClass kSpiritHawkClass{
				"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
				"abilities.huntress.SpiritHawk",
				nullptr};
			utils::GLog::w(
				messages::Messages::get(&kSpiritHawkClass, "no_space"));
		}
	}
}

// Java (:130-133).
// Java (:126): HeroIcon::SHADOW_CLONE.
int32_t ShadowClone::icon() {
	return ui::HeroIcon::SHADOW_CLONE;
}

std::vector<Talent> ShadowClone::talents() {
	return {Talent::SHADOW_BLADE, Talent::CLONED_ARMOR, Talent::PERFECT_COPY,
	        Talent::HEROIC_ENERGY};
}

// Java (:135-142).
ShadowAlly* ShadowClone::getShadowAlly() {
	for (const spd::Ref<Actor>& actor : Actor::chars()) {
		Char* const ch = actor->asChar();
		if (ch != nullptr &&
		    std::strcmp(ch->javaClassName(), kShadowAllyName) == 0) {
			return static_cast<ShadowAlly*>(ch);
		}
	}
	return nullptr;
}

const char* ShadowClone::javaClassName() const {
	return kName;
}

const messages::MessageClass* ShadowClone::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredShadowClone = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone",
	ShadowClone);
const bool kRegisteredShadowAlly = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone$ShadowAlly",
	ShadowAlly);

}  // namespace

}  // namespace rogue
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
