// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfFireblast (SPN v4.0.3), implementation. WandOfFireblast.h owns the
// port's scope, its seams and its loud stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfFireblast.h"

#include <cmath>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

namespace {

namespace wu = ::spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFireblast";
const char* const kWildMagicTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic$WildMagicTracker";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

// Java dereferences Dungeon.level directly (map/flamable/heaps/...): a null
// level is its NullPointerException. The Ooze/Burning rule.
levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; C++ would be UB.
bool flagAt(const wu::BoolArray& a, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

// The registry entry Fire is registered under (Fire.cpp).
const spd::Class* fireClass() {
	const spd::Class* const cls = spd::findClass(kFire);
	if (cls == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfFireblast: Fire is not registered; cannot seed the blob");
	}
	return cls;
}

// The static-archive linkage anchors (mandatory-rule 6). Each class below is
// named only through a dotted string and a template/registry call, so without
// an out-of-line reference the linker could drop its .obj and its
// SPD_REGISTER_CLASS initializer. Constructing one in a never-called thunk
// names the constructor and vtable; the volatile read in the caller keeps it.
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};
spd::Ref<actors::buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<actors::buffs::Burning>();
};
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};
spd::Ref<actors::buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<actors::buffs::Paralysis>();
};

// Java: GameScene.add( Blob.seed( cell, amount, Fire.class ) ); (:111)
// GameScene.add is Actor.add plus the blob sprite; the sprite half is guarded
// when a scene exists (the headless build has none), the Burning act() rule.
void seedFire(int32_t cell, int32_t amount) {
	const spd::Ref<actors::blobs::Blob> fire =
		actors::blobs::Blob::seed(cell, amount, fireClass());
	if (!fire) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfFireblast::onZap: Blob.seed returned null (Fire is not "
			"constructible)");
	}
	actors::Actor::add(fire);
	// Linker anchor, not a call: see kLinkFire.
	(void)kLinkFire;
	if (scenes::GameScene::scene != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"WandOfFireblast::onZap: GameScene::addBlobSprite is not ported "
			"(GameScene.java:1147-1152)");
	}
}

}  // namespace

// Java (:58-63) and Wand's field initializers. image is an unported asset id;
// collisionProperties is the protected Wand field (int collisionProperties(int)
// is the method that reads it).
WandOfFireblast::WandOfFireblast() {
	image_ = sprites::ItemSpriteSheet::WAND_FIREBOLT;
	collisionProperties_ = mechanics::Ballistica::WONT_STOP;
}

// Java (:66-68): (1+lvl) * chargesPerCast().
int WandOfFireblast::min(int32_t lvl) {
	return (1 + lvl) * chargesPerCast();
}

// Java (:71-80).
int WandOfFireblast::max(int32_t lvl) {
	switch (chargesPerCast()) {
		case 2:
			return 2 * (4 + 2 * lvl);
		case 3:
			return 3 * (6 + 2 * lvl);
		case 1:
		default:
			return 2 + 2 * lvl;
	}
}

// Java (:251-258).
int WandOfFireblast::chargesPerCast() {
	// WildMagic has no port; its tracker is checked by dotted name, exactly
	// like Wand.cpp's buffedLvl().
	if (cursed ||
	    (charger != nullptr && charger->target != nullptr &&
	     charger->target->buff(kWildMagicTracker) != nullptr)) {
		return 1;
	}
	// consumes 30% of current charges, rounded up, min 1, max 3.
	const int fromCharges = static_cast<int>(
		std::ceil(static_cast<float>(curCharges) * 0.3f));
	return static_cast<int>(
		wu::GameMath::gate(1.0f, static_cast<float>(fromCharges), 3.0f));
}

// Java (:85-154), the full body.
void WandOfFireblast::onZap(const mechanics::Ballistica& bolt) {
	if (!cone.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfFireblast::onZap: cone is null (Java NPE'd at "
			"cone.cells, WandOfFireblast.java:89)");
	}
	if (!bolt.sourcePos.has_value() || !bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfFireblast::onZap: bolt sourcePos/collisionPos is null");
	}

	levels::Level& level = requireLevel("WandOfFireblast::onZap");
	const int32_t sourcePos = *bolt.sourcePos;
	const int32_t collisionPos = *bolt.collisionPos;
	const int32_t charges = chargesPerCast();

	spd::ArrayList<actors::Char*> affectedChars;
	spd::ArrayList<int32_t> adjacentCells;

	for (const int32_t cell : cone->cells) {
		// ignore caster cell
		if (cell == sourcePos) {
			continue;
		}

		// knock doors open
		if (level.map[static_cast<size_t>(cell)] == levels::Terrain::DOOR) {
			levels::Level::set(cell, levels::Terrain::OPEN_DOOR);
			scenes::GameScene::updateMap(cell);
		}

		// only ignite cells directly near caster if they are flammable or
		// solid
		if (level.adjacent(sourcePos, cell) &&
		    !(flagAt(level.flamable, cell, "WandOfFireblast::onZap(flamable)") ||
		      flagAt(level.solid, cell, "WandOfFireblast::onZap(solid)"))) {
			adjacentCells.add(cell);
			// do burn any heaps located here though
			if (level.heaps.containsKey(cell)) {
				level.heaps.get(cell)->burn();
			}
		} else {
			seedFire(cell, 1 + charges);
		}

		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch != nullptr) {
			affectedChars.add(ch);
		}
	}

	// if the wand was shot right at a wall
	if (cone->cells.isEmpty()) {
		adjacentCells.add(sourcePos);
	}

	// ignite cells that share a side with an adjacent cell, are flammable,
	// and are closer to the collision pos. This prevents short-range casts
	// not igniting barricades or bookshelves.
	for (const int32_t cell : adjacentCells) {
		for (const int32_t i : wu::PathFinder::NEIGHBOURS8) {
			const int32_t neighbour = cell + i;
			if (level.trueDistance(neighbour, collisionPos) <
			        level.trueDistance(cell, collisionPos) &&
			    flagAt(level.flamable, neighbour,
			           "WandOfFireblast::onZap(flamable neighbour)") &&
			    actors::blobs::Blob::volumeAt(neighbour, fireClass()) == 0) {
				seedFire(neighbour, 1 + charges);
			}
		}
	}

	for (actors::Char* const ch : affectedChars) {
		wandProc(*ch, charges);
		ch->damage(damageRoll(), actors::Char::DamageSource(kName));
		if (ch->isActive()) {
			applyBurnEffects(*ch, charges);
		}
	}
}

// Java (:137-153). The target must be Ref-owned for Buff::affect (Java's GC
// reference is the port's shared_ptr, Buff.h's ownership note).
void WandOfFireblast::applyBurnEffects(actors::Char& ch, int32_t charges) {
	const spd::Ref<actors::Char> target = ch.weak_from_this().lock();
	if (!target) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfFireblast::applyBurnEffects: unmanaged Char (%s); "
			"Buff::affect needs the shared reference Java's GC always had",
			ch.javaClassName());
	}

	actors::buffs::Buff::affect<actors::buffs::Burning>(target, kBurning)
		->reignite(ch);

	switch (charges) {
		case 1:
			break;  // no effects
		case 2:
			actors::buffs::Buff::affect<actors::buffs::Cripple>(
				target, kCripple, 4.0f);
			break;
		case 3:
			actors::buffs::Buff::affect<actors::buffs::Paralysis>(
				target, kParalysis, 4.0f);
			break;
		default:
			break;
	}

	// Linker anchors, not calls: see the thunks above.
	(void)kLinkBurning;
	(void)kLinkCripple;
	(void)kLinkParalysis;
}

// Java (:160-176), the loop before the Wand.procChanceMultiplier() product.
float WandOfFireblast::procChanceFor(actors::Char& defender) {
	float procChance = 0.0f;
	for (const int32_t i : wu::PathFinder::NEIGHBOURS9) {
		// +25% proc chance per burning char within 3x3 of the target
		// (this includes the attacker and defender).
		actors::Char* const ch = actors::Actor::findChar(defender.pos + i);
		if (ch != nullptr && ch->buff(kBurning) != nullptr) {
			procChance += 0.25f;
			// otherwise +5% proc chance per burning tile within 3x3.
		} else if (actors::blobs::Blob::volumeAt(defender.pos + i,
		                                        fireClass()) > 0) {
			procChance += 0.05f;
		}
	}
	return spd::Math::min(1.0f, procChance);
}

// Java (:157-212). The stats particles and the SmokeParticle bursts are
// visual-only; everything that changes game state is ported.
void WandOfFireblast::onHit(actors::Char* attacker,
                            actors::Char* defender, int32_t damage) {
	(void)damage;
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfFireblast::onHit: attacker/defender is null");
	}

	float procChance = procChanceFor(*defender);
	procChance *= Wand::procChanceMultiplier(*attacker);

	if (wu::Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		levels::Level& level = requireLevel("WandOfFireblast::onHit");
		const spd::Ref<actors::blobs::Blob> fire =
			level.blobs.get(fireClass());

		// Java: CellEmitter.center(defender.pos).burst(...); -- visual.

		// Explode, dealing damage to enemies in 3x3, and clearing all fire.
		if (fire != nullptr) {
			for (const int32_t i : wu::PathFinder::NEIGHBOURS9) {
				const int32_t cell = defender->pos + i;
				// Java: CellEmitter.get(defender.pos+i).burst(...); -- visual.
				if (actors::blobs::Blob::volumeAt(cell, fireClass()) > 0) {
					level.destroy(cell);
					scenes::GameScene::updateMap(cell);
					fire->clear(cell);
				}

				actors::Char* const ch = actors::Actor::findChar(cell);
				if (ch != nullptr) {
					if (ch->buff(kBurning) != nullptr) {
						ch->buff(kBurning)->detach();
					}
					if (ch->alignment == actors::Char::Alignment::ENEMY) {
						// Damage of a 2-charge zap.
						const int32_t dmg =
							actors::hero::Hero::heroDamageIntRange(
								2 + 2 * buffedLvl(), 8 + 4 * buffedLvl());
						ch->damage(
							spd::Math::round(powerMulti *
							                static_cast<float>(dmg)),
							actors::Char::DamageSource(javaClassName()));
					}
				}
			}
		}

		watabou::noosa::Sample::instance().play(Assets::Sounds::BLAST);
	}
}

// Java (:215-248).
void WandOfFireblast::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	buildCone(bolt);
	// Java also recycles FIRE_CONE MagicMissiles along every cone ray and runs
	// the final bolt to the longest ray's half distance: VFX.
	watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
	watabou::noosa::Sample::instance().play(Assets::Sounds::BURNING);
	if (callback != nullptr) {
		callback->call();
	}
}

// Java (:219-224): the ConeAOE construction from fx().
void WandOfFireblast::buildCone(mechanics::Ballistica bolt) {
	const int32_t charges = chargesPerCast();
	cone.emplace(bolt, static_cast<float>(3 + 2 * charges),
	             static_cast<float>(30 + 20 * charges),
	             mechanics::Ballistica::STOP_TARGET |
	                 mechanics::Ballistica::STOP_SOLID |
	                 mechanics::Ballistica::IGNORE_SOFT_SOLID);
}

// Java (:261-266).
spd::String WandOfFireblast::statsDesc() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "stats_desc",
		                               chargesPerCast(), min(), max());
	}
	return messages::Messages::get(messageClass(), "stats_desc",
	                               chargesPerCast(), min(0), max(0));
}

// Java (:268-271).
spd::String WandOfFireblast::upgradeStat1(int32_t level) {
	return spd::String(std::to_string(1 + level)) + "-" +
	       spd::String(std::to_string(2 + 2 * level));
}

// Java (:273-276).
spd::String WandOfFireblast::upgradeStat2(int32_t level) {
	return spd::String(std::to_string(2 + 2 * level)) + "-" +
	       spd::String(std::to_string(2 * (4 + 2 * level)));
}

// Java (:278-281).
spd::String WandOfFireblast::upgradeStat3(int32_t level) {
	return spd::String(std::to_string(3 + 3 * level)) + "-" +
	       spd::String(std::to_string(3 * (6 + 2 * level)));
}

// Java (:284-291).
void WandOfFireblast::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0xEE7722);
	particle.am = 0.5f;
	particle.setLifespan(0.6f);
	particle.acc.set(0, -40);
	particle.setSize(0.0f, 3.0f);
	particle.shuffleXY(1.5f);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfFireblast::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfFireblast::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfFireblast::messageClass() const {
	return staticMessageClass();
}

bool WandOfFireblast::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredWandOfFireblast = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFireblast",
	WandOfFireblast);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
