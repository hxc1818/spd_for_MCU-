// SPD-MCU -- port of ...actors.mobs.Pylon. See Pylon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Pylon.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PylonSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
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

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon";

// The classes Pylon names. LockedFloor and Electricity are ported and only
// referenced as strings here, so the linker anchors below keep their TUs in a
// static archive. DM300 and CavesBossLevel are ported too (DM300.cpp,
// CavesBossLevel.cpp) and are named here for the instanceof/cast checks.
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kDM300 =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300";
const char* const kCavesBossLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel";

// Java: private static final String ALIGNMENT = "alignment";
// TARGET_NEIGHBOUR = "target_neighbour"; (:219-220)
const char* const ALIGNMENT = "alignment";
const char* const TARGET_NEIGHBOUR = "target_neighbour";

// Java's Alignment enum declaration order.
const char* const kAlignmentNames[] = {"ENEMY", "NEUTRAL", "ALLY"};

// Messages class chain for Messages.get(Electricity.class, "ondeath")
// (Pylon.java:145): Electricity -> Blob -> Actor -> java.lang.Object, the
// same chain Electricity.cpp builds for its own lookup.
const messages::MessageClass kMsgObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kMsgActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kMsgObjectClass};
const messages::MessageClass kMsgBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kMsgActorClass};
const messages::MessageClass kMsgElectricityClass{kElectricity, &kMsgBlobClass};

// Linker anchors (see the static-archive rule). Never called; the volatile
// pointer keeps the lambda -- and so the referenced class's TU -- alive.
spd::Ref<buffs::LockedFloor> (*volatile const kLinkLockedFloor)() = []() {
	return spd::makeRef<buffs::LockedFloor>();
};
spd::Ref<blobs::Electricity> (*volatile const kLinkElectricity)() = []() {
	return spd::makeRef<blobs::Electricity>();
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here: tools/gen_class_registry.py recognises registrations
// by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon", Pylon);

// Dungeon.level for direct dereferences: Java NPEs on null, the port refuses
// loudly instead of touching a null Ref.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked and throws when the cell is outside the
// level; BoolArray is a std::vector, so reproduce Java's throw.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t cell,
            const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(a.size()));
	}
	return a[static_cast<std::size_t>(cell)] != 0;
}

// Java's fieldOfView[cell] read (null array -> NPE, bad cell -> AIOOBE).
bool fieldOfViewAt(const Char& ch, int32_t cell, const char* where) {
	if (ch.fieldOfView.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: fieldOfView is null (Java dereferences it)", where);
	}
	return flagAt(ch.fieldOfView, cell, where);
}

// PathFinder.CIRCLE8[index] with Java's unchecked array read made loud.
int32_t circle8At(int32_t index, const char* where) {
	if (index < 0 ||
	    static_cast<std::size_t>(index) >= PathFinder::CIRCLE8.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: PathFinder.CIRCLE8[%d] outside the %d-entry array", where,
			index, static_cast<int>(PathFinder::CIRCLE8.size()));
	}
	return PathFinder::CIRCLE8[static_cast<std::size_t>(index)];
}

// The exact-class LockedFloor query is guaranteed by Char::buff(name). The
// cast is the port's -fno-rtti stand-in for Java's (LockedFloor) check
// (Goo.cpp precedent).
buffs::LockedFloor* asLockedFloor(const spd::Ref<buffs::Buff>& buff) {
	return static_cast<buffs::LockedFloor*>(buff.get());
}

// Messages.get(this, ...) chain: Object -> Actor -> Char -> Mob -> Pylon.
const messages::MessageClass* pylonMessageClass() {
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
	static const messages::MessageClass kPylonClass{kName, &kMobClass};
	return &kPylonClass;
}

}  // namespace

// Java's instance initializer (:51-67), then the targetNeighbor field
// initializer (:69) -- Java runs both in textual order.
Pylon::Pylon() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.PylonSprite";

	HP = HT =
		Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 80 : 50;

	maxLvl = -2;

	properties_.add(Char::Property::MINIBOSS);
	properties_.add(Char::Property::BOSS_MINION);
	properties_.add(Char::Property::INORGANIC);
	properties_.add(Char::Property::ELECTRIC);
	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::STATIC);

	state = PASSIVE;
	alignment = Alignment::NEUTRAL;

	targetNeighbor = Random::Int(8);
}

const char* Pylon::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:71-133)
bool Pylon::act() {
	levels::Level& level = levelOrThrow("Pylon::act()");

	// char logic
	if (fieldOfView.empty() ||
	    fieldOfView.size() !=
	        static_cast<std::size_t>(level.length())) {
		fieldOfView.assign(static_cast<std::size_t>(level.length()), 0);
	}
	level.updateFieldOfView(*this, fieldOfView);

	throwItems();

	// Java: sprite.hideAlert(); sprite.hideLost();
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->hideAlert();
		static_cast<Char&>(*this).sprite->hideLost();
	}

	// mob logic
	enemy = chooseEnemy();

	enemySeen = enemy != nullptr && enemy->isAlive() &&
	            fieldOfViewAt(*this, enemy->pos, "Pylon::act()") &&
	            enemy->invisible <= 0;
	// end of char/mob logic

	if (alignment == Alignment::NEUTRAL) {
		spend(TICK);
		return true;
	}

	std::vector<int32_t> shockCells;

	shockCells.push_back(pos + circle8At(targetNeighbor, "Pylon::act()"));

	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		shockCells.push_back(pos + circle8At((targetNeighbor + 3) % 8,
		                                     "Pylon::act()"));
		shockCells.push_back(pos + circle8At((targetNeighbor + 5) % 8,
		                                     "Pylon::act()"));
	} else {
		shockCells.push_back(pos + circle8At((targetNeighbor + 4) % 8,
		                                     "Pylon::act()"));
	}

	// Java: sprite.flash();
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->flash();
	}

	bool visible = flagAt(level.heroFOV, pos, "Pylon::act(): heroFOV");
	for (const int32_t cell : shockCells) {
		if (flagAt(level.heroFOV, cell, "Pylon::act(): heroFOV")) {
			visible = true;
		}
	}

	if (visible) {
		for (const int32_t cell : shockCells) {
			// Java: sprite.parent.add(new Lightning(sprite.center(),
			//       DungeonTilemap.raisedTileCenterToWorld(cell), null));
			if (static_cast<Char&>(*this).sprite != nullptr &&
			    static_cast<Char&>(*this).sprite->parent != nullptr) {
				static_cast<Char&>(*this).sprite->parent->add(
					spd::makeRef<effects::Lightning>(
						static_cast<Char&>(*this).sprite->center(),
						tiles::DungeonTilemap::raisedTileCenterToWorld(cell),
						spd::Ref<watabou::utils::Callback>()));
			}
			// Java: CellEmitter.get(cell).burst(SparkParticle.FACTORY, 3);
			watabou::noosa::particles::Emitter* const emitter =
				effects::CellEmitter::get(cell);
			if (emitter != nullptr) {
				emitter->burst(effects::particles::SparkParticle::FACTORY, 3);
			}
		}
		// Java: Sample.INSTANCE.play( Assets.Sounds.LIGHTNING );
		watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
	}

	for (const int32_t cell : shockCells) {
		shockChar(Actor::findChar(cell));
	}

	targetNeighbor = (targetNeighbor + 1) % 8;

	spend(TICK);

	return true;
}

// Java: private void shockChar(Char ch) (:135-149)
void Pylon::shockChar(Char* ch) {
	(void)kLinkElectricity;
	// Java: !(ch instanceof DM300). DM300 is unported; the exact dotted name
	// is the -fno-rtti class identity, and no instance can exist yet.
	if (ch != nullptr &&
	    std::strcmp(ch->javaClassName(), kDM300) != 0) {
		// Java: ch.sprite.flash();
		if (ch->sprite != nullptr) {
			ch->sprite->flash();
		}
		// Java: ch.damage(Random.NormalIntRange(10, 20), new Electricity());
		// Electricity is a Blob, not a Buff/Char, so the DamageSource token
		// carries only its dotted class name (Char.h's Object seam).
		ch->damage(Random::NormalIntRange(10, 20),
		           Char::DamageSource(kElectricity));

		if (ch == Dungeon::heroChar()) {
			Statistics::qualifiedForBossChallengeBadge = false;
			if (Statistics::bossScores.size() <
			    static_cast<std::size_t>(3)) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Pylon::shockChar(): bossScores length %d",
					static_cast<int>(Statistics::bossScores.size()));
			}
			Statistics::bossScores[2] -= 100;
			if (!ch->isAlive()) {
				// Java: Dungeon.fail(DM300.class);
				//       GLog.n(Messages.get(Electricity.class, "ondeath"));
				Dungeon::fail(spd::findClass(kDM300));
				utils::GLog::n(messages::Messages::get(&kMsgElectricityClass,
				                                      "ondeath"));
			}
		}
	}
}

// Java: public void activate() (:151-155)
void Pylon::activate() {
	alignment = Alignment::ENEMY;
	state = HUNTING;  // so allies know to attack it
	// Java: ((PylonSprite) sprite).activate();
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<sprites::PylonSprite*>(static_cast<Char&>(*this).sprite)
			->activate();
	}
}

// Java: @Override public void beckon(int cell) (:164-167) -- do nothing.
// C++ SHADOW, NOT AN OVERRIDE: frozen Mob.h declares beckon() non-virtual.
void Pylon::beckon(int32_t cell) {
	(void)cell;
}

// Java: @Override public String description() (:169-176)
spd::String Pylon::description() {
	if (alignment == Alignment::NEUTRAL) {
		return messages::Messages::get(pylonMessageClass(), "desc_inactive");
	}
	return messages::Messages::get(pylonMessageClass(), "desc_active");
}

// Java: @Override public boolean interact(Char c) (:178-181) -- return true.
bool Pylon::interact(Char* c) {
	(void)c;
	return true;
}

// Java: @Override public boolean add(Buff buff) (:183-190)
bool Pylon::add(const spd::Ref<buffs::Buff>& buff) {
	// immune to all buffs/debuffs when inactive
	if (alignment != Alignment::NEUTRAL) {
		return Mob::add(buff);
	}
	return false;
}

// Java: @Override public boolean isInvulnerable(Class effect) (:192-196)
bool Pylon::isInvulnerable(const char* effect) {
	// immune to damage when inactive
	return alignment == Alignment::NEUTRAL || Mob::isInvulnerable(effect);
}

// Java: @Override public void damage(int dmg, Object src) (:198-211)
void Pylon::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)kLinkLockedFloor;
	if (dmg >= 15) {
		// takes 15/16/17/18/19/20 dmg at 15/17/20/24/29/36 incoming dmg
		dmg = 14 + static_cast<int32_t>(std::sqrt(
			             8.0 * static_cast<double>(dmg - 14) + 1.0) -
		                                 1.0) /
		                 2;
	}

	// Java: LockedFloor lock = Dungeon.hero.buff(LockedFloor.class);
	// A hero-owned buff query: with no hero Java has nothing to query (the
	// Mob.h headless policy, same as Goo::damage).
	if (Char* const hero = Dungeon::heroChar()) {
		if (const spd::Ref<buffs::Buff> lock = hero->buff(kLockedFloor)) {
			if (!isImmune(src) && !isInvulnerable(src.className)) {
				if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
					asLockedFloor(lock)->addTime(
						static_cast<float>(dmg) / 2.0f);
				} else {
					asLockedFloor(lock)->addTime(static_cast<float>(dmg));
				}
			}
		}
	}
	Mob::damage(dmg, src);
}

// Java: @Override public void die(Object cause) (:213-217)
void Pylon::die() {
	Mob::die();

	levels::Level& level = levelOrThrow("Pylon::die()");
	// Java: ((CavesBossLevel)Dungeon.level).eliminatePylon();
	if (std::strcmp(level.javaClassName(), kCavesBossLevel) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"Pylon::die(): Dungeon.level is %s, not CavesBossLevel "
			"(Pylon.java:216 casts)",
			level.javaClassName());
	}
	static_cast<levels::CavesBossLevel&>(level).eliminatePylon();
}

// Java: @Override public void storeInBundle(Bundle bundle) (:222-227)
void Pylon::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putEnum(ALIGNMENT, kAlignmentNames, static_cast<int>(alignment));
	bundle.putInt(TARGET_NEIGHBOUR, targetNeighbor);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:229-234)
void Pylon::restoreFromBundle(spd::Bundle& bundle) {
	// Java restores alignment BEFORE super (Mob does not touch it) and
	// targetNeighbour after.
	alignment = static_cast<Alignment>(bundle.getEnum(
		ALIGNMENT, kAlignmentNames,
		static_cast<int>(sizeof(kAlignmentNames) / sizeof(kAlignmentNames[0]))));
	Mob::restoreFromBundle(bundle);
	targetNeighbor = bundle.getInt(TARGET_NEIGHBOUR);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
