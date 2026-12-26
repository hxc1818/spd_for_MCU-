// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// AscensionChallenge (SPN v4.0.3), implementation. AscensionChallenge.h owns
// the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";
const char* const kBlockerName = "com.shatteredpixel.shatteredpixeldungeon."
                                "actors.buffs.AscensionChallenge$"
                                "AscensionBuffBlocker";

const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kHealing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";

// Unported classes whose Java branches this file has to represent.
const char* const kTransmogRat = "com.shatteredpixel.shatteredpixeldungeon."
                                "actors.hero.abilities.Ratmogrify$TransmogRat";
const char* const kShopkeeper =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper";
const char* const kGhostHero = "com.shatteredpixel.shatteredpixeldungeon.items."
                              "artifacts.DriedRose$GhostHero";

// Java's HashMap<Class<? extends Mob>, Float> modifiers (:72-103), flattened
// to every JVM binary name that `isAssignableFrom` would accept for each key:
// the key itself plus every Java subclass, transitively. The keys are
// unrelated Mob subclasses, so at most one entry can match a char and the
// HashMap's iteration order (identity-hash dependent in Java) cannot change
// the answer -- see AscensionChallenge.h.
struct Modifier {
	const char* name;
	float value;
};

const Modifier kModifiers[] = {
	// 10f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat", 10.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Albino", 10.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FetidRat", 10.0f},
	// 9f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake", 9.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll", 9.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollExile", 9.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollTrickster",
	 9.0f},
	// 8.5f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm", 8.5f},
	// 8f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab", 8.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GreatCrab", 8.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.HermitCrab", 8.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Slime", 8.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CausticSlime",
	 8.0f},
	// 5f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Skeleton", 5.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer$"
	 "NecroSkeleton",
	 5.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief", 5.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit", 5.0f},
	// 4.5f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100", 4.5f},
	// 4f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Guard", 4.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer", 4.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.SpectralNecromancer",
	 4.0f},
	// 2.5f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bat", 2.5f},
	// 2.25f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute", 2.25f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredBrute",
	 2.25f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman", 2.25f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$RedShaman",
	 2.25f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$BlueShaman",
	 2.25f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Shaman$PurpleShaman",
	 2.25f},
	// 2f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner", 2.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSpinner",
	 2.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200", 2.0f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM201", 2.0f},
	// 1.67f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul", 1.67f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGhoul",
	 1.67f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental", 1.67f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	 "FireElemental",
	 1.67f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	 "FrostElemental",
	 1.67f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	 "ShockElemental",
	 1.67f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	 "ChaosElemental",
	 1.67f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	 "NewbornFireElemental",
	 1.67f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	 "AllyNewBornElemental",
	 1.67f},
	// 1.5f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock", 1.5f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKWarlock",
	 1.5f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk", 1.5f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKMonk",
	 1.5f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Senior", 1.5f},
	// 1.33f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem", 1.33f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGolem",
	 1.33f},
	// 1.2f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon", 1.2f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogRipper",
	 1.2f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Succubus", 1.2f},
	// 1.1f
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye", 1.1f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogEye",
	 1.1f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Scorpio", 1.1f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Acidic", 1.1f},
	{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogScorpio",
	 1.1f},
};

constexpr size_t kModifierCount = sizeof(kModifiers) / sizeof(kModifiers[0]);

// Java: modifiers.get(cls) after cls.isAssignableFrom(...). 1f is Java's
// fall-through return.
float modifierFor(const char* javaName) {
	for (size_t i = 0; i < kModifierCount; i++) {
		if (std::strcmp(kModifiers[i].name, javaName) == 0) {
			return kModifiers[i].value;
		}
	}
	return 1.0f;
}

bool hasModifier(const char* javaName) {
	for (size_t i = 0; i < kModifierCount; i++) {
		if (std::strcmp(kModifiers[i].name, javaName) == 0) {
			return true;
		}
	}
	return false;
}

// Java's `instanceof Ghoul || instanceof RipperDemon` (:192) and the two
// single-class checks of AscensionCorruptResist (:228-231), as exact names
// including the Java subclasses.
bool isGhoul(const char* javaName) {
	return std::strcmp(
	           javaName,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul") ==
	           0 ||
	       std::strcmp(javaName,
	                   "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                   "DwarfKing$DKGhoul") == 0;
}

bool isRipperDemon(const char* javaName) {
	return std::strcmp(javaName,
	                   "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                   "RipperDemon") == 0 ||
	       std::strcmp(javaName,
	                   "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                   "YogDzewa$YogRipper") == 0;
}

// Java's hero.buff(AscensionChallenge.class): an exact-class lookup, so the
// static_cast is Java's unchecked (T) cast.
AscensionChallenge* ascensionOf(Char& ch) {
	const spd::Ref<Buff> buff = ch.buff(kName);
	return static_cast<AscensionChallenge*>(buff.get());
}

// Java's Dungeon.hero dereference; a null hero refuses like its NPE.
void requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"AscensionChallenge::%s: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero)",
			where);
	}
}

// Java's Dungeon.level dereference; a null level refuses like its NPE.
void requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"AscensionChallenge::%s: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level)",
			where);
	}
}

}  // namespace

// Java's instance initializer (:242-244).
AscensionChallenge::AscensionChallenge() {
	revivePersists = true;
}

// Java (:105-125).
float AscensionChallenge::statModifier(Char& ch) {
	if (Dungeon::hero == nullptr ||
	    Dungeon::hero->buff(kName) == nullptr) {
		return 1.0f;
	}

	// SEAM: Ratmogrify.TransmogRat is unported (see the header). Java would
	// remap to getOriginal() first; guessing the original would be worse than
	// refusing.
	if (std::strcmp(ch.javaClassName(), kTransmogRat) == 0) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"AscensionChallenge::statModifier: Ratmogrify$TransmogRat and "
			"getOriginal() are not ported (AscensionChallenge.java:110-112)");
	}

	if (ch.buff(kBlockerName) != nullptr) {
		return 1.0f;
	}

	return modifierFor(ch.javaClassName());
}

// Java (:128-137).
void AscensionChallenge::beckonEnemies() {
	if (Dungeon::hero == nullptr) {
		return;
	}
	AscensionChallenge* const chal = ascensionOf(*Dungeon::hero);
	if (chal != nullptr && chal->stacks >= 2.0f) {
		requireLevel("beckonEnemies");
		for (const spd::Ref<mobs::Mob>& m : Dungeon::level->mobs) {
			if (m->alignment == Char::Alignment::ENEMY &&
			    m->distance(*Dungeon::hero) > 8) {
				m->beckon(Dungeon::hero->pos);
			}
		}
	}
}

// Java (:140-149).
float AscensionChallenge::enemySpeedModifier(mobs::Mob& m) {
	if (Dungeon::hero == nullptr) {
		return 1.0f;
	}
	AscensionChallenge* const chal = ascensionOf(*Dungeon::hero);
	if (chal != nullptr && m.alignment == Char::Alignment::ENEMY &&
	    chal->stacks >= 4.0f && m.state != m.HUNTING &&
	    m.state != m.FLEEING) {
		return 2.0f;
	}
	return 1.0f;
}

// Java (:152-159).
float AscensionChallenge::modifyHeroSpeed(float speed) {
	if (Dungeon::hero == nullptr) {
		return speed;
	}
	AscensionChallenge* const chal = ascensionOf(*Dungeon::hero);
	if (chal != nullptr && chal->stacks >= 6.0f) {
		return spd::Math::min(speed / 2.0f, 1.0f);
	}
	return speed;
}

// Java (:161-166).
bool AscensionChallenge::qualifiedForPacifist() {
	if (Dungeon::hero == nullptr) {
		return false;
	}
	AscensionChallenge* const chal = ascensionOf(*Dungeon::hero);
	if (chal != nullptr) {
		return !chal->stacksLowered;
	}
	return false;
}

// Java (:168-212).
void AscensionChallenge::processEnemyKill(Char& enemy) {
	requireHero("processEnemyKill");
	AscensionChallenge* const chal = ascensionOf(*Dungeon::hero);
	if (chal == nullptr) {
		return;
	}

	// SEAM: Ratmogrify.TransmogRat is unported (see the header).
	if (std::strcmp(enemy.javaClassName(), kTransmogRat) == 0) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"AscensionChallenge::processEnemyKill: Ratmogrify$TransmogRat and "
			"getOriginal() are not ported (AscensionChallenge.java:172-175)");
	}

	// Only enemies that are boosted count.
	if (enemy.buff(kBlockerName) != nullptr) {
		return;
	}

	if (!hasModifier(enemy.javaClassName())) {
		return;
	}

	const float oldStacks = chal->stacks;
	if (isGhoul(enemy.javaClassName()) ||
	    isRipperDemon(enemy.javaClassName())) {
		chal->stacks -= 0.5f;
	} else {
		chal->stacks -= 1.0f;
	}
	chal->stacks = spd::Math::max(0.0f, chal->stacks);
	if (!chal->stacksLowered) {
		chal->stacksLowered = true;
		// Java: GLog.p(Messages.get(AscensionChallenge.class, "weaken"));
		// -- GLog is unported UI.
	} else if (chal->stacks < 8.0f &&
	           static_cast<int32_t>(chal->stacks / 2.0f) !=
	               static_cast<int32_t>(oldStacks / 2.0f)) {
		// Java: GLog.p(... "weaken") -- unported UI.
	}

	// If the hero is at the max level, grant them 10 effective xp per stack
	// cleared, for the purposes of on-xp-gain effects.
	if (oldStacks > chal->stacks &&
	    Dungeon::hero->lvl == hero::Hero::MAX_LEVEL) {
		Dungeon::hero->earnExp(
			spd::Math::round(10.0f * (oldStacks - chal->stacks)),
			chal->javaClassName());
	}

	// Java: BuffIndicator.refreshHero(); -- unported UI.
}

// Java (:214-240).
int32_t AscensionChallenge::ascensionCorruptResist(mobs::Mob& m) {
	requireHero("ascensionCorruptResist");
	// Default to just using their EXP value if no ascent challenge is
	// happening.
	if (Dungeon::hero->buff(kName) == nullptr) {
		return m.EXP;
	}

	// SEAM: Ratmogrify.TransmogRat is unported (see the header).
	if (std::strcmp(m.javaClassName(), kTransmogRat) == 0) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"AscensionChallenge::ascensionCorruptResist: "
			"Ratmogrify$TransmogRat and getOriginal() are not ported "
			"(AscensionChallenge.java:220-222)");
	}

	if (m.buff(kBlockerName) != nullptr) {
		return m.EXP;
	}

	if (isRipperDemon(m.javaClassName())) {
		return 10;  // reduced due to their numbers
	} else if (isGhoul(m.javaClassName())) {
		return 7;  // half of 13, rounded up
	} else if (hasModifier(m.javaClassName())) {
		return spd::Math::max(13, m.EXP);  // same exp as an eye
	}
	return m.EXP;
}

// Java (:251-287).
void AscensionChallenge::onLevelSwitch() {
	requireHero("onLevelSwitch");
	if (Dungeon::depth < Statistics::highestAscent) {
		Statistics::highestAscent = Dungeon::depth;
		justAscended = true;
		if (Dungeon::bossLevel()) {
			const spd::Ref<Buff> hunger =
				Dungeon::hero->buff(kHunger);
			if (hunger == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"AscensionChallenge::onLevelSwitch: the hero has no "
					"Hunger buff (Java NPE'd at "
					"Dungeon.hero.buff(Hunger.class), "
					"AscensionChallenge.java:256)");
			}
			static_cast<Hunger&>(*hunger).satisfy(Hunger::STARVING);
			Buff::affect<Healing>(Dungeon::hero, kHealing)
				->setHeal(Dungeon::hero->HT, 0, 20);
		} else {
			stacks += 2.0f;

			// Doors locked by the hero are reset, to prevent blocking out
			// enemies.
			requireLevel("onLevelSwitch");
			for (int32_t i = 0; i < Dungeon::level->length(); i++) {
				if (Dungeon::level->map[static_cast<size_t>(i)] ==
				    levels::Terrain::HERO_LKD_DR) {
					levels::Level::set(i, levels::Terrain::DOOR,
					                   Dungeon::level.get());
				}
			}

			// Clears any existing mobs from the level and adds one initial
			// one.
			const spd::ArrayList<spd::Ref<mobs::Mob>> mobsCopy =
				Dungeon::level->mobs.toArray();
			for (const spd::Ref<mobs::Mob>& mob : mobsCopy) {
				if (!mob->reset()) {
					Dungeon::level->mobs.remove(mob);
				}
			}
			Dungeon::level->spawnMob(12);
		}
	}
	if (Statistics::highestAscent < 20) {
		requireLevel("onLevelSwitch");
		const spd::ArrayList<spd::Ref<mobs::Mob>> mobsCopy =
			Dungeon::level->mobs.toArray();
		for (const spd::Ref<mobs::Mob>& m : mobsCopy) {
			if (std::strcmp(m->javaClassName(), kShopkeeper) == 0) {
				static_cast<mobs::npcs::Shopkeeper*>(m.get())->flee();
			}
		}
	}
}

// Java (:292-321).
void AscensionChallenge::saySwitch() {
	if (Dungeon::bossLevel()) {
		if (justAscended) {
			utils::GLog::p(messages::Messages::get(messageClass(), "break"));
			for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
				if (std::strcmp(actorRef->javaClassName(), kGhostHero) ==
				    0) {
					static_cast<items::artifacts::DriedRose::GhostHero*>(
						actorRef.get())
						->sayAppeared();
				}
			}
		}
	} else {
		if (Dungeon::depth == 1) {
			utils::GLog::n(messages::Messages::get(messageClass(), "almost"));
		} else if (stacks >= 8.0f) {
			utils::GLog::n(messages::Messages::get(messageClass(), "damage"));
		} else if (stacks >= 6.0f) {
			utils::GLog::n(messages::Messages::get(messageClass(), "slow"));
		} else if (stacks >= 4.0f) {
			utils::GLog::n(messages::Messages::get(messageClass(), "haste"));
		} else if (stacks >= 2.0f) {
			utils::GLog::n(messages::Messages::get(messageClass(), "beckon"));
		}
		if (stacks > 4.0f && !stacksLowered) {
			utils::GLog::h(messages::Messages::get(messageClass(),
			                                       "weaken_info_no_kills"));
		} else if (stacks > 8.0f) {
			utils::GLog::h(
				messages::Messages::get(messageClass(), "weaken_info"));
		}
	}
	justAscended = false;
}

// Java (:323-347).
bool AscensionChallenge::act() {
	beckonEnemies();

	// The hero starts progressively taking damage over time at 8+ stacks.
	if (stacks >= 8.0f && !Dungeon::bossLevel()) {
		damageInc += (stacks - 4.0f) / 4.0f;
		if (damageInc >= 1.0f) {
			if (target == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"AscensionChallenge::act: target is null (Java NPE'd at "
					"target.damage, AscensionChallenge.java:332)");
			}
			target->damage(static_cast<int32_t>(damageInc),
			               Char::DamageSource(*this));
			damageInc -= static_cast<float>(
				static_cast<int32_t>(damageInc));

			if (target == Dungeon::hero.get() && !target->isAlive()) {
				Badges::validateDeathFromFriendlyMagic();
				utils::GLog::n(
					messages::Messages::get(messageClass(), "on_kill"));
				Dungeon::fail(spd::findClass(
					"com.shatteredpixel.shatteredpixeldungeon.items.Amulet"));
			}
		}
	} else {
		damageInc = 0.0f;
	}

	spend(TICK);
	return true;
}

// Java (:349-352): BuffIndicator.AMULET is not in the ported constants, and
// ui/BuffIndicator.h is read-only in this wave.
int32_t AscensionChallenge::icon() {
	return ui::BuffIndicator::NONE;
}

// Java (:354-367).
void AscensionChallenge::tintIcon(watabou::noosa::Image& icon) {
	if (stacks < 2.0f) {
		icon.hardlight(0.5f, 1.0f, 0.0f);
	} else if (stacks < 4.0f) {
		icon.hardlight(1.0f, 1.0f, 0.0f);
	} else if (stacks < 6.0f) {
		icon.hardlight(1.0f, 0.67f, 0.0f);
	} else if (stacks < 8.0f) {
		icon.hardlight(1.0f, 0.33f, 0.0f);
	} else {
		icon.hardlight(1.0f, 0.0f, 0.0f);
	}
}

// Java (:369-387).
spd::String AscensionChallenge::desc() {
	spd::String result = messages::Messages::get(messageClass(), "desc");
	result = result + "\n";
	if (stacks < 2.0f) {
		result = result + "\n" +
		         messages::Messages::get(messageClass(), "desc_clear");
	} else {
		if (stacks >= 2.0f) {
			result = result + "\n" +
			         messages::Messages::get(messageClass(), "desc_beckon");
		}
		if (stacks >= 4.0f) {
			result = result + "\n" +
			         messages::Messages::get(messageClass(), "desc_haste");
		}
		if (stacks >= 6.0f) {
			result = result + "\n" +
			         messages::Messages::get(messageClass(), "desc_slow");
		}
		if (stacks >= 8.0f) {
			result = result + "\n" +
			         messages::Messages::get(messageClass(), "desc_damage");
		}
	}
	return result;
}

// Java (:394-400).
void AscensionChallenge::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(STACKS, stacks);
	bundle.putFloat(DAMAGE, damageInc);
	bundle.putBool(STACKS_LOWERED, stacksLowered);
}

// Java (:402-408).
void AscensionChallenge::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	stacks = bundle.getFloat(STACKS);
	damageInc = bundle.getFloat(DAMAGE);
	stacksLowered = bundle.getBoolean(STACKS_LOWERED);
}

const char* AscensionChallenge::javaClassName() const {
	return kName;
}

bool AscensionChallenge::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* AscensionChallenge::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

// Java (:411).
const char* AscensionChallenge::AscensionBuffBlocker::javaClassName() const {
	return kBlockerName;
}

bool AscensionChallenge::AscensionBuffBlocker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kBlockerName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
AscensionChallenge::AscensionBuffBlocker::messageClass() const {
	static const messages::MessageClass kChain{kBlockerName,
	                                            Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge",
	AscensionChallenge);

const bool kBlockerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge$AscensionBuffBlocker",
	AscensionChallenge::AscensionBuffBlocker);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
