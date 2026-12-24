// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfCorruption (SPN v4.0.3), implementation. WandOfCorruption.h owns the
// port's scope and its seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfCorruption.h"

#include <cstring>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Daze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SoulMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

namespace {

using actors::buffs::Buff;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorruption";

// --- the debuff table's class names -----------------------------------------
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";
// Java lists Drowsy at 0f. Drowsy has no port; the name entry keeps the
// containsKey() answer exact for resistance scaling (it can never be attached
// in this build), with a null factory and a 0 weight so chances() never picks
// it.
const char* const kDrowsy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kDaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Daze";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kMagicalSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep";
const char* const kSoulMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SoulMark";
const char* const kCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
const char* const kFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kDoom =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";

// --- the instanceof checks' class names --------------------------------------
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
const char* const kArmoredStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue";
const char* const kPiranha =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha";
const char* const kPhantomPiranha =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha";
const char* const kBee =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";
const char* const kWraith =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";
const char* const kSwarm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm";
const char* const kDwarfKing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";

// Java: `ch instanceof X` for the ported class families. Char has no
// isInstanceOf() seam (-fno-rtti), so the exact runtime class name is compared
// against X and its ported subclasses -- the WandOfTransfusion::isMimic rule.
bool isOneOf(const char* name, std::initializer_list<const char*> classes) {
	for (const char* const cls : classes) {
		if (std::strcmp(name, cls) == 0) {
			return true;
		}
	}
	return false;
}

// Java: Reflection.newInstance(buffClass) + buff.attachTo(target) +
// buff.spend(duration * target.resist(buff)). The port needs an instance to
// ask Char::isImmune(), and Actor::spend() is protected, so this applier is
// T itself with no overrides: the attached object answers every class
// question exactly like a plain T (javaClassName() and the isInstanceOf chain
// are inherited) and its save name is T's. It exists only because the
// registry-based Buff::append<T> cannot construct a class whose registration
// lands with it in the same integration step.
template <class T>
struct DebuffApplier : T {
	static void apply(actors::Char& target, float duration) {
		const spd::Ref<DebuffApplier> buff = spd::makeRef<DebuffApplier>();
		buff->attachTo(target);
		buff->spend(duration * target.resist(*buff));
	}
};

// The create() half: Java's Reflection.newInstance for the immunity probe.
template <class T>
spd::Ref<Buff> createDebuff() {
	return spd::makeRef<T>();
}

// Buff::affect(Dungeon.hero, RockArmor.class) needs the shared reference
// Java's GC always had (Buff.h's ownership note).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfCorruption: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java: AscensionChallenge.AscensionCorruptResist(enemy). Ported in
// AscensionChallenge (:214-240).
float ascensionCorruptResist(actors::mobs::Mob& enemy) {
	return static_cast<float>(
		actors::buffs::AscensionChallenge::ascensionCorruptResist(enemy));
}

// The exact-class lookup Java spells MAJOR_DEBUFFS.containsKey(cls).
bool hasEntry(const WandOfCorruption::DebuffTable& table, const char* name) {
	for (const WandOfCorruption::DebuffEntry& e : table) {
		if (std::strcmp(e.name, name) == 0) {
			return true;
		}
	}
	return false;
}

// Static-archive linkage: Corruption, Doom and Amok are reached through
// Buff::affect/prolong's templates and dotted names, so their TUs must be kept
// in the link. The volatile reads in corruptEnemy()/onHit() stop the optimiser
// from discarding these (a plain `(void)` is dropped at -O2). The table buffs
// need no thunk: their factory/applier in this TU is a direct ODR-use.
spd::Ref<actors::buffs::Corruption> (*volatile const kLinkCorruption)() =
	[]() { return spd::makeRef<actors::buffs::Corruption>(); };
spd::Ref<actors::buffs::Doom> (*volatile const kLinkDoom)() =
	[]() { return spd::makeRef<actors::buffs::Doom>(); };
spd::Ref<actors::buffs::Amok> (*volatile const kLinkAmok)() =
	[]() { return spd::makeRef<actors::buffs::Amok>(); };

}  // namespace

// Java's static initialiser (:90-124): the minor table, in declaration order.
const WandOfCorruption::DebuffTable& WandOfCorruption::minorDebuffs() {
	static const DebuffTable kMinor = {
		{kWeakness, 2.0f, &createDebuff<actors::buffs::Weakness>,
		 &DebuffApplier<actors::buffs::Weakness>::apply},
		{kVulnerable, 2.0f, &createDebuff<actors::buffs::Vulnerable>,
		 &DebuffApplier<actors::buffs::Vulnerable>::apply},
		{kCripple, 1.0f, &createDebuff<actors::buffs::Cripple>,
		 &DebuffApplier<actors::buffs::Cripple>::apply},
		{kBlindness, 1.0f, &createDebuff<actors::buffs::Blindness>,
		 &DebuffApplier<actors::buffs::Blindness>::apply},
		{kTerror, 1.0f, &createDebuff<actors::buffs::Terror>,
		 &DebuffApplier<actors::buffs::Terror>::apply},
		{kChill, 0.0f, &createDebuff<actors::buffs::Chill>,
		 &DebuffApplier<actors::buffs::Chill>::apply},
		{kOoze, 0.0f, &createDebuff<actors::buffs::Ooze>,
		 &DebuffApplier<actors::buffs::Ooze>::apply},
		{kRoots, 0.0f, &createDebuff<actors::buffs::Roots>,
		 &DebuffApplier<actors::buffs::Roots>::apply},
		{kVertigo, 0.0f, &createDebuff<actors::buffs::Vertigo>,
		 &DebuffApplier<actors::buffs::Vertigo>::apply},
		{kDrowsy, 0.0f, nullptr, nullptr},
		{kBleeding, 0.0f, &createDebuff<actors::buffs::Bleeding>,
		 &DebuffApplier<actors::buffs::Bleeding>::apply},
		{kBurning, 0.0f, &createDebuff<actors::buffs::Burning>,
		 &DebuffApplier<actors::buffs::Burning>::apply},
		{kPoison, 0.0f, &createDebuff<actors::buffs::Poison>,
		 &DebuffApplier<actors::buffs::Poison>::apply},
	};
	return kMinor;
}

// Java's static initialiser (:109-124): the major table.
const WandOfCorruption::DebuffTable& WandOfCorruption::majorDebuffs() {
	static const DebuffTable kMajor = {
		{kAmok, 3.0f, &createDebuff<actors::buffs::Amok>,
		 &DebuffApplier<actors::buffs::Amok>::apply},
		{kSlow, 2.0f, &createDebuff<actors::buffs::Slow>,
		 &DebuffApplier<actors::buffs::Slow>::apply},
		{kHex, 2.0f, &createDebuff<actors::buffs::Hex>,
		 &DebuffApplier<actors::buffs::Hex>::apply},
		{kParalysis, 1.0f, &createDebuff<actors::buffs::Paralysis>,
		 &DebuffApplier<actors::buffs::Paralysis>::apply},
		{kDaze, 0.0f, &createDebuff<actors::buffs::Daze>,
		 &DebuffApplier<actors::buffs::Daze>::apply},
		{kDread, 0.0f, &createDebuff<actors::buffs::Dread>,
		 &DebuffApplier<actors::buffs::Dread>::apply},
		{kCharm, 0.0f, &createDebuff<actors::buffs::Charm>,
		 &DebuffApplier<actors::buffs::Charm>::apply},
		{kMagicalSleep, 0.0f, &createDebuff<actors::buffs::MagicalSleep>,
		 &DebuffApplier<actors::buffs::MagicalSleep>::apply},
		{kSoulMark, 0.0f, &createDebuff<actors::buffs::SoulMark>,
		 &DebuffApplier<actors::buffs::SoulMark>::apply},
		{kCorrosion, 0.0f, &createDebuff<actors::buffs::Corrosion>,
		 &DebuffApplier<actors::buffs::Corrosion>::apply},
		{kFrost, 0.0f, &createDebuff<actors::buffs::Frost>,
		 &DebuffApplier<actors::buffs::Frost>::apply},
		{kDoom, 0.0f, &createDebuff<actors::buffs::Doom>,
		 &DebuffApplier<actors::buffs::Doom>::apply},
	};
	return kMajor;
}

WandOfCorruption::WandOfCorruption() {
	image_ = sprites::ItemSpriteSheet::WAND_CORRUPTION;
}

// Java (:126-193).
void WandOfCorruption::onZap(const mechanics::Ballistica& bolt) {
	if (!bolt.collisionPos.has_value()) {
		// Java unboxes the Integer collisionPos: null is its NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfCorruption::onZap: Ballistica.collisionPos is null");
	}
	const int32_t cell = *bolt.collisionPos;

	actors::Char* const ch = actors::Actor::findChar(cell);

	if (ch != nullptr) {
		// Java: if (!(ch instanceof Mob)) return; -- Hero is the only other
		// direct Char subclass (Char::asHero() is the port's hierarchy seam).
		if (ch->asHero() != nullptr) {
			return;
		}

		corrupt(static_cast<actors::mobs::Mob&>(*ch));

		wandProc(*ch, chargesPerCast());
		// Java: Sample.INSTANCE.play(Assets.Sounds.HIT_MAGIC, ...) -- audio.
	} else {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"WandOfCorruption::onZap: Dungeon.level is null");
		}
		Dungeon::level->pressCell(cell);
	}
}

// Java (:138-185): everything onZap does to the enemy before wandProc().
void WandOfCorruption::corrupt(actors::mobs::Mob& enemy) {
	if (std::strcmp(enemy.javaClassName(), kDwarfKing) == 0) {
		Statistics::qualifiedForBossChallengeBadge = false;
	}

	float power = corruptingPower();

	// Java: float enemyResist = ... (:144-169).
	const float resist = enemyResist(enemy);

	// Java: cannot re-corrupt or doom an enemy, so give them a major debuff
	// instead (:171-174).
	if (enemy.buff(kCorruption) != nullptr || enemy.buff(kDoom) != nullptr) {
		power = resist - 0.001f;
	}

	if (power > resist) {
		corruptEnemy(enemy);
	} else {
		const float debuffChance = power / resist;
		if (com::watabou::utils::Random::Float() < debuffChance) {
			debuffEnemy(enemy, majorDebuffs());
		} else {
			debuffEnemy(enemy, minorDebuffs());
		}
	}
}

// Java: float corruptingPower = 3 + buffedLvl()/3f; (:142).
float WandOfCorruption::corruptingPower() {
	return 3.0f + static_cast<float>(buffedLvl()) / 3.0f;
}

// Java (:144-169).
float WandOfCorruption::enemyResist(actors::mobs::Mob& enemy) {
	const char* const name = enemy.javaClassName();

	float resist;
	if (isOneOf(name, {kMimic, kGoldenMimic, kCrystalMimic, kStatue,
	                   kArmoredStatue})) {
		resist = 1.0f + static_cast<float>(Dungeon::depth);
	} else if (isOneOf(name, {kPiranha, kPhantomPiranha, kBee})) {
		resist = 1.0f + static_cast<float>(Dungeon::depth) / 2.0f;
	} else if (std::strcmp(name, kWraith) == 0) {
		// Divide by 5 as wraiths are always at full HP and are therefore ~5x
		// harder to corrupt.
		resist = (1.0f + static_cast<float>(Dungeon::scalingDepth()) / 4.0f) /
		         5.0f;
	} else if (std::strcmp(name, kSwarm) == 0) {
		// Child swarms don't give exp, so the wand forces this here.
		resist = 1.0f + ascensionCorruptResist(enemy);
		if (resist == 1.0f) {
			resist = 1.0f + 3.0f;
		}
	} else {
		resist = 1.0f + ascensionCorruptResist(enemy);
	}

	// 100% health: 5x resist, 75%: 3.25x, 50%: 2x, 25%: 1.25x.
	resist *= 1.0f +
	          4.0f * Math::pow(static_cast<float>(enemy.HP) /
	                              static_cast<float>(enemy.HT),
	                          2.0f);

	// Debuffs placed on the enemy reduce their resistance.
	for (const spd::Ref<Buff>& buff : enemy.buffs()) {
		if (hasEntry(majorDebuffs(), buff->javaClassName())) {
			resist *= (1.0f - MAJOR_DEBUFF_WEAKEN);
		} else if (hasEntry(minorDebuffs(), buff->javaClassName())) {
			resist *= (1.0f - MINOR_DEBUFF_WEAKEN);
		} else if (buff->type == Buff::buffType::NEGATIVE) {
			resist *= (1.0f - MINOR_DEBUFF_WEAKEN);
		}
	}
	return resist;
}

// Java (:195-220).
void WandOfCorruption::debuffEnemy(actors::mobs::Mob& enemy,
                                  const DebuffTable& category) {
	// Do not consider buffs which are already assigned, or that the enemy is
	// immune to.
	std::vector<std::pair<int32_t, float>> weights;
	weights.reserve(category.size());
	for (size_t i = 0; i < category.size(); i++) {
		const DebuffEntry& entry = category[i];
		float weight = entry.weight;
		if (weight > 0.0f) {
			if (enemy.buff(entry.name) != nullptr) {
				weight = 0.0f;
			} else {
				const spd::Ref<Buff> probe = entry.create();
				if (probe == nullptr) {
					spd::throwJavaException(
						"AssertionError",
						"WandOfCorruption::debuffEnemy: %s has no factory "
						"but a nonzero weight",
						entry.name);
				}
				if (enemy.isImmune(*probe)) {
					weight = 0.0f;
				}
			}
		}
		weights.emplace_back(static_cast<int32_t>(i), weight);
	}

	const int32_t* const chosen =
		com::watabou::utils::Random::chances(weights);

	if (chosen != nullptr) {
		const DebuffEntry& entry = category[static_cast<size_t>(*chosen)];
		if (entry.apply == nullptr) {
			spd::throwJavaException(
				"AssertionError",
				"WandOfCorruption::debuffEnemy: %s has no applier but a "
				"nonzero weight",
				entry.name);
		}
		// Java: Buff.append(enemy, debuffCls, 6 + buffedLvl()*3).
		entry.apply(enemy, static_cast<float>(6 + buffedLvl() * 3));
	} else {
		// If no debuff can be applied (all are present), go up one tier.
		if (&category == &minorDebuffs()) {
			debuffEnemy(enemy, majorDebuffs());
		} else if (&category == &majorDebuffs()) {
			corruptEnemy(enemy);
		}
	}
}

// Java (:222-236).
void WandOfCorruption::corruptEnemy(actors::mobs::Mob& enemy) {
	// Cannot re-corrupt or doom an enemy, so give them a major debuff instead.
	if (enemy.buff(kCorruption) != nullptr || enemy.buff(kDoom) != nullptr) {
		utils::GLog::w(messages::Messages::get(
			WandOfCorruption::staticMessageClass(), "already_corrupted"));
		return;
	}

	const spd::Ref<Buff> probe = spd::makeRef<actors::buffs::Corruption>();
	if (!enemy.isImmune(*probe)) {
		actors::buffs::Corruption::corruptionHeal(enemy);

		// Java: AllyBuff.affectAndLoot(enemy, curUser, Corruption.class).
		// AllyBuff::affectAndLoot is ported (:56-83): it applies the ally
		// buff and, if it attached to what was an enemy, grants the loot,
		// statistics, bestiary, AscensionChallenge, exp and MonkEnergy tail.
		if (curUser == nullptr) {
			// Java NPEs at Dungeon.hero inside AllyBuff.affectAndLoot.
			spd::throwJavaException(
				"NullPointerException",
				"WandOfCorruption::corruptEnemy: curUser is null (Java NPE'd "
				"at AllyBuff.affectAndLoot, WandOfCorruption.java:232)");
		}
		actors::buffs::AllyBuff::affectAndLoot(enemy, *curUser, kCorruption);
		// Linker anchor, not a call: see the thunks above.
		(void)kLinkCorruption;
	} else {
		Buff::affect<actors::buffs::Doom>(refOf(enemy), kDoom);
		// Linker anchor, not a call: see the thunks above.
		(void)kLinkDoom;
	}
}

// Java (:238-252).
void WandOfCorruption::onHit(actors::Char* attacker,
                             actors::Char* defender, int32_t damage) {
	(void)damage;
	if (attacker == nullptr || defender == nullptr) {
		// Java NPEs at buffedLvl/defender.buff; callers (MagesStaff) never
		// pass null.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfCorruption::onHit: %s is null (WandOfCorruption.java:240)",
			attacker == nullptr ? "attacker" : "defender");
	}

	const int32_t level = Math::max(0, buffedLvl());

	// lvl 0 - 16%, lvl 1 - 28.5%, lvl 2 - 37.5%.
	const float procChance = onHitProcChance(level, *attacker);
	if (com::watabou::utils::Random::Float() < procChance) {
		const float powerMulti = Math::max(1.0f, procChance);
		actors::buffs::Buff::prolong<actors::buffs::Amok>(
			refOf(*defender), kAmok,
			static_cast<float>(
				Math::round(static_cast<float>(4 + level * 2) * powerMulti)));
		// Linker anchor, not a call: see the thunks above.
		(void)kLinkAmok;
	}
}

// Java (:245): (level+1f)/(level+6f) * procChanceMultiplier(attacker).
float WandOfCorruption::onHitProcChance(int32_t level,
                                       actors::Char& attacker) {
	return static_cast<float>(level + 1) / static_cast<float>(level + 6) *
	       procChanceMultiplier(attacker);
}

// Java (:254-257). Java computes 3f + level/3f in float, then hands the
// widened value to decimalFormat.
spd::String WandOfCorruption::upgradeStat1(int32_t level) {
	return messages::Messages::decimalFormat(
		"#.##", static_cast<double>(3.0f +
		                            static_cast<float>(level) / 3.0f));
}

// Java (:259-262).
spd::String WandOfCorruption::upgradeStat2(int32_t level) {
	return spd::String(std::to_string(6 + 3 * level));
}

// Java (:264-272).
void WandOfCorruption::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	fxBolt(effects::MagicMissile::SHADOW, bolt, callback, Assets::Sounds::ZAP);
}

// Java (:274-282).
void WandOfCorruption::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0);
	particle.am = 0.6f;
	particle.setLifespan(2.0f);
	particle.speed.set(0, 5);
	particle.setSize(0.5f, 2.0f);
	particle.shuffleXY(1.0f);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfCorruption::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfCorruption::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Wand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfCorruption::messageClass() const {
	return staticMessageClass();
}

bool WandOfCorruption::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Wand::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWandOfCorruption = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorruption",
	WandOfCorruption);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
