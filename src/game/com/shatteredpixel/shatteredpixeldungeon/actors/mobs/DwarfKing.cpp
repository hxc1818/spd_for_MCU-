// SPD-MCU -- port of ...actors.mobs.DwarfKing. DwarfKing.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DwarfKing.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LifeLink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KingsCrown.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

// ---------------------------------------------------------------------------
// Dotted Java class names (the -fno-rtti class identity).
// ---------------------------------------------------------------------------

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";
const char* const kDKGhoul =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGhoul";
const char* const kDKMonk =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKMonk";
const char* const kDKWarlock =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKWarlock";
const char* const kDKGolem =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGolem";
const char* const kSummoning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$Summoning";
const char* const kKingDamager =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$KingDamager";
const char* const kDKBarrior =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKBarrior";

// The Metropolis minion bases, named for the `instanceof` checks in
// getSubjects().
const char* const kGhoul =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul";
const char* const kMonk =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk";
const char* const kWarlock =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock";
const char* const kGolem =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem";

// Dependencies referenced only by dotted name.
const char* const kSheep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep";
const char* const kDoom =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kDegrade =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";
const char* const kLifeLink =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
const char* const kViscosityDeferred =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	"Viscosity$DeferedDamage";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kWandOfLightning =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning";
const char* const kClericSpell =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.ClericSpell";
const char* const kRingOfForceForce =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce$Force";

// ---------------------------------------------------------------------------
// Save keys, Java's spelling verbatim (:121-126, :749-751).
// ---------------------------------------------------------------------------

const char* const PHASE = "phase";
const char* const SUMMONS_MADE = "summons_made";
const char* const SUMMON_CD = "summon_cd";
const char* const ABILITY_CD = "ability_cd";
const char* const LAST_ABILITY = "last_ability";

const char* const DELAY = "delay";
const char* const POS = "pos";
const char* const SUMMON = "summon";

// ---------------------------------------------------------------------------
// Static-archive linkage anchors (GrippingTrap.cpp's kLinkCripple pattern):
// LifeLink, Doom, Degrade, Sheep and WandOfLightning are only named here by
// dotted string / template, so without a real reference their .cpp.obj (and
// its SPD_REGISTER_CLASS initialiser) would be dropped from a static link.
// The lambdas are never invoked; the volatile read at each use site is what
// keeps the optimiser from discarding them.
// ---------------------------------------------------------------------------

spd::Ref<buffs::LifeLink> (*volatile const kLinkLifeLink)() = []() {
	return spd::makeRef<buffs::LifeLink>();
};

spd::Ref<buffs::Doom> (*volatile const kLinkDoom)() = []() {
	return spd::makeRef<buffs::Doom>();
};

spd::Ref<buffs::Degrade> (*volatile const kLinkDegrade)() = []() {
	return spd::makeRef<buffs::Degrade>();
};

spd::Ref<npcs::Sheep> (*volatile const kLinkSheep)() = []() {
	return spd::makeRef<npcs::Sheep>();
};

spd::Ref<items::wands::WandOfLightning> (*volatile const kLinkWandOfLightning)() =
	[]() { return spd::makeRef<items::wands::WandOfLightning>(); };

// ---------------------------------------------------------------------------
// The boss-arena seam. CityBossLevel is unported (see DwarfKing.h).
// ---------------------------------------------------------------------------

struct BossArena {
	int32_t throne = -1;
	std::vector<int32_t> pedestals;
};

BossArena& bossArena() {
	static BossArena arena;
	return arena;
}

int32_t thronePos() {
	return bossArena().throne;
}

// ---------------------------------------------------------------------------
// Shared helpers.
// ---------------------------------------------------------------------------

// Dungeon.level for direct dereferences. Java NPEs when it is null; the port
// refuses loudly instead of touching a null Ref (the Mob.cpp policy, but this
// helper is file-local: Mob::requireLevel is private and hidden here).
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes int[]/boolean[] fields directly, which AIOOBEs on a stale
// value. The port refuses loudly with the same Java exception.
void requireCell(const levels::Level& level, int32_t cell,
                 const char* method) {
	if (cell < 0 || cell >= level.length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the level (%d cells)", method, cell,
			level.length());
	}
}

// Java's `(DwarfKing) target` cast: a null target NPEs, a non-DwarfKing is a
// ClassCastException.
DwarfKing* asDwarfKing(Char* ch, const char* method) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: target is null", method);
	}
	if (std::strcmp(ch->javaClassName(), kName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"%s: \"%s\" is not a DwarfKing (Java's (DwarfKing) cast would "
			"throw)",
			method, ch->javaClassName());
	}
	return static_cast<DwarfKing*>(ch);
}

// The exact-class LockedFloor query is guaranteed by Char::buff(name): the
// stored buff's javaClassName() is this literal. The cast is the port's
// -fno-rtti stand-in for Java's (LockedFloor) check at the same site
// (Goo.cpp precedent).
buffs::LockedFloor* asLockedFloor(const spd::Ref<buffs::Buff>& buff) {
	return static_cast<buffs::LockedFloor*>(buff.get());
}

// The hero can only be damaged by a source that is not itself a Char; Java's
// `src == Dungeon.hero` compares the Object identity.
bool isHeroSource(const Char::DamageSource& src) {
	Char* const hero = Dungeon::heroChar();
	return hero != nullptr && src.character == hero;
}

// Java: summon == DKGolem.class -- a null summon matches nothing.
bool summonIs(const char* summon, const char* cls) {
	return summon != nullptr && std::strcmp(summon, cls) == 0;
}

// Java: Messages.get(Char.class, ...) -- the Char -> Actor -> Object chain.
const messages::MessageClass* charMessageClass() {
	static const messages::MessageClass kObject{"java.lang.Object", nullptr};
	static const messages::MessageClass kActor{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObject};
	static const messages::MessageClass kChar{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActor};
	return &kChar;
}

}  // namespace

// ---------------------------------------------------------------------------
// Construction and identity.
// ---------------------------------------------------------------------------

// Java's instance initializer (:82-91).
DwarfKing::DwarfKing() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.KingSprite";

	HP = HT =
		Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 450 : 300;
	EXP = 40;
	defenseSkill_ = 22;

	properties_.add(Char::Property::BOSS);
	properties_.add(Char::Property::UNDEAD);

	MIN_COOLDOWN = Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 8 : 10;
	MAX_COOLDOWN = Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 10 : 14;
}

const char* DwarfKing::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// Stats (:93-106).
// ---------------------------------------------------------------------------

// Java: @Override public int damageRoll() (:93-96)
int32_t DwarfKing::damageRoll() {
	return Random::NormalIntRange(15, 25);
}

// Java: @Override public int attackSkill( Char target ) (:98-101)
int32_t DwarfKing::attackSkill(Char* target) {
	(void)target;
	return 26;
}

// Java: @Override public int drRoll() (:103-106): super.drRoll() then the
// (0,10) draw. Mob does not override drRoll(), so super is Char's; the two
// calls are sequenced explicitly because C++ does not order `+` operands.
int32_t DwarfKing::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 10);
}

// ---------------------------------------------------------------------------
// The turn (:153-301).
// ---------------------------------------------------------------------------

// Java: @Override protected boolean act() (:153-301)
bool DwarfKing::act() {
	// Java: if (pos == CityBossLevel.throne) throwItems();
	// Without an installed arena the throne is absent (-1), so the branch is
	// never taken; CityBossLevel itself cannot exist in this build.
	if (pos == thronePos()) {
		throwItems();
	}

	if (phase == 1) {

		if (summonCooldown <= 0 &&
		    summonSubject(Dungeon::isChallenged(Challenges::STRONGER_BOSSES)
		                      ? 2
		                      : 3)) {
			summonsMade++;
			summonCooldown += static_cast<float>(
				Random::NormalIntRange(MIN_COOLDOWN, MAX_COOLDOWN));
		} else if (summonCooldown > 0) {
			summonCooldown--;
		}

		if (paralysed > 0) {
			spend(TICK);
			return true;
		}

		if (abilityCooldown <= 0) {

			if (lastAbility == NONE) {
				// 50/50 either ability
				lastAbility = Random::Int(2) == 0 ? LINK : TELE;
			} else if (lastAbility == LINK) {
				// more likely to use tele
				lastAbility = Random::Int(8) == 0 ? LINK : TELE;
			} else {
				// more likely to use link
				lastAbility = Random::Int(8) != 0 ? LINK : TELE;
			}

			if (lastAbility == LINK && lifeLinkSubject()) {
				abilityCooldown += static_cast<float>(
					Random::NormalIntRange(MIN_COOLDOWN, MAX_COOLDOWN));
				spend(TICK);
				return true;
			} else if (teleportSubject()) {
				lastAbility = TELE;
				abilityCooldown += static_cast<float>(
					Random::NormalIntRange(MIN_COOLDOWN, MAX_COOLDOWN));
				spend(TICK);
				return true;
			}

		} else {
			abilityCooldown--;
		}

	} else if (phase == 2) {

		if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
			// challenge logic
			if (summonsMade < 6) {
				if (summonsMade == 0) {
					// sprite.centerEmitter().start(Speck.SCREAM) and the
					// challenge sound are VFX/audio; the yell is GLog.
				}
				summonSubject(3, kDKGhoul);
				summonSubject(3, kDKGhoul);
				spend(3 * TICK);
				summonsMade += 2;
				return true;
			} else if (shielding() <= 300 && summonsMade < 12) {
				if (summonsMade == 6) {
					// VFX/audio/yell as above.
				}
				summonSubject(3, kDKGhoul);
				summonSubject(3, kDKGhoul);
				if (summonsMade == 6) {
					summonSubject(3, kDKMonk);
				} else {
					summonSubject(3, kDKWarlock);
				}
				summonsMade += 3;
				spend(3 * TICK);
				return true;
			} else if (shielding() <= 150 && summonsMade < 18) {
				if (summonsMade == 12) {
					// VFX/audio/yell as above.
					summonSubject(3, kDKWarlock);
					summonSubject(3, kDKMonk);
					summonSubject(3, kDKGhoul);
					summonSubject(3, kDKGhoul);
					summonsMade += 4;
					spend(3 * TICK);
				} else {
					summonSubject(3, kDKGolem);
					summonSubject(3, kDKGolem);
					summonsMade += 2;
					spend(TICK);
				}
				return true;
			} else {
				spend(TICK);
				return true;
			}
		} else {
			// non-challenge logic
			if (summonsMade < 4) {
				if (summonsMade == 0) {
					// VFX/audio/yell: unported presentation only.
				}
				summonSubject(3, kDKGhoul);
				spend(3 * TICK);
				summonsMade++;
				return true;
			} else if (shielding() <= 200 && summonsMade < 8) {
				if (summonsMade == 4) {
					// VFX/audio/yell: unported presentation only.
				}
				if (summonsMade == 7) {
					summonSubject(
						3, Random::Int(2) == 0 ? kDKMonk : kDKWarlock);
				} else {
					summonSubject(3, kDKGhoul);
				}
				summonsMade++;
				spend(TICK);
				return true;
			} else if (shielding() <= 100 && summonsMade < 12) {
				// VFX/audio/yell: unported presentation only.
				summonSubject(4, kDKWarlock);
				summonSubject(4, kDKMonk);
				summonSubject(4, kDKGhoul);
				summonSubject(4, kDKGhoul);
				summonsMade = 12;
				spend(TICK);
				return true;
			} else {
				spend(TICK);
				return true;
			}
		}
	} else if (phase == 3 && buffs(kSummoning).size() < 4) {
		if (summonSubject(Dungeon::isChallenged(Challenges::STRONGER_BOSSES)
		                      ? 2
		                      : 3)) {
			summonsMade++;
		}
	}

	return Mob::act();
}

// ---------------------------------------------------------------------------
// Summoning (:303-345).
// ---------------------------------------------------------------------------

// Java: private boolean summonSubject( int delay ) (:303-325)
bool DwarfKing::summonSubject(int delay) {
	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		// every 3rd summon is always a monk or warlock, otherwise ghoul
		// except every 9th summon, which is a golem!
		if (summonsMade % 3 == 2) {
			if (summonsMade % 9 == 8) {
				return summonSubject(delay, kDKGolem);
			}
			return summonSubject(
				delay, Random::Int(2) == 0 ? kDKMonk : kDKWarlock);
		}
		return summonSubject(delay, kDKGhoul);
	}

	// every 4th summon is always a monk or warlock, otherwise ghoul
	if (summonsMade % 4 == 3) {
		return summonSubject(delay,
		                     Random::Int(2) == 0 ? kDKMonk : kDKWarlock);
	}
	return summonSubject(delay, kDKGhoul);
}

// Java: private boolean summonSubject( int delay, Class<?extends Mob> type )
// (:327-335). The arena position comes from the CityBossLevel seam.
bool DwarfKing::summonSubject(int delay, const char* type) {
	const spd::Ref<Summoning> s = spd::makeRef<Summoning>();
	s->pos = summoningPos();
	if (s->pos == -1) return false;
	s->summon = type;
	s->delay = delay;
	s->attachTo(*this);
	return true;
}

// CityBossLevel.getSummoningPos() (:232-254) over the installed arena: a
// random pedestal with no inbound Summoning, or -1.
int32_t DwarfKing::summoningPos() {
	std::vector<int32_t> positions;
	for (const int32_t pedestal : bossArena().pedestals) {
		bool clear = true;
		for (const spd::Ref<buffs::Buff>& b : buffs(kSummoning)) {
			const Summoning* const s = static_cast<Summoning*>(b.get());
			if (s->getPos() == pedestal) {
				clear = false;
				break;
			}
		}
		if (clear) {
			positions.push_back(pedestal);
		}
	}
	if (positions.empty()) {
		return -1;
	}
	return *Random::element(positions);
}

// Java: private HashSet<Mob> getSubjects() (:337-345)
spd::ArrayList<spd::Ref<Mob>> DwarfKing::getSubjects() {
	spd::ArrayList<spd::Ref<Mob>> subjects;
	levels::Level& level = levelOrThrow("DwarfKing::getSubjects()");
	for (const spd::Ref<Mob>& m : level.mobs) {
		if (m->alignment != alignment) continue;
		const char* const n = m->javaClassName();
		// `m instanceof Ghoul || Monk || Warlock || Golem`. -fno-rtti compares
		// the exact runtime names; the four DK subclasses are the only
		// subclasses that can appear in this encounter. Other subclasses
		// (Senior, VaultGhoul, ...) are not part of the DK fight.
		const bool isSubject = std::strcmp(n, kGhoul) == 0 ||
		                       std::strcmp(n, kMonk) == 0 ||
		                       std::strcmp(n, kWarlock) == 0 ||
		                       std::strcmp(n, kGolem) == 0 ||
		                       std::strcmp(n, kDKGhoul) == 0 ||
		                       std::strcmp(n, kDKMonk) == 0 ||
		                       std::strcmp(n, kDKWarlock) == 0 ||
		                       std::strcmp(n, kDKGolem) == 0;
		if (isSubject) {
			subjects.add(m);
		}
	}
	return subjects;
}

// Java: private boolean lifeLinkSubject() (:347-372)
bool DwarfKing::lifeLinkSubject() {
	spd::Ref<Mob> furthest;
	levels::Level& level = levelOrThrow("DwarfKing::lifeLinkSubject()");

	for (const spd::Ref<Mob>& m : getSubjects()) {
		bool alreadyLinked = false;
		for (const spd::Ref<buffs::Buff>& l : m->buffs(kLifeLink)) {
			const buffs::LifeLink* const link =
				static_cast<buffs::LifeLink*>(l.get());
			if (link->object == id()) alreadyLinked = true;
		}
		if (!alreadyLinked) {
			if (furthest == nullptr ||
			    level.distance(pos, furthest->pos) <
			        level.distance(pos, m->pos)) {
				furthest = m;
			}
		}
	}

	if (furthest != nullptr) {
		buffs::Buff::append<buffs::LifeLink>(furthest, kLifeLink, 100.0f)
			->object = id();
		buffs::Buff::append<buffs::LifeLink>(selfRef(), kLifeLink, 100.0f)
			->object = furthest->id();
		// yell("lifelink_...") is GLog (unported UI).
		// Beam.HealthRay and Sample.INSTANCE.play are VFX/audio.
		// Linker anchor, not a call: see kLinkLifeLink.
		(void)kLinkLifeLink;
		return true;
	}
	return false;
}

// Java: private boolean teleportSubject() (:374-430)
bool DwarfKing::teleportSubject() {
	if (enemy == nullptr) return false;

	levels::Level& level = levelOrThrow("DwarfKing::teleportSubject()");

	Mob* furthest = nullptr;
	for (const spd::Ref<Mob>& m : getSubjects()) {
		if (furthest == nullptr || level.distance(pos, furthest->pos) <
		                               level.distance(pos, m->pos)) {
			furthest = m.get();
		}
	}

	if (furthest != nullptr) {

		float bestDist = 0.0f;
		int32_t bestPos = pos;

		mechanics::Ballistica trajectory(
			enemy->pos, pos, mechanics::Ballistica::STOP_TARGET);
		// Java: trajectory.path.get(trajectory.dist+1) -- unchecked, so an
		// out-of-range index is Java's AIOOBE.
		const int32_t index = trajectory.dist + 1;
		if (index < 0 || index >= trajectory.path.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"DwarfKing::teleportSubject(): Ballistica path index %d, "
				"size %d (DwarfKing.java:391)",
				index, trajectory.path.size());
		}
		const int32_t targetCell = trajectory.path.get(index);
		// if the position opposite the direction of the hero is open, go there
		if (Actor::findChar(targetCell) == nullptr &&
		    !level.solid[static_cast<size_t>(targetCell)]) {
			bestPos = targetCell;

		// Otherwise go to the neighbour cell that's open and is furthest
		} else {
			bestDist = level.trueDistance(pos, enemy->pos);

			for (const int32_t i : PathFinder::NEIGHBOURS8) {
				const int32_t cell = pos + i;
				requireCell(level, cell, "DwarfKing::teleportSubject()");
				if (Actor::findChar(cell) == nullptr &&
				    !level.solid[static_cast<size_t>(cell)] &&
				    level.trueDistance(cell, enemy->pos) > bestDist) {
					bestPos = cell;
					bestDist = level.trueDistance(cell, enemy->pos);
				}
			}
		}

		// Java: Actor.add(new Pushing(this, pos, bestPos)); pos = bestPos;
		// Pushing is a sprite animation; the position change is the gameplay
		// state (Pushing itself never changes pos).
		pos = bestPos;

		// find closest cell that's adjacent to enemy, place subject there
		bestDist = level.trueDistance(enemy->pos, pos);
		bestPos = enemy->pos;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			const int32_t cell = enemy->pos + i;
			requireCell(level, cell, "DwarfKing::teleportSubject()");
			if (Actor::findChar(cell) == nullptr &&
			    !level.solid[static_cast<size_t>(cell)] &&
			    level.trueDistance(cell, pos) < bestDist) {
				bestPos = cell;
				bestDist = level.trueDistance(cell, pos);
			}
		}

		if (bestPos != enemy->pos) {
			items::scrolls::ScrollOfTeleportation::appear(*furthest, bestPos);
		}
		// yell("teleport_...") is GLog (unported UI).
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// Presentation and effectiveness (:432-602).
// ---------------------------------------------------------------------------

// Java: @Override public void notice() (:432-444). C++ shadow of Mob's
// non-virtual notice().
void DwarfKing::notice() {
	Mob::notice();
	if (!ui::BossHealthBar::isAssigned()) {
		if (!weak_from_this().expired()) {
			ui::BossHealthBar::assignBoss(selfRef());
		}
	}
}

// Java: @Override public boolean isInvulnerable(Class effect) (:446-453)
bool DwarfKing::isInvulnerable(const char* effect) {
	if (effect != nullptr && std::strcmp(effect, kKingDamager) == 0) {
		return false;
	}
	return phase == 2 || Mob::isInvulnerable(effect);
}

// Java: @Override public boolean isImmune(Class effect) (:595-602).
// The Buff overload is the one Char::damage asks for Doom's amplification.
bool DwarfKing::isImmune(const buffs::Buff& effect) const {
	// immune to damage amplification from doomed in 2nd phase or later, but
	// it can still be applied
	if (phase > 1 && std::strcmp(effect.javaClassName(), kDoom) == 0 &&
	    buff(kDoom) != nullptr) {
		// Linker anchor, not a call: see kLinkDoom.
		(void)kLinkDoom;
		return true;
	}
	return Char::isImmune(effect);
}

// The DamageSource form is the same query for damage()'s src token.
bool DwarfKing::isImmune(const Char::DamageSource& effect) const {
	// immune to damage amplification from doomed in 2nd phase or later, but
	// it can still be applied
	if (phase > 1 && std::strcmp(effect.className, kDoom) == 0 &&
	    buff(kDoom) != nullptr) {
		// Linker anchor, not a call: see kLinkDoom.
		(void)kLinkDoom;
		return true;
	}
	return Char::isImmune(effect);
}

// Java: @Override public void damage(int dmg, Object src) (:455-540)
void DwarfKing::damage(int32_t dmg, const Char::DamageSource& src) {
	// The boss-challenge badge bookkeeping. Java compares src to Dungeon.hero,
	// tests Wand/ClericSpell instance-of and asks RingOfForce whether the hero
	// is fighting unarmed.
	if (isHeroSource(src)) {
		Char* const hero = Dungeon::heroChar();
		// Java: !RingOfForce.fightingUnarmed(hero) ||
		//       hero.buff(RingOfForce.Force.class) != null.
		// RingOfForce is unported. This build has no weapons, so
		// fightingUnarmed() would be true; only the Force buff half is
		// representable, and it can only come from a test double.
		if (hero->buff(kRingOfForceForce) != nullptr) {
			Statistics::qualifiedForBossChallengeBadge = false;
		}
		// Corrosion, corruption and regrowth do no direct damage (custom
		// logic); Transfusion needs none; Lightning has custom logic below.
	} else if (src.isInstanceOf(kWand) &&
	           !src.isInstanceOf(kWandOfLightning)) {
		// Linker anchor, not a call: see kLinkWandOfLightning.
		(void)kLinkWandOfLightning;
		Statistics::qualifiedForBossChallengeBadge = false;
		// Only damage-dealing spells from the Cleric.
	} else if (src.isInstanceOf(kClericSpell)) {
		Statistics::qualifiedForBossChallengeBadge = false;
	}

	if (isInvulnerable(src.className)) {
		Mob::damage(dmg, src);
		return;
	}
	// Java: else if (phase == 3 && !(src instanceof Viscosity.DeferedDamage))
	// defers the damage through Viscosity.DeferedDamage. Viscosity is unported,
	// so the port applies the damage directly below instead (a documented
	// divergence); the deferred-damage class is still recognised so a future
	// port's source does not double-defer.
	const bool deferredSource = src.isInstanceOf(kViscosityDeferred);
	(void)deferredSource;

	const int32_t preHP = HP;
	Mob::damage(dmg, src);

	// Java: LockedFloor lock = Dungeon.hero.buff(LockedFloor.class); ...
	// A hero-owned buff query: with no hero Java has nothing to query.
	if (Char* const hero = Dungeon::heroChar()) {
		if (const spd::Ref<buffs::Buff> lock = hero->buff(kLockedFloor)) {
			if (!isImmune(src) && !isInvulnerable(src.className)) {
				if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
					asLockedFloor(lock)->addTime(
						static_cast<float>(dmg) / 5.0f);
				} else {
					asLockedFloor(lock)->addTime(
						static_cast<float>(dmg) / 3.0f);
				}
			}
		}
	}

	if (phase == 1) {
		const int32_t dmgTaken = preHP - HP;
		abilityCooldown -= static_cast<float>(dmgTaken) / 8.0f;
		summonCooldown -= static_cast<float>(dmgTaken) / 8.0f;
		if (HP <= (Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 100
		                                                              : 50)) {
			HP = Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 100 : 50;
			// sprite.showStatus(POSITIVE, "invulnerable") is VFX.
			const int32_t throne = thronePos();
			if (throne >= 0) {
				items::scrolls::ScrollOfTeleportation::appear(*this, throne);
			}
			// Without an arena there is no throne to jump to; the phase
			// still changes (documented in DwarfKing.h).
			properties_.add(Char::Property::IMMOVABLE);
			phase = 2;
			summonsMade = 0;
			// sprite.idle() is VFX.
			buffs::Buff::affect<DKBarrior>(selfRef(), kDKBarrior)
				->setShield(HT);
			for (const spd::Ref<buffs::Buff>& s : buffs(kSummoning)) {
				s->detach();
			}
			// Bestiary.skipCountingEncounters = true is unported journal state.
			for (const spd::Ref<Mob>& m : getSubjects()) {
				m->die();
			}
			for (const spd::Ref<buffs::Buff>& b : buffs()) {
				if (b->isInstanceOf(kLifeLink)) {
					b->detach();
				}
			}
		}
	} else if (phase == 2 && shielding() == 0) {
		properties_.remove(Char::Property::IMMOVABLE);
		phase = 3;
		summonsMade = 1;  // monk/warlock on 3rd summon
		ui::BossHealthBar::bleed(true);
		// The scream emitter, Sample, yell, BossHealthBar.bleed(true) and the
		// music fade/play are VFX/audio/UI.
	} else if (phase == 3 && preHP > 20 && HP < 20 && isAlive()) {
		yell(messages::Messages::get(messageClass(), "losing"));
	}
}

// Java: @Override public boolean isAlive() (:542-545)
bool DwarfKing::isAlive() const {
	return Mob::isAlive() || phase != 3;
}

// Java: @Override public void die(Object cause) (:547-593). The cause is gone
// with Char's (Char.h).
void DwarfKing::die() {
	scenes::GameScene::bossSlain();

	Mob::die();

	levels::Level& level = levelOrThrow("DwarfKing::die()");

	// Java (:554-560): dump the heap under the throne one row below, then
	// destroy it. CityBossLevel.throne is the installed arena's throne; with
	// no arena installed (-1) the read is simply absent (DwarfKing.h's seam).
	const int32_t throne = bossArena().throne;
	if (throne >= 0) {
		const spd::Ref<items::Heap> h = level.heaps.get(throne);
		if (h != nullptr) {
			// Copy first: Heap::destroy() clears the list after the drops.
			const std::vector<spd::Ref<items::Item>> moved(
				h->items.begin(), h->items.end());
			for (const spd::Ref<items::Item>& i : moved) {
				level.drop(i, throne + level.width());
			}
			h->destroy();
		}
	}

	// Java (:562-566):
	//   if (pos == CityBossLevel.throne)
	//       Dungeon.level.drop(new KingsCrown(), pos + width()).sprite.drop(pos);
	//   else
	//       Dungeon.level.drop(new KingsCrown(), pos).sprite.drop();
	if (pos == throne) {
		const spd::Ref<items::Heap> heap =
			level.drop(spd::makeRef<items::KingsCrown>(),
			           pos + level.width());
		if (heap != nullptr && heap->sprite != nullptr) {
			heap->sprite->drop(pos);
		}
	} else {
		const spd::Ref<items::Heap> heap =
			level.drop(spd::makeRef<items::KingsCrown>(), pos);
		if (heap != nullptr && heap->sprite != nullptr) {
			heap->sprite->drop();
		}
	}

	// Java: Statistics.bossScores[3] += 4000; -- after the unported Badges.
	if (Statistics::bossScores.size() <= 3) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"DwarfKing::die(): bossScores length %d",
			static_cast<int>(Statistics::bossScores.size()));
	}
	Statistics::bossScores[3] += 4000;

	level.unseal();

	for (const spd::Ref<Mob>& m : getSubjects()) {
		m->die();
	}

	// Java: LloydsBeacon beacon = hero.belongings.getItem(...); upgrade().
	// LloydsBeacon is unported.
	// cleanses degrade that may have been applied by a DK warlock
	if (Char* const hero = Dungeon::heroChar()) {
		if (const spd::Ref<buffs::Buff> degrade = hero->buff(kDegrade)) {
			// Linker anchor, not a call: see kLinkDegrade.
			(void)kLinkDegrade;
			degrade->detach();
		}
	}

	if (Dungeon::hero != nullptr) {
		Badges::validateBossSlain();
		if (Statistics::qualifiedForBossChallengeBadge) {
			Badges::validateBossChallengeCompleted();
		}
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:128-136)
void DwarfKing::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(PHASE, phase);
	bundle.putInt(SUMMONS_MADE, summonsMade);
	bundle.putFloat(SUMMON_CD, summonCooldown);
	bundle.putFloat(ABILITY_CD, abilityCooldown);
	bundle.putInt(LAST_ABILITY, lastAbility);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:138-151)
void DwarfKing::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	phase = bundle.getInt(PHASE);
	summonsMade = bundle.getInt(SUMMONS_MADE);
	summonCooldown = bundle.getFloat(SUMMON_CD);
	abilityCooldown = bundle.getFloat(ABILITY_CD);
	lastAbility = bundle.getInt(LAST_ABILITY);

	if (phase == 2) properties_.add(Char::Property::IMMOVABLE);

	if (!weak_from_this().expired()) {
		ui::BossHealthBar::assignBoss(selfRef());
	}
	if (phase == 3) {
		ui::BossHealthBar::bleed(true);
	}
}

// ---------------------------------------------------------------------------
// Char hooks.
// ---------------------------------------------------------------------------

// Java: Char.throwItems() (:211-226). DwarfKing stands on the throne while
// immovable; the fully ported Char implementation throws the heap's top item
// to a neighbour.
void DwarfKing::throwItems() {
	Char::throwItems();
}

// ---------------------------------------------------------------------------
// Ownership helper.
// ---------------------------------------------------------------------------

spd::Ref<DwarfKing> DwarfKing::selfRef() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"DwarfKing::selfRef(): this DwarfKing has no shared owner; "
			"construct it with spd::makeRef or the class registry");
	}
	return std::static_pointer_cast<DwarfKing>(shared_from_this());
}

// ---------------------------------------------------------------------------
// The arena seam.
// ---------------------------------------------------------------------------

void DwarfKing::setBossArenaForTest(
	int32_t throne, const std::vector<int32_t>& pedestals) {
	bossArena().throne = throne;
	bossArena().pedestals = pedestals;
}

void DwarfKing::clearBossArenaForTest() {
	bossArena() = BossArena();
}

// ===========================================================================
// The minion classes (:604-644).
// ===========================================================================

// Java: public static class DKGhoul extends Ghoul (:604-615)
DwarfKing::DKGhoul::DKGhoul() {
	properties_.add(Char::Property::BOSS_MINION);
	state = HUNTING;
}

const char* DwarfKing::DKGhoul::javaClassName() const {
	return kDKGhoul;
}

bool DwarfKing::DKGhoul::act() {
	partnerID = -2;  // no partners
	return Ghoul::act();
}

void DwarfKing::DKGhoul::die() {
	// Java inherits Ghoul.die(), which searches for another Ghoul to host a
	// life-link. The Ghoul port still refuses the DKGhoul name as an
	// unported subclass (pinned by tests/mobs/test_ghoul.cpp), so the
	// inherited body would abort whenever another minion is on the level.
	// This runs Mob's death directly, which is exactly Java's no-host
	// branch; the downed/revive path is the documented divergence until
	// Ghoul learns the real subclass.
	Mob::die();
}

// Java: public static class DKMonk extends Monk (:617-622)
DwarfKing::DKMonk::DKMonk() {
	properties_.add(Char::Property::BOSS_MINION);
	state = HUNTING;
}

const char* DwarfKing::DKMonk::javaClassName() const {
	return kDKMonk;
}

// Java: public static class DKWarlock extends Warlock (:624-637)
DwarfKing::DKWarlock::DKWarlock() {
	properties_.add(Char::Property::BOSS_MINION);
	state = HUNTING;
}

const char* DwarfKing::DKWarlock::javaClassName() const {
	return kDKWarlock;
}

void DwarfKing::DKWarlock::zap() {
	// Java compares the enemy to Dungeon.hero by identity; with both null the
	// comparison is also true in Java, but a real game always has a hero.
	if (enemy == Dungeon::heroChar()) {
		if (Statistics::bossScores.size() <= 3) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"DwarfKing.DKWarlock::zap(): bossScores length %d",
				static_cast<int>(Statistics::bossScores.size()));
		}
		Statistics::bossScores[3] -= 400;
	}
	Warlock::zap();
}

// Java: public static class DKGolem extends Golem (:639-644)
DwarfKing::DKGolem::DKGolem() {
	properties_.add(Char::Property::BOSS_MINION);
	state = HUNTING;
}

const char* DwarfKing::DKGolem::javaClassName() const {
	return kDKGolem;
}

// ===========================================================================
// Summoning (:646-768).
// ===========================================================================

DwarfKing::Summoning::Summoning() = default;

int32_t DwarfKing::Summoning::getPos() const {
	return pos;
}

// Java: @Override public boolean act() (:658-727)
bool DwarfKing::Summoning::act() {
	delay--;

	if (delay <= 0) {

		// Java (:664-676): a particle burst and a sound per summon type, then
		// particles = null. `particles` is only non-null after fx() ran on a
		// real sprite; headless it is null (Java would NPE) and the VFX/audio
		// block is skipped.
		if (particles != nullptr) {
			if (summonIs(summon, kDKGolem)) {
				particles->burst(
					effects::particles::SparkParticle::FACTORY, 10);
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::CHARGEUP);
			} else if (summonIs(summon, kDKWarlock)) {
				particles->burst(
					effects::particles::ShadowParticle::CURSE, 10);
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::CURSED);
			} else if (summonIs(summon, kDKMonk)) {
				particles->burst(
					effects::particles::ElmoParticle::FACTORY, 10);
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::BURNING);
			} else {
				particles->burst(
					effects::Speck::factory(effects::Speck::BONE), 10);
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::BONES);
			}
			particles = nullptr;
		}

		levels::Level& level =
			levelOrThrow("DwarfKing.Summoning::act()");

		if (Actor::findChar(pos) != nullptr) {
			std::vector<int32_t> candidates;
			for (const int32_t i : PathFinder::NEIGHBOURS8) {
				const int32_t cell = pos + i;
				requireCell(level, cell, "DwarfKing.Summoning::act()");
				if (level.passable[static_cast<size_t>(cell)] &&
				    Actor::findChar(cell) == nullptr) {
					candidates.push_back(cell);
				}
			}
			if (!candidates.empty()) {
				pos = *Random::element(candidates);
			}
		}

		// kill sheep that are right on top of the spawner instead of failing
		// to spawn
		Char* occupant = Actor::findChar(pos);
		if (occupant != nullptr &&
		    std::strcmp(occupant->javaClassName(), kSheep) == 0) {
			// Linker anchor, not a call: see kLinkSheep.
			(void)kLinkSheep;
			occupant->die();
			occupant = Actor::findChar(pos);
		}

		if (occupant == nullptr) {
			spd::Bundlable* const raw = spd::newInstance(summon);
			if (raw == nullptr) {
				spd::throwJavaException(
					"ClassNotFoundException",
					"DwarfKing.Summoning::act(): no C++ class is registered "
					"for the summon \"%s\" (Java's Reflection.newInstance "
					"returned null and then NPE'd on m.pos)",
					summon == nullptr ? "null" : summon);
			}
			// Java's blind cast: the summon name is one of this file's own
			// minion classes, all of which are Mobs.
			const spd::Ref<Mob> m(static_cast<Mob*>(raw));
			m->pos = pos;
			m->maxLvl = -2;
			// Java: GameScene.add(m). Keep the headless fallback identical when
			// no GameScene is live so unit tests run without deferred scheduling.
			if (scenes::GameScene::scene != nullptr) {
				scenes::GameScene::add(m);
			} else {
				level.mobs.add(m);
				Actor::add(m);
			}
			level.occupyCell(*m);
			m->state = m->HUNTING;
			if (asDwarfKing(target, "DwarfKing.Summoning::act()")->phase ==
			    2) {
				buffs::Buff::affect<KingDamager>(m, kKingDamager);
			}
		} else {
			Char* const ch = occupant;
			ch->damage(Random::NormalIntRange(20, 40), *this);
			DwarfKing* const king =
				asDwarfKing(target, "DwarfKing.Summoning::act()");
			if (king->phase == 2) {
				const int32_t amount =
					king->HT / (Dungeon::isChallenged(
					                Challenges::STRONGER_BOSSES)
					                ? 18
					                : 12);
				const spd::Ref<KingDamager> source =
					spd::makeRef<KingDamager>();
				king->damage(amount, *source);
			}
			if (!ch->isAlive() && ch == Dungeon::heroChar()) {
				// Java: Dungeon.fail(DwarfKing.class);
				// GLog.n( Messages.capitalize(Messages.get(Char.class,
				//     "kill", Messages.get(DwarfKing.class, "name"))));
				Dungeon::fail(spd::findClass(kName));
				utils::GLog::n(messages::Messages::capitalize(
					messages::Messages::get(
						charMessageClass(), "kill",
						messages::Messages::get(king->messageClass(),
						                        "name"))));
			}
		}

		detach();
	}

	spend(TICK);
	return true;
}

// Java: @Override public void fx(boolean on) (:729-747)
void DwarfKing::Summoning::fx(bool on) {
	if (on && (particles == nullptr || particles->parent == nullptr)) {
		particles = effects::CellEmitter::get(pos);
		// No live scene: CellEmitter::get returns null (Java would have one).
		if (particles == nullptr) {
			return;
		}

		if (summonIs(summon, kDKGolem)) {
			particles->pour(
				effects::particles::SparkParticle::STATIC, 0.05f);
		} else if (summonIs(summon, kDKWarlock)) {
			particles->pour(effects::particles::ShadowParticle::UP, 0.1f);
		} else if (summonIs(summon, kDKMonk)) {
			particles->pour(effects::particles::ElmoParticle::FACTORY,
			                0.1f);
		} else {
			particles->pour(
				effects::Speck::factory(effects::Speck::RATTLE), 0.1f);
		}

	} else if (!on && particles != nullptr) {
		particles->on = false;
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:753-759)
void DwarfKing::Summoning::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(DELAY, delay);
	bundle.putInt(POS, pos);
	// Java: bundle.put(SUMMON, summon) -- a Class serialises as
	// "class fully.qualified.Name". A null summon writes nothing, exactly
	// like Java's put(key, null).
	bundle.putClass(SUMMON, spd::findClass(summon));
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:761-767)
void DwarfKing::Summoning::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	delay = bundle.getInt(DELAY);
	pos = bundle.getInt(POS);
	const spd::Class* const cls = bundle.getClass(SUMMON);
	summon = cls == nullptr ? nullptr : cls->name;
}

const char* DwarfKing::Summoning::javaClassName() const {
	return kSummoning;
}

bool DwarfKing::Summoning::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSummoning) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DwarfKing::Summoning::messageClass() const {
	static const messages::MessageClass kChain{kSummoning,
	                                            Buff::messageClass()};
	return &kChain;
}

// ===========================================================================
// KingDamager (:770-795).
// ===========================================================================

// Java's instance initializer (:772-774).
DwarfKing::KingDamager::KingDamager() {
	revivePersists = true;
}

// Java: @Override public boolean act() (:776-783)
bool DwarfKing::KingDamager::act() {
	if (target == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "DwarfKing.KingDamager::act(): target is null");
	}
	if (target->alignment != Char::Alignment::ENEMY) {
		detach();
	}
	spend(TICK);
	return true;
}

// Java: @Override public void detach() (:785-794)
void DwarfKing::KingDamager::detach() {
	Buff::detach();
	levels::Level& level =
		levelOrThrow("DwarfKing.KingDamager::detach()");
	// Java iterates Dungeon.level.mobs directly; a snapshot is the port's
	// safe equivalent (the king's damage may mutate the set on death).
	const spd::ArrayList<spd::Ref<Mob>> snapshot = level.mobs.toArray();
	for (const spd::Ref<Mob>& m : snapshot) {
		if (std::strcmp(m->javaClassName(), kName) == 0) {
			const int32_t damage =
				m->HT / (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)
				             ? 18
				             : 12);
			m->damage(damage, *this);
		}
	}
}

const char* DwarfKing::KingDamager::javaClassName() const {
	return kKingDamager;
}

bool DwarfKing::KingDamager::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kKingDamager) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DwarfKing::KingDamager::messageClass() const {
	static const messages::MessageClass kChain{kKingDamager,
	                                            Buff::messageClass()};
	return &kChain;
}

// ===========================================================================
// DKBarrior (:797-809).
// ===========================================================================

// Java: @Override public boolean act() (:799-803)
bool DwarfKing::DKBarrior::act() {
	// Java: incShield(). Barrier::incShield(int) hides ShieldBuff's no-arg
	// overload in C++, so qualify the base: its body calls the virtual
	// incShield(1), which dispatches to Barrier's override like Java.
	ShieldBuff::incShield();
	return Barrier::act();
}

// Java: @Override public int icon() (:805-808)
int32_t DwarfKing::DKBarrior::icon() {
	return ui::BuffIndicator::NONE;
}

const char* DwarfKing::DKBarrior::javaClassName() const {
	return kDKBarrior;
}

bool DwarfKing::DKBarrior::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDKBarrior) == 0 ||
	       Barrier::isInstanceOf(javaClassName);
}

const messages::MessageClass* DwarfKing::DKBarrior::messageClass() const {
	static const messages::MessageClass kChain{kDKBarrior,
	                                            Barrier::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registrations. The literals must be spelled here (not through kName):
// tools/gen_class_registry.py recognises registrations by their string
// literal and then drops the generated stub for the same name.
// ---------------------------------------------------------------------------

namespace {

const bool kKingRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing",
	DwarfKing);
const bool kDKGhoulRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGhoul",
	DwarfKing::DKGhoul);
const bool kDKMonkRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKMonk",
	DwarfKing::DKMonk);
const bool kDKWarlockRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKWarlock",
	DwarfKing::DKWarlock);
const bool kDKGolemRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGolem",
	DwarfKing::DKGolem);
const bool kSummoningRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$Summoning",
	DwarfKing::Summoning);
const bool kKingDamagerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$KingDamager",
	DwarfKing::KingDamager);
const bool kDKBarriorRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKBarrior",
	DwarfKing::DKBarrior);

}  // namespace

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
