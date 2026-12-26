// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.duelist.Challenge (SPN v4.0.3), implementation. The header owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Challenge.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "compat/compat.h"
#include "compat/java_math.h"
// Dungeon.h names GamesInProgress::Info without declaring it; include the
// declaration first (Dungeon.h is owned by another lane).
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace duelist {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge";
const char* const kEliminationMatchTracker = "com.shatteredpixel."
                                            "shatteredpixeldungeon.actors."
                                            "hero.abilities.duelist.Challenge$"
                                            "EliminationMatchTracker";
const char* const kDuelParticipant = "com.shatteredpixel.shatteredpixeldungeon."
                                    "actors.hero.abilities.duelist.Challenge$"
                                    "DuelParticipant";
const char* const kSpectatorFreeze = "com.shatteredpixel.shatteredpixeldungeon."
                                    "actors.hero.abilities.duelist.Challenge$"
                                    "SpectatorFreeze";

// The -fno-rtti forms of the Java instanceof tests (see the .cpp sites):
// every class in the npcs package extends NPC, and Mimic's ported runtime
// classes are Mimic/GoldenMimic/CrystalMimic (EbonyMimic is unported, so it can
// never be an object's class in this build -- the Room.h convention).
const char* const kNpcsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.";
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";

// Java: private static final String LEFT = "left"; (:305)
//         private static final String TAKEN_DMG = "taken_dmg"; (:306)
const char* const LEFT = "left";
const char* const TAKEN_DMG = "taken_dmg";

// Java dereferences Dungeon.level directly: a missing level is its NPE.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java reads Dungeon.hero directly: a missing hero is its NPE (the
// Multiplicity/SpiritHawk convention).
Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned: a Char without a
// shared owner refuses instead of letting shared_from_this terminate (the
// ScrollOfChallenge/Guard convention).
spd::Ref<Char> refOf(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared reference "
			"Java's GC always had", where, ch.javaClassName());
	}
	return ref;
}

// Java reads Dungeon.level.heroFOV[target] directly; a short array is Java's
// ArrayIndexOutOfBoundsException.
bool fovAt(const levels::Level& level, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d is outside heroFOV (length %d)", where, pos,
			static_cast<int32_t>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(pos)] != 0;
}

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char subclasses
// in the Java tree and Hero has none, so on a non-null Char this is exactly
// "not a Hero" -- Char::asHero() is the port's hierarchy seam (Blindweed).
bool isMob(Char& ch) {
	return ch.asHero() == nullptr;
}

// The `(Mob)ch` cast that follows `ch instanceof Mob`; sound for the same
// hierarchy reason.
mobs::Mob& asMob(Char& ch) {
	return static_cast<mobs::Mob&>(ch);
}

bool isNpc(const char* name) {
	return std::strncmp(name, kNpcsPrefix, std::strlen(kNpcsPrefix)) == 0;
}

bool isMimic(const char* name) {
	return std::strcmp(name, kMimic) == 0 ||
	       std::strcmp(name, kGoldenMimic) == 0 ||
	       std::strcmp(name, kCrystalMimic) == 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// Challenge (:55-198)
// ---------------------------------------------------------------------------

// Java's instance initializer (:57-59).
Challenge::Challenge() {
	baseChargeUse = 50.0f;
}

// Java (:71-74): the target cell is used as-is.
int32_t Challenge::targetedPos(Char& user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:66-69).
spd::String Challenge::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:76-84): the base charge, then the Elimination Match discount while
// its tracker is attached. `chargeUse *= Math.pow(...)` is a compound
// assignment: the double product narrows back to float.
float Challenge::chargeUse(Hero& hero) {
	float chargeUse = ArmorAbility::chargeUse(hero);
	if (hero.buff(kEliminationMatchTracker) != nullptr) {
		// reduced charge use by 16%/30%/41%/50%
		chargeUse = static_cast<float>(
			chargeUse *
			Math::pow(0.84, static_cast<double>(
				hero.pointsInTalent(Talent::ELIMINATION_MATCH))));
	}
	return chargeUse;
}

// Java (:86-193). Everything up to the armor lines is ported; the tail after
// them is unreachable in this build.
void Challenge::activate(items::armor::ClassArmor& armor, Hero& hero,
                         int32_t target) {
	// int32_t target is Java's Integer; -1 is the port's null sentinel.
	if (target == -1) {
		return;
	}

	levels::Level& level = requireLevel("Challenge::activate");

	Char* const targetCh = Actor::findChar(target);
	if (targetCh == nullptr || !fovAt(level, target, "Challenge::activate")) {
		// Java: GLog.w(Messages.get(this, "no_target")); -- GLog is unported
		// and the key has no baked translation.
		return;
	}

	if (hero.buff(kDuelParticipant) != nullptr) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "already_dueling"));
		return;
	}

	// Java: targetCh.alignment != ENEMY
	//       && !(targetCh instanceof Mimic && targetCh.alignment == NEUTRAL)
	if (targetCh->alignment != Char::Alignment::ENEMY &&
	    !(isMimic(targetCh->javaClassName()) &&
	      targetCh->alignment == Char::Alignment::NEUTRAL)) {
		// Java: GLog.w(Messages.get(this, "ally_target")); -- GLog.
		return;
	}

	watabou::utils::BoolArray passable =
		watabou::utils::BArray::or_(level.passable, level.avoid, nullptr);
	for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
		Char* const c = actorRef->asChar();
		if (c != nullptr && c != &hero) {
			if (c->pos < 0 ||
			    static_cast<size_t>(c->pos) >= passable.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Challenge::activate: char cell %d is outside the "
					"passable array", c->pos);
			}
			passable[static_cast<size_t>(c->pos)] = 0;
		}
	}

	watabou::utils::PathFinder::buildDistanceMap(targetCh->pos, passable);
	const std::vector<int32_t> reachable =
		watabou::utils::PathFinder::distance;

	int32_t blinkpos = hero.pos;
	if (hero.hasTalent(Talent::CLOSE_THE_GAP) && !hero.rooted) {
		const int32_t blinkrange =
			1 + hero.pointsInTalent(Talent::CLOSE_THE_GAP);
		watabou::utils::PathFinder::buildDistanceMap(
			hero.pos,
			watabou::utils::BArray::or_(level.passable, level.avoid,
			                            nullptr),
			blinkrange);

		const std::vector<int32_t>& distance =
			watabou::utils::PathFinder::distance;
		for (size_t i = 0; i < distance.size(); i++) {
			if (i >= reachable.size() || i >= level.passable.size() ||
			    i >= level.avoid.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Challenge::activate: cell %d is outside the distance "
					"arrays", static_cast<int32_t>(i));
			}
			if (distance[i] == spd::Integer::MAX_VALUE ||
			    reachable[i] == spd::Integer::MAX_VALUE ||
			    (!level.passable[i] &&
			     !(hero.flying && level.avoid[i])) ||
			    static_cast<int32_t>(i) == targetCh->pos) {
				continue;
			}

			if (level.distance(static_cast<int32_t>(i),
			                   targetCh->pos) <
			    level.distance(blinkpos, targetCh->pos)) {
				blinkpos = static_cast<int32_t>(i);
			} else if (level.distance(static_cast<int32_t>(i),
			                         targetCh->pos) ==
			           level.distance(blinkpos, targetCh->pos)) {
				if (level.trueDistance(static_cast<int32_t>(i),
				                       hero.pos) <
				    level.trueDistance(blinkpos, hero.pos)) {
					blinkpos = static_cast<int32_t>(i);
				}
			}
		}
	}

	if (blinkpos < 0 || static_cast<size_t>(blinkpos) >= reachable.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Challenge::activate: blink cell %d is outside the reachable "
			"array", blinkpos);
	}
	if (reachable[static_cast<size_t>(blinkpos)] ==
	    spd::Integer::MAX_VALUE) {
		// Java: GLog.w(Messages.get(this, "unreachable_target")); -- GLog.
		if (hero.rooted) {
			scenes::PixelScene::shake(1.0f, 1.0f);
		}
		return;
	}

	if (level.distance(blinkpos, targetCh->pos) > 5) {
		// Java: GLog.w(Messages.get(this, "distant_target")); -- GLog.
		if (hero.rooted) {
			scenes::PixelScene::shake(1.0f, 1.0f);
		}
		return;
	}

	if (blinkpos != hero.pos) {
		// Java uses Dungeon.hero here, not its own parameter.
		Hero& dungeonHero = requireHero("Challenge::activate(blink)");
		dungeonHero.pos = blinkpos;
		level.occupyCell(dungeonHero);
		// Java: Dungeon.observe(); GameScene.updateFog();
		// Dungeon.hero.checkVisibleMobs(); -- observe() is a loud stub in
		// this build (Dungeon.h); updateFog() is not declared in the M1
		// GameScene port (tilemap rendering only) and is skipped.
		Dungeon::observe();
		dungeonHero.checkVisibleMobs();

		// Java: Dungeon.hero.sprite.place(...); CellEmitter...;
		// Sample.INSTANCE.play(...) -- sprite/particles/audio only.
	}

	const bool bossTarget =
		Char::hasProp(targetCh, Char::Property::BOSS);
	for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
		Char* const toFreeze = actorRef->asChar();
		if (toFreeze == nullptr) {
			continue;
		}
		// Java's condition is kept verbatim -- including its repeated
		// targetCh hasProp reads (it tests the target, not toFreeze).
		if (toFreeze != targetCh &&
		    toFreeze->alignment != Char::Alignment::ALLY &&
		    !isNpc(toFreeze->javaClassName()) &&
		    (!bossTarget ||
		     !(Char::hasProp(targetCh, Char::Property::BOSS) ||
		       Char::hasProp(targetCh, Char::Property::BOSS_MINION)))) {
			Actor::delayChar(actorRef, DuelParticipant::DURATION);
			buffs::Buff::affect<SpectatorFreeze>(
				refOf(*toFreeze, "Challenge::activate(freeze)"),
				kSpectatorFreeze, DuelParticipant::DURATION);
		}
	}

	buffs::Buff::affect<DuelParticipant>(
		refOf(*targetCh, "Challenge::activate(target)"), kDuelParticipant);
	buffs::Buff::affect<DuelParticipant>(
		refOf(hero, "Challenge::activate(hero)"), kDuelParticipant);
	if (isMob(*targetCh)) {
		asMob(*targetCh).aggro(&hero);
	}

	scenes::GameScene::flash(0x80FFFFFF);
	// Java: Sample.INSTANCE.play(Assets.Sounds.DESCEND); -- audio only.

	// Java (:183-184).
	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();

	// Java (:185-192): the sprite zap is visual only.
	buffs::Invisibility::dispel();
	hero.next();

	if (hero.buff(kEliminationMatchTracker) != nullptr) {
		hero.buff(kEliminationMatchTracker)->detach();
	}
}

// Java (:195-198), declaration order.
// Java (:62): HeroIcon::CHALLENGE.
int32_t Challenge::icon() {
	return ui::HeroIcon::CHALLENGE;
}

std::vector<Talent> Challenge::talents() {
	return {Talent::CLOSE_THE_GAP, Talent::INVIGORATING_VICTORY,
	        Talent::ELIMINATION_MATCH, Talent::HEROIC_ENERGY};
}

const messages::MessageClass* Challenge::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

const char* Challenge::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// Challenge$EliminationMatchTracker (:200)
// ---------------------------------------------------------------------------

const char* EliminationMatchTracker::javaClassName() const {
	return kEliminationMatchTracker;
}

bool EliminationMatchTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kEliminationMatchTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* EliminationMatchTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kEliminationMatchTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Challenge$DuelParticipant (:202-321)
// ---------------------------------------------------------------------------

// Java: public static float DURATION = 10f; (:204)
float DuelParticipant::DURATION = 10.0f;

// Java's field initializers (:206-207). left is Java's `(int)DURATION`, the
// saturating narrowing (Math::toInt).
DuelParticipant::DuelParticipant() {
	left = Math::toInt(DURATION);
}

// Java (:209-212).
int32_t DuelParticipant::icon() {
	return ui::BuffIndicator::CHALLENGE;
}

// Java (:214-217).
float DuelParticipant::iconFadePercent() {
	return Math::max(0.0f, (DURATION - static_cast<float>(left)) / DURATION);
}

// Java (:219-222): Integer.toString(left). java_math.h's Integer::toString has
// no definition in this tree, so std::to_string supplies the same digits
// (FlavourBuff.cpp's precedent).
spd::String DuelParticipant::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:224-226).
void DuelParticipant::addDamage(int32_t dmg) {
	takenDmg += dmg;
}

// Java (:228-251).
bool DuelParticipant::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DuelParticipant::act: target is null (Java dereferenced it, "
			"Challenge.java:236)");
	}

	left--;
	if (left == 0) {
		detach();
	} else {
		Char* other = nullptr;
		for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
			Char* const ch = actorRef->asChar();
			if (ch != nullptr && ch != target &&
			    ch->buff(kDuelParticipant) != nullptr) {
				other = ch;
			}
		}

		if (other == nullptr ||
		    target->alignment == other->alignment ||
		    requireLevel("DuelParticipant::act")
			        .distance(target->pos, other->pos) > 5) {
			detach();
		}
	}

	spend(TICK);
	return true;
}

// Java (:253-298).
void DuelParticipant::detach() {
	Buff::detach();

	// Java compares against Dungeon.hero; a null hero is only reachable on the
	// branches that then dereference it, which refuse below.
	Hero* const dungeonHero = Dungeon::hero.get();

	if (target != dungeonHero) {
		// Java: if (!target.isAlive()
		//           || target.alignment == Dungeon.hero.alignment)
		const bool sameAlignment =
			!target->isAlive()
			    ? true
			    : target->alignment ==
			          requireHero("DuelParticipant::detach")
			              .alignment;
		if (sameAlignment) {
			// Java: Sample.INSTANCE.play(Assets.Sounds.BOSS); -- audio only.

			Hero& hero = requireHero("DuelParticipant::detach(victory)");
			if (hero.hasTalent(Talent::INVIGORATING_VICTORY)) {
				const spd::Ref<Buff> heroBuffRef = hero.buff(kDuelParticipant);
				const DuelParticipant* const heroBuff =
					static_cast<DuelParticipant*>(heroBuffRef.get());

				int32_t hpToHeal = 0;
				if (heroBuff != nullptr) {
					hpToHeal = heroBuff->takenDmg;
				}

				// heals for 30%/50%/65%/75% of taken damage plus
				// 5/10/15/20 bonus, based on talent points
				const int32_t points =
					hero.pointsInTalent(Talent::INVIGORATING_VICTORY);
				hpToHeal = static_cast<int32_t>(Math::round(
					static_cast<double>(hpToHeal) *
					(1.0 - Math::pow(static_cast<double>(0.707f),
					                 static_cast<double>(points)))));
				hpToHeal += 5 * points;
				hpToHeal = Math::min(hpToHeal, hero.HT - hero.HP);
				if (hpToHeal > 0) {
					hero.HP += hpToHeal;
					// Java: hero.sprite emitter + showStatusWithIcon --
					// sprite/particles, skipped headless.
				}
			}
		}
	} else {
		if (dungeonHero->isAlive()) {
			scenes::GameScene::flash(0x80FFFFFF);

			if (dungeonHero->hasTalent(Talent::ELIMINATION_MATCH)) {
				Buff::affect<EliminationMatchTracker>(
					refOf(*target, "DuelParticipant::detach"),
					kEliminationMatchTracker, 3.0f);
			}
		}
	}

	for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
		Char* const ch = actorRef->asChar();
		if (ch == nullptr) {
			continue;
		}
		const spd::Ref<Buff> freeze = ch->buff(kSpectatorFreeze);
		if (freeze != nullptr) {
			freeze->detach();
		}
		const spd::Ref<Buff> duel = ch->buff(kDuelParticipant);
		if (duel != nullptr && ch != target) {
			duel->detach();
		}
	}
}

// Java (:300-303).
spd::String DuelParticipant::desc() {
	return messages::Messages::get(messageClass(), "desc", left);
}

// Java (:308-313): super, then the two keys.
void DuelParticipant::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
	bundle.putInt(TAKEN_DMG, takenDmg);
}

// Java (:315-320): super, then the two reads.
void DuelParticipant::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getInt(LEFT);
	takenDmg = bundle.getInt(TAKEN_DMG);
}

const char* DuelParticipant::javaClassName() const {
	return kDuelParticipant;
}

bool DuelParticipant::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDuelParticipant) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DuelParticipant::messageClass() const {
	static const messages::MessageClass kChain{kDuelParticipant,
	                                            Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Challenge$SpectatorFreeze (:323-349)
// ---------------------------------------------------------------------------

// Java's initializer (:345-347): immunities.addAll(new
// BlobImmunity().immunities()). The temporary BlobImmunity is Ref-constructed
// (the port's ownership rule) and only queried; the HashSet dedup is the
// contains() check.
SpectatorFreeze::SpectatorFreeze() {
	const spd::Ref<buffs::BlobImmunity> blob =
		spd::makeRef<buffs::BlobImmunity>();
	for (const spd::String& immunity : blob->immunities()) {
		if (!immunities_.contains(immunity)) {
			immunities_.add(immunity);
		}
	}
}

// Java (:325-335): CharSprite.State add/remove. The sprite is unported: a null
// sprite is a no-op (Java would NPE), a real one refuses (the Doom.cpp
// precedent).
void SpectatorFreeze::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(actors::sprites::CharSprite::State::DARKENED);
		target->sprite->add(actors::sprites::CharSprite::State::PARALYSED);
	} else {
		if (target->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom") == nullptr) {
			target->sprite->remove(actors::sprites::CharSprite::State::DARKENED);
		}
		if (target->paralysed == 0) {
			target->sprite->remove(actors::sprites::CharSprite::State::PARALYSED);
		}
	}
}

// Java (:337-343): refund the frozen time, then the normal detach.
void SpectatorFreeze::detach() {
	FlavourBuff::detach();
	if (cooldown() > 0.0f) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SpectatorFreeze::detach: target is null (Java dereferenced "
				"it, Challenge.java:341)");
		}
		Actor::delayChar(refOf(*target, "SpectatorFreeze::detach"),
		                 -cooldown());
	}
}

const char* SpectatorFreeze::javaClassName() const {
	return kSpectatorFreeze;
}

bool SpectatorFreeze::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSpectatorFreeze) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SpectatorFreeze::messageClass() const {
	static const messages::MessageClass kChain{
		kSpectatorFreeze, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registry: the ability and its nested helpers, under their JVM binary names.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredChallenge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge",
	Challenge);
const bool kRegisteredEliminationMatchTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge$EliminationMatchTracker",
	EliminationMatchTracker);
const bool kRegisteredDuelParticipant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge$DuelParticipant",
	DuelParticipant);
const bool kRegisteredSpectatorFreeze = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge$SpectatorFreeze",
	SpectatorFreeze);

}  // namespace

}  // namespace duelist
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
