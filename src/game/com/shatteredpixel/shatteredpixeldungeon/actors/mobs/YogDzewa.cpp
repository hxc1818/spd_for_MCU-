// SPD-MCU -- port of ...actors.mobs.YogDzewa. See YogDzewa.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/YogDzewa.h"

#include <cmath>
#include <cstddef>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bee.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PurpleParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

// ---------------------------------------------------------------------------
// Dotted JVM class names. -fno-rtti has no typeid/instanceof: a class test is
// the exact dotted name (Buff.h's rule), and for a base class with nested
// subclasses the prefix before '$'.
// ---------------------------------------------------------------------------
const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa";
const char* const kLarvaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$Larva";
const char* const kYogRipperName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogRipper";
const char* const kYogEyeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogEye";
const char* const kYogScorpioName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogScorpio";

// YogFist is delivered at integration by sw-w26-yog-fist; this TU references
// it only by name through the registry and the "YogFist" instanceof prefix.
const char* const kYogFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist";
const char* const kBurningFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$BurningFist";
const char* const kSoiledFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$SoiledFist";
const char* const kRottingFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$RottingFist";
const char* const kRustedFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$RustedFist";
const char* const kBrightFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$BrightFist";
const char* const kDarkFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$DarkFist";

const char* const kSheep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep";
const char* const kBee =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";
const char* const kLight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
// Java: ch.damage(..., new Eye.DeathGaze()) -- the nested marker class is only
// ever a damage-source identity, so its dotted name is the port's token
// (Eye.cpp does the same for its own deathGaze).
const char* const kDeathGaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye$DeathGaze";

// Messages chains: YogDzewa -> Mob -> Char -> Actor -> Object, and the shared
// Char -> Actor -> Object for the "kill" line (YogDzewa.java:237).
const messages::MessageClass kMsgObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kMsgActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kMsgObjectClass};
const messages::MessageClass kMsgCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kMsgActorClass};
const messages::MessageClass kMsgMobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob", &kMsgCharClass};
const messages::MessageClass kMsgYogClass{kName, &kMsgMobClass};

// ---------------------------------------------------------------------------
// Save keys (:587-596), verbatim.
// ---------------------------------------------------------------------------
const char* const PHASE = "phase";
const char* const ABILITY_CD = "ability_cd";
const char* const SUMMON_CD = "summon_cd";
const char* const FIST_SUMMONS = "fist_summons";
const char* const REGULAR_SUMMONS = "regular_summons";
const char* const CHALLENGE_SUMMONS = "challenges_summons";
const char* const TARGETED_CELLS = "targeted_cells";

// ---------------------------------------------------------------------------
// Linker anchors (the static-archive rule). Each class below is referenced
// here only by dotted string or by a static constexpr, so without an anchor a
// static library could drop its TU and its SPD_REGISTER_CLASS would never run
// -- exactly the ClassNotFoundException the registry lookup throws. The
// volatile read at the use site keeps the anchor alive at -O2.
// ---------------------------------------------------------------------------
spd::Ref<buffs::Light> (*volatile const kLinkLight)() = []() {
	return spd::makeRef<buffs::Light>();
};
spd::Ref<npcs::Sheep> (*volatile const kLinkSheep)() = []() {
	return spd::makeRef<npcs::Sheep>();
};
spd::Ref<Bee> (*volatile const kLinkBee)() = []() {
	return spd::makeRef<Bee>();
};
// YogFist has no header in this worktree (delivered at integration), so no
// anchor for it is possible here; the integration build links its TU with the
// rest of the Yog batch.

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through kName): tools/gen_class_registry
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa",
	YogDzewa);
const bool kRegisteredLarva = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$Larva",
	YogDzewa::Larva);
const bool kRegisteredRipper = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogRipper",
	YogDzewa::YogRipper);
const bool kRegisteredEye = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogEye",
	YogDzewa::YogEye);
const bool kRegisteredScorpio = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogScorpio",
	YogDzewa::YogScorpio);

// ---------------------------------------------------------------------------
// Helpers.
// ---------------------------------------------------------------------------

// Dungeon.level for the direct dereferences. Java throws NullPointerException;
// the port has no null Ref dereference.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Dungeon.hero as a Char, for the reads that only need Char state. Java NPEs
// when it is null; this refuses loudly instead.
Char* heroOrThrow(const char* where) {
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return hero;
}

// Java indexes a boolean[] unchecked and throws when the cell is out of range;
// the port's BoolArray is a std::vector, so reproduce Java's throw.
bool flagAt(const watabou::utils::BoolArray& a, int32_t cell,
            const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(a.size()));
	}
	return a[static_cast<std::size_t>(cell)] != 0;
}

// The -fno-rtti stand-in for `x instanceof C` where C has no subclasses.
bool isNamed(const Char* ch, const char* javaName) {
	return ch != nullptr && std::strcmp(ch->javaClassName(), javaName) == 0;
}

// The -fno-rtti stand-in for `x instanceof Base` where Base may have nested
// subclasses ("Base$Sub"): the name matches exactly or up to a '$'.
bool isInstanceOfNamed(const Char* ch, const char* javaName) {
	if (ch == nullptr) return false;
	const char* const n = ch->javaClassName();
	const std::size_t len = std::strlen(javaName);
	return std::strncmp(n, javaName, len) == 0 &&
	       (n[len] == '\0' || n[len] == '$');
}

// The four minion families aggro()/die() filter on (:511-514, :527).
bool isYogMinion(const Char* ch) {
	return isNamed(ch, kLarvaName) || isNamed(ch, kYogRipperName) ||
	       isNamed(ch, kYogEyeName) || isNamed(ch, kYogScorpioName);
}

// Java's exact-class LockedFloor query is guaranteed by Char::buff(name): the
// stored buff's javaClassName() is this literal (BrokenSeal/HolyTome
// precedent for the -fno-rtti cast).
buffs::LockedFloor* asLockedFloor(const spd::Ref<buffs::Buff>& buff) {
	return static_cast<buffs::LockedFloor*>(buff.get());
}

// Java's Reflection.newInstance over a dotted class name. An unregistered
// class refuses loudly instead of being silently skipped (Level/Scorpio's
// policy for registry construction).
spd::Ref<Mob> instantiateMob(const std::string& javaName, const char* where) {
	if (javaName.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: summon class is null (Java Reflection.newInstance(null))",
			where);
	}
	spd::Class* const cls = spd::findClass(javaName.c_str());
	if (cls == nullptr || cls->factory == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"%s: %s is not ported yet, so its Java constructor cannot be "
			"reproduced",
			where, javaName.c_str());
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: registry factory for %s returned null", where,
			javaName.c_str());
	}
	if (std::strcmp(raw->javaClassName(), javaName.c_str()) != 0) {
		spd::throwJavaException(
			"ClassCastException", "%s: registry entry %s constructed %s",
			where, javaName.c_str(), raw->javaClassName());
	}
	return spd::Ref<Mob>(static_cast<Mob*>(raw));
}

// The paired fist of a fist class (:97-105), or nullptr for an unknown one.
const char* pairedFist(const std::string& fist) {
	if (fist == kBurningFist) return kSoiledFist;
	if (fist == kSoiledFist) return kBurningFist;
	if (fist == kRottingFist) return kRustedFist;
	if (fist == kRustedFist) return kRottingFist;
	if (fist == kBrightFist) return kDarkFist;
	if (fist == kDarkFist) return kBrightFist;
	return nullptr;
}

// Java adds getPairedFist(...) directly; it is never null because every entry
// of fistSummons is one of the six names. The port keeps Java's null as an
// empty name, which instantiateMob() refuses exactly where Java's
// Reflection.newInstance(null) would NPE.
void addPairedFist(std::vector<std::string>& out, const std::string& fist) {
	const char* const paired = pairedFist(fist);
	out.push_back(paired == nullptr ? std::string() : std::string(paired));
}

// Java writes a Class[]: an array of bare class-name strings. Getting the
// entries from the registry reproduces that byte for byte; an unregistered
// class (YogFist before integration) still writes its name through a
// name-only Class entry, so the save format never depends on what is ported.
void putClassNames(spd::Bundle& bundle, const char* key,
                   const std::vector<std::string>& names) {
	std::vector<spd::Class> entries(names.size());
	std::vector<const spd::Class*> ptrs(names.size());
	for (std::size_t i = 0; i < names.size(); i++) {
		spd::Class* const registered = spd::findClass(names[i].c_str());
		if (registered != nullptr) {
			entries[i] = *registered;
		} else {
			entries[i].name = names[i].c_str();
			entries[i].factory = nullptr;
		}
		ptrs[i] = &entries[i];
	}
	bundle.putClassArray(key, ptrs.empty() ? nullptr : ptrs.data(),
	                     ptrs.size());
}

// Java reads getClassArray(), which resolves each name and yields null for an
// unknown class. The JSON is just an array of strings, so reading it as a
// string array preserves the name of a class that is not ported yet.
void readClassNames(spd::Bundle& bundle, const char* key,
                    std::vector<std::string>& out) {
	out.clear();
	for (const std::string& name : bundle.getStringArray(key)) {
		out.push_back(name);
	}
}

// Java's ArrayList.remove(0) on an empty list throws IndexOutOfBounds.
std::string removeFirst(std::vector<std::string>& list, const char* where) {
	if (list.empty()) {
		spd::throwJavaException(
			"IndexOutOfBoundsException",
			"%s: remove(0) from an empty summon list", where);
	}
	std::string first = list.front();
	list.erase(list.begin());
	return first;
}

// Dungeon.heroFOV[pos], bounds-checked (never named fovAt: Mob::fovAt is
// private and would hide it).
bool heroFovAt(const levels::Level& level, int32_t pos, const char* where) {
	return flagAt(level.heroFOV, pos, where);
}

}  // namespace

// ---------------------------------------------------------------------------
// YogDzewa.
// ---------------------------------------------------------------------------

// Java's instance initializers (:69-85 then the field blocks :109-151).
YogDzewa::YogDzewa() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.YogSprite";

	HP = HT = 1000;

	EXP = 50;

	// so that allies can attack it. States are never actually used.
	state = HUNTING;

	viewDistance = 12;

	properties_.add(Char::Property::BOSS);
	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::DEMONIC);
	properties_.add(Char::Property::STATIC);

	// fistSummons (:109-127): offset the seed slightly to avoid output
	// patterns.
	Random::pushGenerator(Dungeon::seedCurDepth() + 1);
	fistSummons.push_back(Random::Int(2) == 0 ? kBurningFist : kSoiledFist);
	fistSummons.push_back(Random::Int(2) == 0 ? kRottingFist : kRustedFist);
	fistSummons.push_back(Random::Int(2) == 0 ? kBrightFist : kDarkFist);
	Random::shuffle(fistSummons);
	// randomly place challenge summons so that two fists of a pair can never
	// spawn together
	if (Random::Int(2) == 0) {
		addPairedFist(challengeSummons, fistSummons[1]);
		addPairedFist(challengeSummons, fistSummons[2]);
		addPairedFist(challengeSummons, fistSummons[0]);
	} else {
		addPairedFist(challengeSummons, fistSummons[2]);
		addPairedFist(challengeSummons, fistSummons[0]);
		addPairedFist(challengeSummons, fistSummons[1]);
	}
	Random::popGenerator();

	// regularSummons (:129-151).
	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		for (int i = 0; i < 6; i++) {
			if (i >= 4) {
				regularSummons.push_back(kYogRipperName);
			} else if (i >= Statistics::spawnersAlive) {
				regularSummons.push_back(kLarvaName);
			} else {
				regularSummons.push_back(i % 2 == 0 ? kYogEyeName
				                                  : kYogScorpioName);
			}
		}
	} else {
		for (int i = 0; i < 4; i++) {
			if (i >= Statistics::spawnersAlive) {
				regularSummons.push_back(kLarvaName);
			} else {
				regularSummons.push_back(kYogRipperName);
			}
		}
	}
	Random::shuffle(regularSummons);
}

const char* YogDzewa::javaClassName() const {
	return kName;
}

// Java: @Override public int attackSkill( Char target ) (:156-158)
int32_t YogDzewa::attackSkill(Char* target) {
	(void)target;
	return Char::INFINITE_ACCURACY;
}

// Java: @Override protected boolean act() (:161-357)
bool YogDzewa::act() {
	levels::Level& level = levelOrThrow("YogDzewa::act()");

	// --- char logic (:163-166) ---------------------------------------------
	if (fieldOfView.size() != static_cast<std::size_t>(level.length())) {
		fieldOfView.assign(static_cast<std::size_t>(level.length()), 0);
	}
	level.updateFieldOfView(*this, fieldOfView);

	throwItems();

	// Java: sprite.hideAlert(); sprite.hideLost(); (:170-171)
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->hideAlert();
		static_cast<Char&>(*this).sprite->hideLost();
	}

	// --- mob logic (:174-176) ----------------------------------------------
	enemy = chooseEnemy();
	enemySeen = enemy != nullptr && enemy->isAlive() &&
	            flagAt(fieldOfView, enemy->pos, "YogDzewa::act(): fieldOfView") &&
	            enemy->invisible <= 0;

	// --- dormant boss (:179-186) ------------------------------------------
	if (phase == 0) {
		// Java: if (Dungeon.hero.viewDistance >=
		//           Dungeon.level.distance(pos, Dungeon.hero.pos))
		//           Dungeon.observe();
		// Hero-owned query: with no hero there is nothing to refresh, so the
		// headless policy takes Java's "hero has nothing" reading.
		if (Char* const hero = Dungeon::heroChar()) {
			if (hero->viewDistance >= level.distance(pos, hero->pos)) {
				Dungeon::observe();
			}
		}
		if (heroFovAt(level, pos, "YogDzewa::act(): heroFOV")) {
			notice();
		}
	}

	if (phase == 0) {
		spend(Actor::TICK);
		return true;
	}

	// --- death-ray beams (:194-244) ---------------------------------------
	if (!targetedCells.empty()) {
		Char* const hero = heroOrThrow("YogDzewa::act()");
		if (!hero->rooted) {
			bool terrainAffected = false;
			// Java's HashSet<Char> pins its members; a set of Refs does the
			// same here, so a char that dies below stays alive for the rest
			// of the iteration.
			spd::HashSet<spd::Ref<Char>> affected;
			for (const int32_t cell : targetedCells) {
				const mechanics::Ballistica b(pos, cell,
				                              mechanics::Ballistica::WONT_STOP);
				// Java: sprite.parent.add(new Beam.DeathRay(...)) -- VFX.
				for (const int32_t p : b.path) {
					Char* const ch = Actor::findChar(p);
					if (ch != nullptr &&
					    (ch->alignment != alignment ||
					     isInstanceOfNamed(ch, kBee))) {
						affected.add(ch->shared_from_this());
					}
					if (flagAt(level.flamable, p,
					           "YogDzewa::act(): flamable")) {
						level.destroy(p);
						scenes::GameScene::updateMap(p);
						terrainAffected = true;
					}
				}
				(void)kLinkBee;
			}
			// Java: Sample.INSTANCE.play(Assets.Sounds.RAY); -- audio.
			if (terrainAffected) {
				Dungeon::observe();
			}
			buffs::Invisibility::dispel(*this);
			// Java iterates a HashSet<Char> in identity-hash order; the compat
			// HashSet iterates in insertion order (deterministic where Java was
			// not -- Actor.h's documented divergence). Each hit is independent.
			for (const spd::Ref<Char>& chRef : affected) {
				Char* const ch = chRef.get();
				if (ch == Dungeon::heroChar()) {
					// Java indexes int[5] unchecked.
					if (static_cast<int>(Statistics::bossScores.size()) <= 4) {
						spd::throwJavaException(
							"ArrayIndexOutOfBoundsException",
							"YogDzewa::act(): bossScores length %d",
							static_cast<int>(Statistics::bossScores.size()));
					}
					Statistics::bossScores[4] -= 500;
				}

				if (Char::hit(this, ch, true)) {
					if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
						ch->damage(Random::NormalIntRange(30, 50),
						           Char::DamageSource(kDeathGaze));
					} else {
						ch->damage(Random::NormalIntRange(20, 30),
						           Char::DamageSource(kDeathGaze));
					}
					if (heroFovAt(level, pos,
					              "YogDzewa::act(): heroFOV")) {
						// Java: ch.sprite.flash();
						// CellEmitter.center(pos).burst(PurpleParticle.BURST,
						//     Random.IntRange(1, 2)); (:230-233)
						if (ch->sprite != nullptr) {
							ch->sprite->flash();
						}
						// The draw is made even when the headless emitter is
						// null: the RNG sequence is game state
						// (docs/DETERMINISM.md).
						const int32_t sparks = Random::IntRange(1, 2);
						watabou::noosa::particles::Emitter* const emitter =
							effects::CellEmitter::center(pos);
						if (emitter != nullptr) {
							emitter->burst(
								effects::particles::PurpleParticle::BURST,
								sparks);
						}
					}
					if (!ch->isAlive() && ch == hero) {
						// Java: Badges.validateDeathFromEnemyMagic();
						//       Dungeon.fail(this);
						//       GLog.n(Messages.get(Char.class, "kill",
						//                          name())); (:234-238)
						Badges::validateDeathFromEnemyMagic();
						Dungeon::fail(spd::findClass(kName));
						utils::GLog::n(messages::Messages::get(
							&kMsgCharClass, "kill", name()));
					}
				} else {
					// Java: ch.sprite.showStatus(NEUTRAL, ch.defenseVerb());
					if (ch->sprite != nullptr) {
						ch->sprite->showStatus(
							sprites::CharSprite::NEUTRAL,
							ch->defenseVerb());
					}
				}
			}
			targetedCells.clear();
		}
	}

	// --- ability cooldown (:246-295) --------------------------------------
	if (abilityCooldown <= 0.0f) {
		Char* const hero = heroOrThrow("YogDzewa::act()");

		const int beams = 1 + (HT - HP) / 400;
		spd::HashSet<int32_t> affectedCells;
		for (int i = 0; i < beams; i++) {
			int32_t targetPos = hero->pos;
			if (i != 0) {
				do {
					targetPos =
						hero->pos +
						PathFinder::NEIGHBOURS8[static_cast<std::size_t>(
							Random::Int(8))];
				} while (level.trueDistance(pos, hero->pos) >
				         level.trueDistance(pos, targetPos));
			}
			targetedCells.push_back(targetPos);
			const mechanics::Ballistica b(
				pos, targetPos, mechanics::Ballistica::WONT_STOP);
			for (const int32_t p : b.path) affectedCells.add(p);
		}

		// remove one beam if multiple shots would cause every cell next to
		// the hero to be targeted
		bool allAdjTargeted = true;
		for (const int32_t i : PathFinder::NEIGHBOURS9) {
			const int32_t cell = hero->pos + i;
			if (!affectedCells.contains(cell) &&
			    flagAt(level.passable, cell,
			           "YogDzewa::act(): passable")) {
				allAdjTargeted = false;
				break;
			}
		}
		if (allAdjTargeted) {
			if (targetedCells.empty()) {
				spd::throwJavaException(
					"IndexOutOfBoundsException",
					"YogDzewa::act(): targetedCells is empty");
			}
			targetedCells.pop_back();
		}

		// don't want to overly punish players with slow move or attack speed
		const float delay = GameMath::gate(
			Actor::TICK,
			static_cast<float>(static_cast<int32_t>(
				std::ceil(static_cast<double>(hero->cooldown())))),
			3.0f * Actor::TICK);

		for (const int32_t i : targetedCells) {
			const mechanics::Ballistica b(
				pos, i, mechanics::Ballistica::WONT_STOP);
			for (const int32_t p : b.path) {
				scenes::GameScene::targetedCell(p, delay);
				affectedCells.add(p);
			}
		}

		spend(delay);
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"YogDzewa::act(): Dungeon.hero is null "
				"(YogDzewa.java:288)");
		}
		Dungeon::hero->interrupt();

		abilityCooldown +=
			Random::NormalFloat(static_cast<float>(MIN_ABILITY_CD),
			                    static_cast<float>(MAX_ABILITY_CD));
		abilityCooldown -= static_cast<float>(phase - 1);
	} else {
		spend(Actor::TICK);
	}

	// --- summoning (:297-341) --------------------------------------------
	while (summonCooldown <= 0.0f) {
		const std::string clsName =
			removeFirst(regularSummons, "YogDzewa::act()");
		const spd::Ref<Mob> summon =
			instantiateMob(clsName, "YogDzewa::act()");
		regularSummons.push_back(clsName);

		int32_t spawnPos = -1;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			if (Actor::findChar(pos + i) == nullptr) {
				// Java reads Dungeon.hero.pos only when a candidate exists.
				Char* const hero = heroOrThrow("YogDzewa::act()");
				if (spawnPos == -1 ||
				    level.trueDistance(hero->pos, spawnPos) >
				        level.trueDistance(hero->pos, pos + i)) {
					spawnPos = pos + i;
				}
			}
		}

		// if no other valid spawn spots exist, try to kill an adjacent sheep
		// to spawn anyway
		if (spawnPos == -1) {
			for (const int32_t i : PathFinder::NEIGHBOURS8) {
				if (isInstanceOfNamed(Actor::findChar(pos + i), kSheep)) {
					Char* const hero = heroOrThrow("YogDzewa::act()");
					if (spawnPos == -1 ||
					    level.trueDistance(hero->pos, spawnPos) >
					        level.trueDistance(hero->pos, pos + i)) {
						spawnPos = pos + i;
					}
				}
			}
			if (spawnPos != -1) {
				Char* const victim = Actor::findChar(spawnPos);
				if (victim == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"YogDzewa::act(): the sheep at %d vanished",
						spawnPos);
				}
				// Pin it like Java's GC: die() may remove the last scheduler
				// reference to the victim while its own body is still running.
				const spd::Ref<Char> victimRef = victim->shared_from_this();
				victimRef->die();
			}
		}

		if (spawnPos != -1) {
			summon->pos = spawnPos;
			// Java: GameScene.add(summon); -- GameScene::add(Mob) is not in
			// the M1 GameScene port, so its body is reproduced here:
			//   Dungeon.level.mobs.add(summon);
			//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
			//   if (scene != null) { scene.addMobSprite(summon);
			//                       Actor.addDelayed(summon, delay);
			//                       summon.spendToWhole(); }
			level.mobs.add(summon);
			const float delay = static_cast<float>(std::ceil(
				static_cast<double>(Actor::now()))) - Actor::now();
			if (scenes::GameScene::scene != nullptr) {
				Actor::addDelayed(summon, delay);
				summon->spendToWhole();
			}
			// Java: Actor.add(new Pushing(summon, pos, summon.pos));
			// Pushing is visual-only (it moves the sprite); skipped headless.
			summon->beckon(heroOrThrow("YogDzewa::act()")->pos);
			level.occupyCell(*summon);

			summonCooldown +=
				Random::NormalFloat(static_cast<float>(MIN_SUMMON_CD),
				                    static_cast<float>(MAX_SUMMON_CD));
			summonCooldown -= static_cast<float>(phase - 1);
			if (findFist() != nullptr) {
				summonCooldown += static_cast<float>(MIN_SUMMON_CD) -
				                  static_cast<float>(phase - 1);
			}
			(void)kLinkSheep;
		} else {
			break;
		}
	}

	if (summonCooldown > 0.0f) summonCooldown--;
	if (abilityCooldown > 0.0f) abilityCooldown--;

	// extra fast abilities and summons at the final 100 HP
	if (phase == 5 && abilityCooldown > 2.0f) {
		abilityCooldown = 2.0f;
	}
	if (phase == 5 && summonCooldown > 3.0f) {
		summonCooldown = 3.0f;
	}

	return true;
}

// Java: public void processFistDeath() (:359-379)
//   if (phase == 4 && findFist() == null){
//       yell(Messages.get(this, "hope"));
//       summonCooldown = -15; phase = 5;
//       BossHealthBar.bleed(true); ... Music ...
//   }
void YogDzewa::processFistDeath() {
	if (phase == 4 && findFist() == nullptr) {
		// yell() is a GLog message only (Mob::yell refuses); the bar and the
		// music are UI/audio. The gameplay state below is real.
		summonCooldown = -15.0f;  // summon a burst of minions!
		phase = 5;
	}
}

// Java: @Override public boolean isAlive() (:381-384)
bool YogDzewa::isAlive() const {
	return Char::isAlive() || phase != 5;
}

// Java: @Override public boolean isInvulnerable(Class effect) (:386-389)
bool YogDzewa::isInvulnerable(const char* effect) {
	return phase == 0 || findFist() != nullptr ||
	       Char::isInvulnerable(effect);
}

// Java: @Override public void damage(int dmg, Object src) (:391-440)
void YogDzewa::damage(int32_t dmg, const Char::DamageSource& src) {
	const int32_t preHP = HP;
	Mob::damage(dmg, src);

	if (phase == 0 || findFist() != nullptr) return;

	if (phase < 4) {
		HP = spd::Math::max(HP, HT - 300 * phase);
	} else if (phase == 4) {
		HP = spd::Math::max(HP, 100);
	}
	const int32_t dmgTaken = preHP - HP;

	if (dmgTaken > 0) {
		abilityCooldown -= static_cast<float>(dmgTaken) / 10.0f;
		summonCooldown -= static_cast<float>(dmgTaken) / 10.0f;
	}

	if (phase < 4 && HP <= HT - 300 * phase) {
		phase++;

		updateVisibility(levelOrThrow("YogDzewa::damage()"));
		// Java: GLog.n(Messages.get(this, "darkness"));
		utils::GLog::n(messages::Messages::get(&kMsgYogClass, "darkness"));
		// Java: sprite.showStatus(CharSprite.POSITIVE,
		//     Messages.get(this, "invulnerable"));
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->showStatus(
				sprites::CharSprite::POSITIVE,
				messages::Messages::get(&kMsgYogClass, "invulnerable"));
		}

		addFist(instantiateMob(removeFirst(fistSummons, "YogDzewa::damage()"),
		                       "YogDzewa::damage()"));

		if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
			addFist(instantiateMob(
				removeFirst(challengeSummons, "YogDzewa::damage()"),
				"YogDzewa::damage()"));
		}

		// Java: CellEmitter.get(exit-1/exit/exit+1).burst(ShadowParticle.UP,
		//     25/100/25); -- VFX.

		if (abilityCooldown < 5.0f) abilityCooldown = 5.0f;
		if (summonCooldown < 5.0f) summonCooldown = 5.0f;
	}

	// Java: LockedFloor lock = Dungeon.hero.buff(LockedFloor.class);
	//       if (lock != null && !isImmune(src.getClass())
	//               && !isInvulnerable(src.getClass())){
	//           if (STRONGER_BOSSES) lock.addTime(dmgTaken/3f);
	//           else                lock.addTime(dmgTaken/2f);
	//       }
	if (Char* const hero = Dungeon::heroChar()) {
		if (const spd::Ref<buffs::Buff> lock = hero->buff(kLockedFloor)) {
			if (!isImmune(src) && !isInvulnerable(src.className)) {
				if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
					asLockedFloor(lock)->addTime(
						static_cast<float>(dmgTaken) / 3.0f);
				} else {
					asLockedFloor(lock)->addTime(
						static_cast<float>(dmgTaken) / 2.0f);
				}
			}
		}
	}
}

// Java: public void addFist(YogFist fist) (:442-472)
void YogDzewa::addFist(const spd::Ref<Mob>& fist) {
	levels::Level& level = levelOrThrow("YogDzewa::addFist()");

	fist->pos = level.exit();

	// Java: CellEmitter bursts around the exit; VFX.

	if (abilityCooldown < 5.0f) abilityCooldown = 5.0f;
	if (summonCooldown < 5.0f) summonCooldown = 5.0f;

	const int32_t targetPos = level.exit() + level.width();

	const auto freeOrSheep = [](int32_t cell) {
		Char* const ch = Actor::findChar(cell);
		return ch == nullptr || isInstanceOfNamed(ch, kSheep);
	};

	if (!Dungeon::isChallenged(Challenges::STRONGER_BOSSES) &&
	    freeOrSheep(targetPos)) {
		fist->pos = targetPos;
	} else if (freeOrSheep(targetPos - 1)) {
		fist->pos = targetPos - 1;
	} else if (freeOrSheep(targetPos + 1)) {
		fist->pos = targetPos + 1;
	} else if (freeOrSheep(targetPos)) {
		fist->pos = targetPos;
	}

	Char* const occupant = Actor::findChar(fist->pos);
	if (isInstanceOfNamed(occupant, kSheep)) {
		// Pin it like Java's GC while its own die() runs.
		const spd::Ref<Char> occupantRef = occupant->shared_from_this();
		occupantRef->die();
	}

	// Java: GameScene.add(fist, 4) -- reproduced (see act()'s summon).
	level.mobs.add(fist);
	const float delay = static_cast<float>(std::ceil(
		static_cast<double>(Actor::now() + 4.0f))) - Actor::now();
	if (scenes::GameScene::scene != nullptr) {
		Actor::addDelayed(fist, delay);
		fist->spendToWhole();
	}
	// Java: Actor.add(new Pushing(fist, exit, fist.pos)); -- visual-only.
	level.occupyCell(*fist);

	(void)kLinkSheep;
}

// Java: public void updateVisibility( Level level ) (:474-489)
void YogDzewa::updateVisibility(levels::Level& level) {
	int32_t viewDistance = 4;
	if (phase > 1 && isAlive()) {
		viewDistance = spd::Math::max(4 - (phase - 1), 1);
	}
	if (Dungeon::isChallenged(Challenges::DARKNESS)) {
		viewDistance = spd::Math::min(viewDistance, 2);
	}
	level.viewDistance = viewDistance;
	if (Dungeon::hero != nullptr) {
		if (Dungeon::hero->buff(kLight) == nullptr) {
			Dungeon::hero->viewDistance = level.viewDistance;
		}
		Dungeon::observe();
	}
}

// Java: private YogFist findFist() (:491-498)
Char* YogDzewa::findFist() {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (isInstanceOfNamed(a->asChar(), kYogFist)) {
			Char* const ch = a->asChar();
			SPD_ASSERT(ch != nullptr,
			           "YogDzewa::findFist: chars() held a non-Char");
			return ch;
		}
	}
	return nullptr;
}

// Java: @Override public void beckon( int cell ) (:500-502) -- empty.
// C++ SHADOW of the non-virtual Mob::beckon.
void YogDzewa::beckon(int32_t cell) {
	(void)cell;
}

// Java: @Override public void clearEnemy() (:504-507) -- do nothing.
// C++ SHADOW of the non-virtual Mob::clearEnemy.
void YogDzewa::clearEnemy() {}

// Java: @Override public void aggro(Char ch) (:509-519)
//   if (ch != null && ch.alignment != alignment
//           || !(ch instanceof Larva || ch instanceof YogRipper
//                || ch instanceof YogEye || ch instanceof YogScorpio)) {
//       for (Mob mob : (Iterable<Mob>) Dungeon.level.mobs.clone()) {
//           if (mob != ch && Dungeon.level.distance(pos, mob.pos) <= 4 &&
//                   mob.alignment == alignment && (mob instanceof ...)) {
//               mob.aggro(ch);
//           }
//       }
//   }
// C++ SHADOW of the non-virtual Mob::aggro.
void YogDzewa::aggro(Char* ch) {
	const bool differentAlignment =
		ch != nullptr && ch->alignment != alignment;
	if (differentAlignment || !isYogMinion(ch)) {
		levels::Level& level = levelOrThrow("YogDzewa::aggro()");
		const spd::HashSet<spd::Ref<Mob>> snapshot = level.mobs;
		for (const spd::Ref<Mob>& mob : snapshot) {
			if (static_cast<Char*>(mob.get()) != ch &&
			    level.distance(pos, mob->pos) <= 4 &&
			    mob->alignment == alignment && isYogMinion(mob.get())) {
				mob->aggro(ch);
			}
		}
	}
}

// Java: @Override public void die( Object cause ) (:522-550)
void YogDzewa::die() {
	levels::Level& level = levelOrThrow("YogDzewa::die()");

	// Java: Bestiary.skipCountingEncounters = true; ... = false; -- Bestiary
	// is unported journal state; the killing loop itself is gameplay.
	const spd::HashSet<spd::Ref<Mob>> snapshot = level.mobs;
	for (const spd::Ref<Mob>& mob : snapshot) {
		if (isYogMinion(mob.get())) {
			mob->die();
		}
	}

	updateVisibility(level);

	// Java: GameScene.bossSlain(); -- UI banner/music.

	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES) &&
	    Statistics::spawnersAlive == 4) {
		// Java: Badges.validateBossChallengeCompleted(); -- unported UI.
	} else {
		Statistics::qualifiedForBossChallengeBadge = false;
	}
	if (static_cast<int>(Statistics::bossScores.size()) <= 4) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"YogDzewa::die(): bossScores length %d",
			static_cast<int>(Statistics::bossScores.size()));
	}
	Statistics::bossScores[4] += 5000 + 1250 * Statistics::spawnersAlive;

	// Java: Badges.validateTakingTheMick(cause); -- unported UI.

	level.unseal();
	Mob::die();

	// Java: yell( Messages.get(this, "defeated") ); -- GLog message only.
}

// Java: @Override public void notice() (:552-574)
// C++ SHADOW of the non-virtual Mob::notice.
void YogDzewa::notice() {
	// Java: if (!BossHealthBar.isAssigned()) { BossHealthBar.assignBoss(this);
	//       yell(...); GhostHero loop; Music...; if (phase == 0) {...} }
	// BossHealthBar is unported UI, so isAssigned() is always false and the
	// assignment cannot stick. Everything in the block except the phase start
	// is message/sprite/audio; the phase start is idempotent, so running it
	// on every notice is equivalent to Java's first-time gate.
	if (phase == 0) {
		phase = 1;
		summonCooldown =
			Random::NormalFloat(static_cast<float>(MIN_SUMMON_CD),
			                    static_cast<float>(MAX_SUMMON_CD));
		abilityCooldown =
			Random::NormalFloat(static_cast<float>(MIN_ABILITY_CD),
			                    static_cast<float>(MAX_ABILITY_CD));
	}
}

// Java: @Override public String description() (:576-585)
spd::String YogDzewa::description() {
	spd::String desc = Mob::description();

	if (Statistics::spawnersAlive > 0) {
		desc = desc + "\n\n" +
		       messages::Messages::get(&kMsgYogClass, "desc_spawners");
	}

	return desc;
}

// Java: @Override storeInBundle (:598-615)
void YogDzewa::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(PHASE, phase);

	bundle.putFloat(ABILITY_CD, abilityCooldown);
	bundle.putFloat(SUMMON_CD, summonCooldown);

	putClassNames(bundle, FIST_SUMMONS, fistSummons);
	putClassNames(bundle, CHALLENGE_SUMMONS, challengeSummons);
	putClassNames(bundle, REGULAR_SUMMONS, regularSummons);

	bundle.putIntArray(TARGETED_CELLS, targetedCells);
}

// Java: @Override restoreFromBundle (:617-639)
void YogDzewa::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	phase = bundle.getInt(PHASE);
	// Java: if (phase != 0) BossHealthBar.assignBoss(this);
	//       if (phase == 5) BossHealthBar.bleed(true); -- unported UI.

	abilityCooldown = bundle.getFloat(ABILITY_CD);
	summonCooldown = bundle.getFloat(SUMMON_CD);

	readClassNames(bundle, FIST_SUMMONS, fistSummons);
	readClassNames(bundle, CHALLENGE_SUMMONS, challengeSummons);
	readClassNames(bundle, REGULAR_SUMMONS, regularSummons);

	// Java adds each saved cell to the list (the field is fresh because
	// Bundle.get() constructs the object first). The port restores into an
	// existing instance -- tests restore twice on purpose -- so replace the
	// list instead of appending, exactly like readClassNames() above.
	const std::vector<int> cells = bundle.getIntArray(TARGETED_CELLS);
	targetedCells.assign(cells.begin(), cells.end());
}

// ---------------------------------------------------------------------------
// The nested classes.
// ---------------------------------------------------------------------------

// Java: public static class Larva extends Mob (:641-672), initializer :643-655.
YogDzewa::Larva::Larva() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.LarvaSprite";

	HP = HT = 20;
	defenseSkill_ = 12;
	viewDistance = buffs::Light::DISTANCE;

	EXP = 5;
	maxLvl = -2;

	properties_.add(Char::Property::DEMONIC);
	properties_.add(Char::Property::BOSS_MINION);

	// Linker anchor: Light is otherwise only a static constexpr here.
	(void)kLinkLight;
}

const char* YogDzewa::Larva::javaClassName() const {
	return kLarvaName;
}

// Java: @Override public int attackSkill( Char target ) (:657-660) -- 30.
int32_t YogDzewa::Larva::attackSkill(Char* target) {
	(void)target;
	return 30;
}

// Java: @Override public int damageRoll() (:662-665)
int32_t YogDzewa::Larva::damageRoll() {
	return Random::NormalIntRange(15, 25);
}

// Java: @Override public int drRoll() (:667-670)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll(), so super is Char's.
int32_t YogDzewa::Larva::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 4);
}

// Java: public static class YogRipper extends RipperDemon (:674-680).
YogDzewa::YogRipper::YogRipper() {
	maxLvl = -2;
	properties_.add(Char::Property::BOSS_MINION);
}

const char* YogDzewa::YogRipper::javaClassName() const {
	return kYogRipperName;
}

// Java: public static class YogEye extends Eye (:681-686).
YogDzewa::YogEye::YogEye() {
	maxLvl = -2;
	properties_.add(Char::Property::BOSS_MINION);
}

const char* YogDzewa::YogEye::javaClassName() const {
	return kYogEyeName;
}

// Java: public static class YogScorpio extends Scorpio (:687-692).
YogDzewa::YogScorpio::YogScorpio() {
	maxLvl = -2;
	properties_.add(Char::Property::BOSS_MINION);
}

const char* YogDzewa::YogScorpio::javaClassName() const {
	return kYogScorpioName;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
