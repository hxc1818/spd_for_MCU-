// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// VaultFlameTraps (SPN v4.0.3), implementation. VaultFlameTraps.h owns the
// scope, the representation decisions and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/VaultFlameTraps.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.VaultFlameTraps";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

// Java: private static final String AFTER_TRIGGER_CDS = "after_trigger_cds";
// CUR_COOLDOWNS = "cur_cooldowns"; TRIGGERS = "triggers"; (:149-151)
const char* const AFTER_TRIGGER_CDS = "after_trigger_cds";
const char* const CUR_COOLDOWNS = "cur_cooldowns";
const char* const TRIGGERS = "triggers";

// Java: private static long SFXLastPlayed = 0; (:76)
int64_t g_sfxLastPlayed = 0;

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

int32_t& questScoreAt(size_t i) {
	if (i >= Statistics::questScores.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Statistics.questScores[%d], length %d",
		                        static_cast<int>(i),
		                        static_cast<int>(Statistics::questScores.size()));
	}
	return Statistics::questScores[i];
}

// The Messages class chain VaultFlameTraps.java's `Messages.get(this, ...)`
// walks: VaultFlameTraps -> Blob -> Actor -> java.lang.Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kVaultFlameTrapsClass{kName, &kBlobClass};

}  // namespace

// Java: @Override public boolean act() (:54-73).
bool VaultFlameTraps::act() {
	Blob::act();

	if (!afterTriggerCooldowns.empty()) {
		for (int32_t i = 0;
		     i < static_cast<int32_t>(afterTriggerCooldowns.size()); i++) {
			if (javaGet(afterTriggerCooldowns, i,
			            "VaultFlameTraps::act(afterTriggerCooldowns)") > -1) {
				if (javaGet(curCooldowns, i,
				            "VaultFlameTraps::act(curCooldowns)") <= 0) {
					javaAt(curCooldowns, i,
					       "VaultFlameTraps::act(curCooldowns)") =
						javaGet(afterTriggerCooldowns, i,
						        "VaultFlameTraps::act(afterTriggerCooldowns)");
				}
				javaAt(curCooldowns, i, "VaultFlameTraps::act(curCooldowns)")--;
				if (javaGet(curCooldowns, i,
				            "VaultFlameTraps::act(curCooldowns)") <= 0) {
					seed(currentLevel("VaultFlameTraps::act()"), i,
					     javaGet(triggersAfterCooldown, i,
					             "VaultFlameTraps::act(triggers)"));
				}
			}
		}
	}

	return true;
}

// Java: @Override protected void evolve() (:78-133).
void VaultFlameTraps::evolve() {
	levels::Level& level = currentLevel("VaultFlameTraps::evolve");

	int32_t cell;
	bool playSfx = false;
	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * level.width();
			if (javaGet(cur, cell, "VaultFlameTraps::evolve") > 0) {
				Char* const ch = Actor::findChar(cell);
				// Java: !ch.isImmune(getClass())
				if (ch != nullptr &&
				    !ch->isImmune(Char::DamageSource(kName))) {
					if (Dungeon::hero && ch == Dungeon::hero.get()) {
						// Java: Sample.INSTANCE.play(Assets.Sounds.BURNING);
						// audio only, Assets is unported -- skipped.
						g_sfxLastPlayed = watabou::noosa::Game::realTime;
						if (mobs::npcs::Imp::Quest::hazardFreebies > 0) {
							mobs::npcs::Imp::Quest::hazardFreebies--;
						} else {
							questScoreAt(3) -= 100;
						}
					}

					// Java: if (!ch.isImmune(Fire.class))
					if (!ch->isImmune(Char::DamageSource(kFireName))) {
						if (ch->weak_from_this().expired()) {
							spd::throwJavaException(
								"IllegalStateException",
								"VaultFlameTraps::evolve(): %s has no shared "
								"owner, so Buff::affect cannot take a "
								"Ref<Char> (VaultFlameTraps.java:101)",
								ch->javaClassName());
						}
						buffs::Buff::affect<buffs::Burning>(
							ch->shared_from_this(), kBurningName)
							->reignite(*ch, 4.0f);
					}

					const spd::Ref<items::Heap> heap = level.heaps.get(cell);
					if (heap != nullptr) {
						heap->burn();
					}

					const spd::Ref<plants::Plant> plant =
						level.plants.get(cell);
					if (plant != nullptr) {
						plant->wither();
					}
				}

				if (boolAt(level.heroFOV, cell,
				           "VaultFlameTraps::evolve(heroFOV)")) {
					// Java: CellEmitter.get(cell).start(ElmoParticle.FACTORY,
					//     0.02f, 10); -- VFX only, effects unported.
					playSfx = true;
				}

				// Java: off[cell] = cur[cell] - 1; volume += off[cell];
				volume += javaAt(off, cell, "VaultFlameTraps::evolve") =
					javaGet(cur, cell, "VaultFlameTraps::evolve") - 1;
			} else {
				javaAt(off, cell, "VaultFlameTraps::evolve") = 0;
			}
		}
	}

	// Java: if (playSfx && SFXLastPlayed + 80 < ShatteredPixelDungeon.realTime)
	//     Sample.INSTANCE.play(...); SFXLastPlayed = ...;
	if (playSfx &&
	    g_sfxLastPlayed + 80 < watabou::noosa::Game::realTime) {
		// Sample audio is not wired to Assets.Sounds here; the timestamp
		// keeps the rate limit observable.
		g_sfxLastPlayed = watabou::noosa::Game::realTime;
	}
}

// Java: @Override public void seed(Level level, int cell, int amount)
// (:135-147).
void VaultFlameTraps::seed(levels::Level& level, int32_t cell, int32_t amount) {
	Blob::seed(level, cell, amount);
	if (afterTriggerCooldowns.empty()) {
		afterTriggerCooldowns.assign(static_cast<size_t>(level.length()), -1);
	}
	if (curCooldowns.empty()) {
		curCooldowns.assign(static_cast<size_t>(level.length()), 0);
	}
	if (triggersAfterCooldown.empty()) {
		triggersAfterCooldown.assign(static_cast<size_t>(level.length()), 0);
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:153-161).
void VaultFlameTraps::storeInBundle(spd::Bundle& bundle) const {
	Blob::storeInBundle(bundle);
	if (!afterTriggerCooldowns.empty()) {
		bundle.putIntArray(AFTER_TRIGGER_CDS, afterTriggerCooldowns);
		bundle.putIntArray(CUR_COOLDOWNS, curCooldowns);
		bundle.putIntArray(TRIGGERS, triggersAfterCooldown);
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:163-171).
void VaultFlameTraps::restoreFromBundle(spd::Bundle& bundle) {
	Blob::restoreFromBundle(bundle);
	if (bundle.contains(AFTER_TRIGGER_CDS)) {
		const std::vector<int> after = bundle.getIntArray(AFTER_TRIGGER_CDS);
		const std::vector<int> cur = bundle.getIntArray(CUR_COOLDOWNS);
		const std::vector<int> triggers = bundle.getIntArray(TRIGGERS);
		afterTriggerCooldowns.assign(after.begin(), after.end());
		curCooldowns.assign(cur.begin(), cur.end());
		triggersAfterCooldown.assign(triggers.begin(), triggers.end());
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:173-178).
void VaultFlameTraps::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.bound.set(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"VaultFlameTraps::use: emitter is null (Java NPE'd at "
			"emitter.bound.set, VaultFlameTraps.java:176)");
	}
	// Java: emitter.bound.set(0.4f, 0.4f, 0.6f, 0.6f);
	//       emitter.pour( ElmoParticle.FACTORY, 0.3f );
	emitter->bound.set(0.4f, 0.4f, 0.6f, 0.6f);
	emitter->pour(effects::particles::ElmoParticle::FACTORY, 0.3f);
}

// Java: @Override public String tileDesc() (:180-183).
spd::String VaultFlameTraps::tileDesc() {
	return messages::Messages::get(&kVaultFlameTrapsClass, "desc");
}

const char* VaultFlameTraps::javaClassName() const {
	return kName;
}

bool VaultFlameTraps::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.VaultFlameTraps",
	VaultFlameTraps);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
