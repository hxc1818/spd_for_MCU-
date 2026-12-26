// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// SacrificialFire (SPN v4.0.3), implementation. SacrificialFire.h owns the
// scope, the representation decisions and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SacrificialFire.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Swarm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SacrificialParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SacrificeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SacrificialFire";
const char* const kMarkedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	"SacrificialFire$Marked";

// Java: private static final String BONUS_SPAWNS = "bonus_spawns";
// private static final String PRIZE = "prize"; (:127-128). Save format.
const char* const BONUS_SPAWNS = "bonus_spawns";
const char* const PRIZE = "prize";

levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

int32_t& javaAt(std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

bool boolAt(const watabou::utils::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// -fno-rtti stand-in for `ch instanceof OneOf<names>`. The list is every
// class Java's instanceof would accept: the named base plus all of its
// subclasses in the pinned Java tree. A new subclass must be added here (and
// to its own isInstanceOf if it ever grows one) -- documented hazard.
bool nameIn(const Char& ch, std::initializer_list<const char*> names) {
	for (const char* const name : names) {
		if (std::strcmp(ch.javaClassName(), name) == 0) {
			return true;
		}
	}
	return false;
}

bool isStatueOrMimic(const Char& ch) {
	return nameIn(
		ch,
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue",
		 "com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap$"
		 "Guardian",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic"});
}

bool isPiranhaOrBee(const Char& ch) {
	return nameIn(
		ch,
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee"});
}

bool isWraith(const Char& ch) {
	return nameIn(
		ch,
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
		 "TormentedSpirit",
		 "com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust$"
		 "DustWraith"});
}

bool isSwarm(const Char& ch) {
	return nameIn(
		ch, {"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm"});
}

// The Messages class chain SacrificialFire.java's `Messages.get(this, ...)`
// walks: SacrificialFire -> Blob -> Actor -> java.lang.Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kFireClass{kName, &kBlobClass};

// Marked's chain: Marked -> FlavourBuff -> Buff -> Actor -> Object.
const messages::MessageClass kBuffClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
	&kActorClass};
const messages::MessageClass kFlavourBuffClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff",
	&kBuffClass};
const messages::MessageClass kMarkedClass{kMarkedName, &kFlavourBuffClass};

}  // namespace

// ---------------------------------------------------------------------------
// SacrificialFire
// ---------------------------------------------------------------------------

// Java's instance initializer (:56-59): acts after mobs.
SacrificialFire::SacrificialFire() {
	actPriority_ = MOB_PRIO - 1;
}

// Java: @Override public Notes.Landmark landmark() (:67-70)
const char* SacrificialFire::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".SACRIFICIAL_FIRE";
}

// Java: @Override protected void evolve() (:72-110).
void SacrificialFire::evolve() {
	levels::Level& level = currentLevel("SacrificialFire::evolve");
	const int32_t width = level.width();

	int32_t cell;
	for (int32_t i = area.top - 1; i <= area.bottom; i++) {
		for (int32_t j = area.left - 1; j <= area.right; j++) {
			cell = j + i * width;
			if (level.insideMap(cell)) {
				// Java: off[cell] = cur[cell]; volume += off[cell];
				volume += javaAt(off, cell, "SacrificialFire::evolve") =
					javaGet(cur, cell, "SacrificialFire::evolve");

				if (javaGet(off, cell, "SacrificialFire::evolve") > 0) {
					for (const int32_t k : watabou::utils::PathFinder::NEIGHBOURS9) {
						Char* const ch = Actor::findChar(cell + k);
						if (ch != nullptr) {
							if (boolAt(level.heroFOV, cell + k,
							           "SacrificialFire::evolve(heroFOV)") &&
							    ch->buff(kMarkedName) == nullptr) {
								// Java: CellEmitter.get(cell+k).burst(
								//     SacrificialParticle.FACTORY, 5 );
								// VFX-only: the effects layer is not ported.
							}
							// Buff.prolong( ch, Marked.class, Marked.DURATION )
							if (ch->weak_from_this().expired()) {
								spd::throwJavaException(
									"IllegalStateException",
									"SacrificialFire::evolve(): %s has no shared "
									"owner, so Buff::prolong cannot take a "
									"Ref<Char> (SacrificialFire.java:89)",
									ch->javaClassName());
							}
							buffs::Buff::prolong<Marked>(
								ch->shared_from_this(), kMarkedName,
								Marked::DURATION);
						}
					}

					// Java: if (off[cell] > 0 && Dungeon.level.visited[cell])
					if (boolAt(level.visited, cell,
					           "SacrificialFire::evolve(visited)")) {
						if (level.mobCount() == 0 && bonusSpawns > 0) {
							// Java: if (Dungeon.level.spawnMob(4)) bonusSpawns--;
							// Level::spawnMob is a loud stub in this build.
							if (level.spawnMob(4)) {
								bonusSpawns--;
							}
						}
					}
				}
			}
		}
	}

	// Java: int max = 6 + Dungeon.depth * 4;
	// curEmitter.pour( SacrificialParticle.FACTORY,
	//                  0.01f + ((volume / (float)max) * 0.09f) );
	const int32_t max = 6 + Dungeon::depth * 4;
	if (curEmitter != nullptr) {
		curEmitter->pour(
			effects::particles::SacrificialParticle::FACTORY,
			0.01f + (static_cast<float>(volume) / static_cast<float>(max)) *
			            0.09f);
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:112-120).
void SacrificialFire::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	curEmitter = emitter;

	const int32_t max = 6 + Dungeon::depth * 4;

	if (curEmitter == nullptr) {
		// Java: curEmitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"SacrificialFire::use: emitter is null (Java NPE'd at "
			"curEmitter.pour, SacrificialFire.java:119)");
	}
	curEmitter->pour(
		effects::particles::SacrificialParticle::FACTORY,
		0.01f +
			(static_cast<float>(volume) / static_cast<float>(max)) * 0.09f);
}

// Java: @Override public String tileDesc() (:122-125).
spd::String SacrificialFire::tileDesc() {
	return messages::Messages::get(&kFireClass, "desc");
}

// Java: public void setPrize( Item prize ) (:144-146).
void SacrificialFire::setPrize(spd::Ref<items::Item> prize) {
	this->prize = prize;
}

// Java: public void sacrifice( Char ch ) (:148-214).
void SacrificialFire::sacrifice(Char& ch) {
	int32_t firePos = -1;
	for (const int32_t i : watabou::utils::PathFinder::NEIGHBOURS9) {
		if (volume > 0 &&
		    javaGet(cur, ch.pos + i, "SacrificialFire::sacrifice") > 0) {
			firePos = ch.pos + i;
			break;
		}
	}

	if (firePos == -1) {
		return;
	}

	int32_t exp = 0;
	if (ch.asHero() == nullptr) {  // ch instanceof Mob
		// same rates as used in wand of corruption, except for swarms
		if (isStatueOrMimic(ch)) {
			exp = 1 + Dungeon::depth;
		} else if (isPiranhaOrBee(ch)) {
			exp = 1 + Dungeon::depth / 2;
		} else if (isWraith(ch)) {
			exp = 1 + Dungeon::depth / 3;
		} else if (isSwarm(ch) && static_cast<mobs::Swarm&>(ch).EXP == 0) {
			// give 1 exp for child swarms, instead of 0
			exp = 1;
		} else if (static_cast<mobs::Mob&>(ch).EXP > 0) {
			exp = 1 + static_cast<mobs::Mob&>(ch).EXP;
		}
		exp *= watabou::utils::Random::IntRange(2, 3);
	} else {  // ch instanceof Hero
		exp = 1000000;  // always enough to activate the reward
		// Java: Badges.validateDeathFromSacrifice();
		Badges::validateDeathFromSacrifice();
	}

	if (exp > 0) {
		const int32_t volumeLeft =
			javaGet(cur, firePos, "SacrificialFire::sacrifice") - exp;
		if (volumeLeft > 0) {
			// Java: cur[firePos] -= exp; volume -= exp; bonusSpawns++;
			javaAt(cur, firePos, "SacrificialFire::sacrifice") -= exp;
			volume -= exp;
			bonusSpawns++;
			static const messages::MessageClass kSacrificialFireMsg{
				"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
				"SacrificialFire",
				nullptr};
			utils::GLog::w(
				messages::Messages::get(&kSacrificialFireMsg, "worthy"));
		} else {
			clear(firePos);
			if (volume <= 0) {
				// Java: Notes.remove( landmark() ); -- journal bookkeeping,
				// skipped (Statue::destroy's convention).
			}
			// Java: the neighbour CellEmitter bursts and three BURNING
			// samples -- VFX/audio only.
			static const messages::MessageClass kSacrificialFireMsg{
				"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
				"SacrificialFire",
				nullptr};
			utils::GLog::w(
				messages::Messages::get(&kSacrificialFireMsg, "reward"));

			if (prize != nullptr) {
				// Java: Dungeon.level.drop(prize, firePos).sprite.drop();
				// Heap.sprite.drop is VFX-only.
				currentLevel("SacrificialFire::sacrifice").drop(prize, firePos);
			} else {
				// Java: Dungeon.level.drop(
				//     SacrificeRoom.prize(Dungeon.level), firePos).sprite.drop();
				levels::Level& level = currentLevel("SacrificialFire::sacrifice");
				level.drop(
					levels::rooms::special::SacrificeRoom::prize(level),
					firePos);
			}
		}
	} else {
		static const messages::MessageClass kSacrificialFireMsg{
			"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
			"SacrificialFire",
			nullptr};
		utils::GLog::w(
			messages::Messages::get(&kSacrificialFireMsg, "unworthy"));
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:130-135).
void SacrificialFire::storeInBundle(spd::Bundle& bundle) const {
	Blob::storeInBundle(bundle);
	bundle.putInt(BONUS_SPAWNS, bonusSpawns);
	// Java Bundle.put(key, Bundlable) writes nothing for a null value.
	bundle.putBundlable(PRIZE, prize.get());
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:137-142).
void SacrificialFire::restoreFromBundle(spd::Bundle& bundle) {
	Blob::restoreFromBundle(bundle);
	bonusSpawns = bundle.getInt(BONUS_SPAWNS);
	if (bundle.contains(PRIZE)) {
		// Java: prize = (Item) bundle.get(PRIZE); -- the port's blind cast,
		// Thief::restoreFromBundle style.
		spd::Bundlable* const raw = bundle.get(PRIZE);
		prize = raw == nullptr
		            ? nullptr
		            : spd::Ref<items::Item>(
		                  static_cast<items::Item*>(raw));
	}
}

const char* SacrificialFire::javaClassName() const {
	return kName;
}

bool SacrificialFire::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Marked
// ---------------------------------------------------------------------------

// Java: @Override public void detach() (:220-228).
void SacrificialFire::Marked::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Marked::detach(): target is null (Java NPE'd at "
			"target.isAlive, SacrificialFire.java:222)");
	}
	if (!target->isAlive()) {
		levels::Level& level = currentLevel("Marked::detach()");
		const spd::Class* const fireClass = spd::findClass(kName);
		if (fireClass == nullptr) {
			spd::throwJavaException(
				"ClassNotFoundException",
				"Marked::detach(): SacrificialFire is not registered");
		}
		const spd::Ref<Blob> fire = level.blobs.get(fireClass);
		if (fire != nullptr) {
			// Java: fire.sacrifice(target); -- the cast is unchecked in Java
			// and safe because the registry key is SacrificialFire's name.
			static_cast<SacrificialFire&>(*fire).sacrifice(*target);
		}
	}
	buffs::FlavourBuff::detach();
}

const char* SacrificialFire::Marked::javaClassName() const {
	return kMarkedName;
}

bool SacrificialFire::Marked::isInstanceOf(const char* javaClassName) const {
	// Own name first, then the base chain. Buff::isInstanceOf deliberately
	// stops at Buff (Buff.cpp: no ported query asks above it); Marked's Java
	// ancestry is Marked -> FlavourBuff -> Buff -> Actor -> Object, so the
	// two root links are answered here too, with the names the message chain
	// already pins.
	return std::strcmp(javaClassName, kMarkedName) == 0 ||
	       std::strcmp(javaClassName, kActorClass.name) == 0 ||
	       std::strcmp(javaClassName, kObjectClass.name) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SacrificialFire::Marked::messageClass() const {
	return &kMarkedClass;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SacrificialFire",
	SacrificialFire);

const bool kMarkedRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	"SacrificialFire$Marked",
	SacrificialFire::Marked);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
