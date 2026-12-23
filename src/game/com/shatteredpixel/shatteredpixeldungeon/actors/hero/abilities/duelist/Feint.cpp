// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.duelist.Feint (SPN v4.0.3), implementation. The header owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Feint.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Door.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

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
	"Feint";
const char* const kAfterImageName = "com.shatteredpixel.shatteredpixeldungeon."
                                   "actors.hero.abilities.duelist.Feint$"
                                   "AfterImage";
const char* const kFeintConfusionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Feint$AfterImage$FeintConfusion";
// Java: AfterImageSprite.class -- a MirrorSprite subclass with no C++ port;
// only the dotted name is stored (Mob::spriteClass is a String).
const char* const kAfterImageSpriteName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Feint$AfterImage$AfterImageSprite";

// The Buff classes defenseSkill() reaches, by their JVM binary names.
const char* const kHaste = "com.shatteredpixel.shatteredpixeldungeon.actors."
                           "buffs.Haste";
const char* const kVulnerable = "com.shatteredpixel.shatteredpixeldungeon."
                               "actors.buffs.Vulnerable";
const char* const kWeakness = "com.shatteredpixel.shatteredpixeldungeon.actors."
                             "buffs.Weakness";
const char* const kCounterAbilityTacker = "com.shatteredpixel."
                                          "shatteredpixeldungeon.actors.hero."
                                          "Talent$CounterAbilityTacker";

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

// Buff::affect/prolong take a Ref<Char> because Char is Ref-owned: a Char
// without a shared owner refuses instead of letting shared_from_this
// terminate (the ScrollOfChallenge/Guard convention).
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

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char subclasses
// in the Java tree and Hero has none, so on a non-null Char this is exactly
// "not a Hero" -- Char::asHero() is the port's hierarchy seam (Blindweed).
bool isMob(Char& ch) {
	return ch.asHero() == nullptr;
}

// The `(Mob)ch` cast that follows `ch instanceof Mob`; sound for the same
// hierarchy reason. Named mobOf(), not asMob(): AfterImage derives from Char,
// and Char now has an asMob() member of its own, which would hide this free
// function inside every AfterImage member (C++ unqualified lookup stops at
// class scope). Java has neither helper -- both names are port inventions.
mobs::Mob& mobOf(Char& ch) {
	return static_cast<mobs::Mob&>(ch);
}

// Java: GameScene.add(Mob mob, float delay) (GameScene.java:1176-1185). The
// M1 GameScene has no add(Mob), so its level and scheduler halves are
// reproduced here -- the same seam Wraith.cpp/GuardianTrap.cpp document.
void gameSceneAdd(const spd::Ref<AfterImage>& mob) {
	requireLevel("Feint::activate(add)").mobs.add(mob);

	// Java: delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
	const float delay = Math::ceil(Actor::now()) - Actor::now();

	if (scenes::GameScene::scene != nullptr) {
		// Java: scene.addMobSprite(mob); -- rendering only (the sprite
		// package is unported); the scheduler half is what game logic needs.
		Actor::addDelayed(mob, delay);
		mob->spendToWhole();
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Feint (:56-158)
// ---------------------------------------------------------------------------

// Java's instance initializer (:58-60).
Feint::Feint() {
	baseChargeUse = 35.0f;
}

// Java (:67-69). C++ shadow of the non-virtual ArmorAbility method; see the
// header note.
bool Feint::useTargeting() {
	return false;
}

// Java (:71-74).
spd::String Feint::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:76-79): the target cell is used as-is.
int32_t Feint::targetedPos(Char& user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:81-153). The validation and the synchronous tail are ported; the
// sprite jump animation is not, and the armor lines refuse.
void Feint::activate(items::armor::ClassArmor& armor, Hero& hero,
                     int32_t target) {
	// int32_t target is Java's Integer; -1 is the port's null sentinel.
	if (target == -1) {
		return;
	}

	levels::Level& level = requireLevel("Feint::activate");

	if (!level.adjacent(hero.pos, target)) {
		// Java: GLog.w(Messages.get(this, "too_far")); -- GLog is unported.
		return;
	}

	if (requireHero("Feint::activate").rooted) {
		scenes::PixelScene::shake(1.0f, 1.0f);
		// Java: GLog.w(Messages.get(this, "bad_location")); -- GLog.
		return;
	}

	if (target < 0 || static_cast<size_t>(target) >= level.solid.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Feint::activate: cell %d is outside the level", target);
	}
	if (level.solid[static_cast<size_t>(target)] != 0 ||
	    Actor::findChar(target) != nullptr) {
		// Java: GLog.w(Messages.get(this, "bad_location")); -- GLog.
		return;
	}

	hero.busy();
	// Java: Sample.INSTANCE.play(Assets.Sounds.MISS); -- audio only.

	hero.spend(1.0f);

	// Java: AfterImage image = new AfterImage(); image.pos = hero.pos;
	// GameScene.add(image); image.syncToHero(hero);
	const spd::Ref<AfterImage> image = spd::makeRef<AfterImage>();
	image->pos = hero.pos;
	gameSceneAdd(image);
	image->syncToHero(hero);

	// Java (:124-142): imageAttackPos from TargetHealthIndicator (or the
	// mirrored position) and the purely visual Delayer/sprite.attack. No
	// headless state -- skipped.

	// Java (:144-149): every mob that was hunting the hero, or that is an
	// awake enemy within two tiles of the image, now hunts the image.
	for (const spd::Ref<mobs::Mob>& m : level.mobs) {
		if ((m->isTargeting(&hero) && m->state == m->HUNTING) ||
		    (m->alignment == Char::Alignment::ENEMY &&
		     m->state != m->PASSIVE && m->state != m->SLEEPING &&
		     level.distance(m->pos, image->pos) <= 2)) {
			m->aggro(image.get());
		}
	}

	// Java (:105-116): hero.sprite.jump(hero.pos, target, 0, 0.1f, callback).
	// The animation is unported; its callback body (the real state change) is
	// run here, after activate()'s synchronous statements, so their Java order
	// is preserved (the header's ORDERING NOTE).
	if (level.map[static_cast<size_t>(hero.pos)] ==
	    levels::Terrain::OPEN_DOOR) {
		levels::features::Door::leave(hero.pos);
	}
	hero.pos = target;
	level.occupyCell(hero);
	buffs::Invisibility::dispel();
	hero.next();

	// Java (:151-152).
	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();
}

// Java (:155-158), declaration order.
// Java (:63): HeroIcon::FEINT.
int32_t Feint::icon() {
	return ui::HeroIcon::FEINT;
}

std::vector<Talent> Feint::talents() {
	return {Talent::FEIGNED_RETREAT, Talent::EXPOSE_WEAKNESS,
	        Talent::COUNTER_ABILITY, Talent::HEROIC_ENERGY};
}

const messages::MessageClass* Feint::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

const char* Feint::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// Feint$AfterImage (:160-279)
// ---------------------------------------------------------------------------

// Java's instance initializer (:162-175).
AfterImage::AfterImage() {
	spriteClass = kAfterImageSpriteName;
	defenseSkill_ = 0;

	properties_.add(Char::Property::IMMOVABLE);

	alignment = Alignment::ALLY;
	state = PASSIVE;

	HP = HT = 1;

	// fades just before the hero's next action
	actPriority_ = Actor::HERO_PRIO + 1;

	// Java (:237-239): immunities.addAll(new BlobImmunity().immunities()).
	const spd::Ref<buffs::BlobImmunity> blob =
		spd::makeRef<buffs::BlobImmunity>();
	for (const spd::String& immunity : blob->immunities()) {
		if (!immunities.contains(immunity)) {
			immunities.add(immunity);
		}
	}
}

// Java (:177-180): Char::name() is not ported, so this is a fresh virtual.
spd::String AfterImage::name() {
	return spd::String("");
}

// Java (:182-185).
spd::String AfterImage::description() {
	return spd::String("");
}

// Java (:187-190): never interactable.
bool AfterImage::canInteract(Char* c) {
	(void)c;
	return false;
}

// Java (:192-197).
bool AfterImage::act() {
	destroy();
	// Java: sprite.die(); -- a null sprite is a no-op headless (Java would
	// NPE); a real sprite runs the ported CharSprite::die().
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->die();
	}
	return true;
}

// Java (:199-203).
void AfterImage::syncToHero(Hero& hero) {
	if (cooldown() != hero.cooldown()) {
		spendConstant(hero.cooldown() - cooldown());
	}
}

// Java (:205-208): the afterimage takes no damage.
void AfterImage::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
}

// Java (:210-230).
int32_t AfterImage::defenseSkill(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"AfterImage::defenseSkill: enemy is null (Java dereferenced "
			"enemy.alignment, Feint.java:212)");
	}

	if (enemy->alignment == Alignment::ENEMY) {
		// Java: if (enemy instanceof Mob) ((Mob)enemy).clearEnemy();
		if (isMob(*enemy)) {
			mobOf(*enemy).clearEnemy();
		}
		// Java: Buff.affect(enemy, FeintConfusion.class, 1);
		buffs::Buff::affect<FeintConfusion>(
			refOf(*enemy, "AfterImage::defenseSkill"), kFeintConfusionName,
			1.0f);

		// Java: if (enemy.sprite != null) enemy.sprite.showLost();
		if (enemy->sprite != nullptr) {
			enemy->sprite->showLost();
		}

		// Java dereferences Dungeon.hero directly. Headless policy (Mob.h):
		// the talent reads only gate hero-owned effects, so with no hero the
		// answer is Java's "hero has nothing"; a hero runs the real branches.
		Hero* const hero = Dungeon::hero.get();
		if (hero != nullptr) {
			if (hero->hasTalent(Talent::FEIGNED_RETREAT)) {
				buffs::Buff::prolong<buffs::Haste>(
					refOf(*hero, "AfterImage::defenseSkill"), kHaste,
					2.0f * static_cast<float>(hero->pointsInTalent(
						       Talent::FEIGNED_RETREAT)));
			}
			if (hero->hasTalent(Talent::EXPOSE_WEAKNESS)) {
				const float duration =
					2.0f * static_cast<float>(hero->pointsInTalent(
						       Talent::EXPOSE_WEAKNESS));
				buffs::Buff::prolong<buffs::Vulnerable>(
					refOf(*enemy, "AfterImage::defenseSkill"), kVulnerable,
					duration);
				buffs::Buff::prolong<buffs::Weakness>(
					refOf(*enemy, "AfterImage::defenseSkill"), kWeakness,
					duration);
			}
			if (hero->hasTalent(Talent::COUNTER_ABILITY)) {
				buffs::Buff::prolong<talent::CounterAbilityTacker>(
					refOf(*hero, "AfterImage::defenseSkill"),
					kCounterAbilityTacker, 3.0f);
			}
		}
	}
	return 0;
}

// Java (:232-235): never accept a buff.
bool AfterImage::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java (:241-246): super.sprite() then AfterImageSprite.updateArmor().
// AfterImageSprite is a MirrorSprite and neither is ported.
sprites::CharSprite* AfterImage::sprite() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"AfterImage::sprite: AfterImageSprite (a MirrorSprite) is not ported "
		"(Feint.java:242-246)");
}

const char* AfterImage::javaClassName() const {
	return kAfterImageName;
}

// ---------------------------------------------------------------------------
// Feint$AfterImage$FeintConfusion (:248-250)
// ---------------------------------------------------------------------------

const char* FeintConfusion::javaClassName() const {
	return kFeintConfusionName;
}

bool FeintConfusion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFeintConfusionName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* FeintConfusion::messageClass() const {
	static const messages::MessageClass kChain{
		kFeintConfusionName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registry: the ability and its nested helpers, under their JVM binary names.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredFeint =
	SPD_REGISTER_CLASS("com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	                   "abilities.duelist.Feint",
	                   Feint);
const bool kRegisteredAfterImage = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Feint$AfterImage",
	AfterImage);
const bool kRegisteredFeintConfusion = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Feint$AfterImage$FeintConfusion",
	FeintConfusion);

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
