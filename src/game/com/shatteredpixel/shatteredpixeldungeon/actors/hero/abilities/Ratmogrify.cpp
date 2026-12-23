// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.Ratmogrify (SPN v4.0.3), implementation. Ratmogrify.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/Ratmogrify.h"

#include <cstring>
#include <limits>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Adrenaline.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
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

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify";
const char* const kTransmogRat =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify$TransmogRat";

const char* const kAdrenaline =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kEnthralled =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfSirensSong$Enthralled";
const char* const kRat =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat";
const char* const kStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
const char* const kAscensionBuffBlocker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge$AscensionBuffBlocker";

// Java: ORIGINAL/ALLIED (:319-320).
const char* const ORIGINAL = "original";
const char* const ALLIED = "allied";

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

bool hasJavaClass(const Char& ch, const char* javaName) {
	return std::strcmp(ch.javaClassName(), javaName) == 0;
}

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

// GameScene.add(Mob) is level.mobs.add + Actor.add + the sprite; the sprite
// half is guarded when a scene exists (Burning.cpp's rule).
void addMob(const spd::Ref<mobs::Mob>& mob) {
	levels::Level& level = levelFor("Ratmogrify");
	level.mobs.add(mob);
	Actor::add(mob);
	if (scenes::GameScene::scene != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Ratmogrify: GameScene::addMobSprite is not ported "
			"(GameScene.java:1133-1138)");
	}
}

}  // namespace

// Java's instance initializers (:193-198 and :315-317).
TransmogRat::TransmogRat() {
	// Java: spriteClass = RatSprite.class; -- sprites are unported, the
	// field keeps its null default.
	// always false, as we derive stats from what we are transmogging from
	// (which was already added)
	firstAdded = false;

	immunities.add(spd::String(kAllyBuff));
}

// Java (:203-223). Java's parameter shadows the field and the body writes
// this.original; the port names it originalMob.
void TransmogRat::setup(const spd::Ref<mobs::Mob>& originalMob) {
	original = originalMob;
	original->clearTime();

	HP = original->HP;
	HT = original->HT;

	defenseSkill_ = original->defenseSkill_;

	EXP = original->EXP;
	maxLvl = original->maxLvl;

	if (original->state == original->SLEEPING) {
		state = SLEEPING;
	} else if (original->state == original->HUNTING) {
		state = HUNTING;
	} else {
		state = WANDERING;
	}
}

// Java (:225-231).
spd::Ref<mobs::Mob> TransmogRat::getOriginal() {
	if (original != nullptr) {
		original->HP = HP;
		original->pos = pos;
	}
	return original;
}

// Java (:235-251). The particle/audio tail is skipped; destroy() is virtual
// and reaches the ported override below, exactly like Java.
bool TransmogRat::act() {
	if (timeLeft <= 0) {
		const spd::Ref<mobs::Mob> orig = getOriginal();
		original = nullptr;
		if (orig == nullptr) {
			// Java NPEs inside GameScene.add(null); refuse explicitly.
			spd::throwJavaException(
				"NullPointerException",
				"TransmogRat::act: original is null (Java NPEs in "
				"GameScene.add)");
		}
		addMob(orig);

		EXP = 0;
		destroy();
		// Java: sprite.killAndErase(); CellEmitter...; Sample... -- skipped.
		return true;
	}
	return mobs::Mob::act();
}

// Java (:253-257). `super.spend` is Char's (Mob does not override it).
void TransmogRat::spend(float time) {
	if (!allied) {
		timeLeft -= time;
	}
	Char::spend(time);
}

// Java (:259-268).
void TransmogRat::makeAlly() {
	allied = true;
	alignment = Char::Alignment::ALLY;
	timeLeft = std::numeric_limits<float>::infinity();
	if (original != nullptr) {
		original->pos = pos;
		// the specific ally buff doesn't matter here, we just want to process
		// ally effects
		Hero& hero = requireHero("TransmogRat::makeAlly");
		buffs::AllyBuff::affectAndLoot(*original, hero, kEnthralled);
	}
}

// Java (:270-273).
int32_t TransmogRat::attackSkill(Char* target) {
	if (original == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TransmogRat::attackSkill: original is null");
	}
	return original->attackSkill(target);
}

// Java (:274-277).
int32_t TransmogRat::drRoll() {
	if (original == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "TransmogRat::drRoll: original is null");
	}
	return original->drRoll();
}

// Java (:278-285). `damage *= Math.pow(...)` is an int compound assignment:
// the product is computed in double and truncated back to int.
int32_t TransmogRat::damageRoll() {
	if (original == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "TransmogRat::damageRoll: original is null");
	}
	int32_t damage = original->damageRoll();
	// Java short-circuits on !allied before reading Dungeon.hero; keep that
	// order so an allied rat never needs a hero.
	if (!allied) {
		Hero& hero = requireHero("TransmogRat::damageRoll");
		if (hero.hasTalent(Talent::RATSISTANCE)) {
			damage = static_cast<int32_t>(
				static_cast<double>(damage) *
				spd::Math::pow(
					static_cast<double>(0.9f),
					static_cast<double>(
						hero.pointsInTalent(Talent::RATSISTANCE))));
		}
	}
	return damage;
}

// Java (:287-291).
float TransmogRat::attackDelay() {
	if (original == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "TransmogRat::attackDelay: original is null");
	}
	return original->attackDelay();
}

// Java (:292-296).
void TransmogRat::rollToDropLoot() {
	if (original == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TransmogRat::rollToDropLoot: original is null");
	}
	original->pos = pos;
	original->rollToDropLoot();
}

// Java (:298-308).
void TransmogRat::destroy() {
	mobs::Mob::destroy();
	if (alignment == Char::Alignment::ENEMY && original != nullptr) {
		const spd::Class* const originalClass =
			spd::findClass(original->javaClassName());
		journal::Bestiary::setSeen(originalClass);
		journal::Bestiary::countEncounter(originalClass);
	}
	if (original != nullptr && hasJavaClass(*original, kStatue)) {
		// Java: Notes.remove(original.landmark()); -- a null landmark never
		// matches a record, so skipping it is Java's no-op.
		const char* const landmark = original->landmark();
		if (landmark != nullptr) {
			journal::Notes::remove(journal::Notes::landmarkValueOf(landmark));
		}
	}
}

// Java (:311-313): Messages.get(this, "name", original.name()).
spd::String TransmogRat::name() {
	if (original == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "TransmogRat::name: original is null");
	}
	return messages::Messages::get(messageClass(), "name", original->name());
}

const messages::MessageClass* TransmogRat::messageClass() const {
	// Mob/Char/Actor carry no message properties; Java's superclass walk ends
	// at Object, so the chain ends here.
	static const messages::MessageClass kChain{kTransmogRat, nullptr};
	return &kChain;
}

// Java (:322-339).
void TransmogRat::storeInBundle(spd::Bundle& bundle) const {
	mobs::Mob::storeInBundle(bundle);
	bundle.putBundlable(ORIGINAL, original.get());
	bundle.putBool(ALLIED, allied);
}

void TransmogRat::restoreFromBundle(spd::Bundle& bundle) {
	mobs::Mob::restoreFromBundle(bundle);

	if (!bundle.contains(ORIGINAL)) {
		// Java's Bundle.get returns null and the next line NPEs.
		spd::throwJavaException(
			"NullPointerException",
			"TransmogRat::restoreFromBundle: original was null in the save "
			"(Java NPE'd at original.defenseSkill, Ratmogrify.java:334)");
	}
	original = spd::Ref<mobs::Mob>(
		static_cast<mobs::Mob*>(bundle.get(ORIGINAL)));
	defenseSkill_ = original->defenseSkill_;
	EXP = original->EXP;

	allied = bundle.getBoolean(ALLIED);
	if (allied) {
		alignment = Char::Alignment::ALLY;
	}
}

const char* TransmogRat::javaClassName() const {
	return kTransmogRat;
}

// Java's instance initializer (:61-63).
Ratmogrify::Ratmogrify() {
	baseChargeUse = 50.0f;
}

// Java (:68-71).
spd::String Ratmogrify::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:73-76). A SHADOW: ArmorAbility::targetedPos is non-virtual here.
int32_t Ratmogrify::targetedPos(Char& user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:78-179).
void Ratmogrify::activate(items::armor::ClassArmor& armor, Hero& hero,
                          int32_t target) {
	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target < 0) {
		return;
	}

	Char* const ch = Actor::findChar(target);
	levels::Level& level = levelFor("Ratmogrify::activate");

	if (ch == nullptr ||
	    !flagAt(level.heroFOV, target, "Ratmogrify::activate(heroFOV)")) {
		// Java: GLog.w(Messages.get(this, "no_target")); -- unported log.
		return;
	} else if (ch == &hero) {
		if (!hero.hasTalent(Talent::RATFORCEMENTS)) {
			// Java: GLog.w(Messages.get(this, "self_target"));
			return;
		} else {
			spd::ArrayList<int32_t> spawnPoints;

			for (int32_t i : watabou::utils::PathFinder::NEIGHBOURS8) {
				const int32_t p = hero.pos + i;
				if (Actor::findChar(p) == nullptr &&
				    flagAt(level.passable, p,
				           "Ratmogrify::activate(passable)")) {
					spawnPoints.add(p);
				}
			}

			int32_t ratsToSpawn =
				hero.pointsInTalent(Talent::RATFORCEMENTS);

			while (ratsToSpawn > 0 && !spawnPoints.isEmpty()) {
				const int32_t index = watabou::utils::Random::index(
					static_cast<size_t>(spawnPoints.size()));

				const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
				rat->alignment = Char::Alignment::ALLY;
				rat->state = rat->HUNTING;
				buffs::Buff::affect<
					buffs::AscensionChallenge::AscensionBuffBlocker>(
					requireCharRef(*rat, "Ratmogrify::activate(Ratforcements)"),
					kAscensionBuffBlocker);
				addMob(rat);
				items::scrolls::ScrollOfTeleportation::appear(
					*rat, spawnPoints.get(index));

				spawnPoints.remove(index);
				ratsToSpawn--;
			}
		}
	} else if (ch->alignment != Char::Alignment::ENEMY ||
	           ch->asHero() != nullptr || hasJavaClass(*ch, kRat)) {
		// Java: `!(ch instanceof Mob)` is ch.asHero() == nullptr; `ch
		// instanceof Rat` has no seam, so the exact class name is compared
		// (a Rat subclass is not recognised -- see Ratmogrify.h).
		// GLog.w(Messages.get(this, "cant_transform"));
		return;
	} else if (hasJavaClass(*ch, kTransmogRat)) {
		TransmogRat& transmog = static_cast<TransmogRat&>(*ch);
		if (transmog.allied || !hero.hasTalent(Talent::RATLOMACY)) {
			// GLog.w(Messages.get(this, "cant_transform"));
			return;
		} else {
			transmog.makeAlly();
			// Java: Speck HEART emitter + Sample audio -- skipped.
			if (hero.pointsInTalent(Talent::RATLOMACY) > 1) {
				buffs::Buff::affect<buffs::Adrenaline>(
					requireCharRef(*ch, "Ratmogrify::activate"), kAdrenaline,
					2.0f * (hero.pointsInTalent(Talent::RATLOMACY) - 1));
			}
		}
	} else if (Char::hasProp(ch, Char::Property::MINIBOSS) ||
	           Char::hasProp(ch, Char::Property::BOSS)) {
		// GLog.w(Messages.get(this, "too_strong"));
		return;
	} else {
		const spd::Ref<Char> targetRef =
			requireCharRef(*ch, "Ratmogrify::activate");
		// Java's `(Mob) ch`: the branch above established it is not a Hero.
		const spd::Ref<mobs::Mob> mob =
			std::static_pointer_cast<mobs::Mob>(targetRef);

		const spd::Ref<TransmogRat> rat = spd::makeRef<TransmogRat>();
		rat->setup(mob);
		rat->pos = ch->pos;

		// preserve some buffs
		spd::HashSet<spd::Ref<buffs::Buff>> persistentBuffs;
		for (const spd::Ref<buffs::Buff>& b : ch->buffs()) {
			if (b->revivePersists) {
				persistentBuffs.add(b);
			}
		}

		Actor::remove(std::static_pointer_cast<Actor>(targetRef));
		// Java: ch.sprite.killAndErase(); -- sprite is unported, skipped.
		level.mobs.remove(mob);

		for (const spd::Ref<buffs::Buff>& b : persistentBuffs) {
			ch->add(b);
		}

		addMob(rat);

		// Java: TargetHealthIndicator.instance.target(null);
		// CellEmitter.get(rat.pos).burst(...); Sample... -- skipped.

		// for rare cases where a buff was keeping a mob alive (e.g. gnoll
		// brute rage)
		if (!rat->isAlive()) {
			rat->die();
		} else {
			level.occupyCell(*rat);
		}
	}

	// Java (:172-173).
	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();

	// Java (:175-176).
	buffs::Invisibility::dispel();
	hero.spendAndNext(Actor::TICK);
}

// Java (:186-189).
// Java (:182): HeroIcon::RATMOGRIFY.
int32_t Ratmogrify::icon() {
	return ui::HeroIcon::RATMOGRIFY;
}

std::vector<Talent> Ratmogrify::talents() {
	return {Talent::RATSISTANCE, Talent::RATLOMACY, Talent::RATFORCEMENTS,
	        Talent::HEROIC_ENERGY};
}

const char* Ratmogrify::javaClassName() const {
	return kName;
}

const messages::MessageClass* Ratmogrify::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredRatmogrify = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify",
	Ratmogrify);
const bool kRegisteredTransmogRat = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify$TransmogRat",
	TransmogRat);

}  // namespace

}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
