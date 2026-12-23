// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// ArcaneBomb (SPN v4.0.3), implementation. ArcaneBomb.h owns the port's
// scope, the dispatch notes and the VFX omissions; bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/ArcaneBomb.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GooParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

namespace {

namespace wutils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb";
const char* const kFuseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb$"
	"ArcaneBombFuse";

// Java dereferences Dungeon.level directly (ArcaneBomb.java:64).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: `ch == Dungeon.hero` (ArcaneBomb.java:82).
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

}  // namespace

// Java's instance initializer (:42-44) only assigns the sprite image.
ArcaneBomb::ArcaneBomb() = default;

// Java (:47).
bool ArcaneBomb::explodesDestructively() {
	return false;
}

// Java (:52).
int32_t ArcaneBomb::explosionRange() {
	return 2;
}

// Java (:57).
spd::Ref<Bomb::Fuse> ArcaneBomb::createFuse() {
	return spd::makeRef<ArcaneBombFuse>();
}

// Java (:62).
void ArcaneBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:63) -- non-destructive, so the shared body
	// only snuffs the fuse.
	Bomb::explode(cell);

	levels::Level& level = requireLevel("ArcaneBomb::explode");

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange() ); (:67)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange());

	std::vector<actors::Char*> affected;
	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}
		// Java: CellEmitter.get(i).burst(ElmoParticle.FACTORY, 10); -- VFX.
		// Java: Char ch = Actor.findChar(i);
		//       if (ch != null) affected.add(ch); (:69-75)
		actors::Char* const ch = actors::Actor::findChar(i);
		if (ch != nullptr) {
			affected.push_back(ch);
		}
	}

	for (actors::Char* const ch : affected) {
		// Java: int damage = Math.round(Random.NormalIntRange(
		//           4 + Dungeon.scalingDepth(),
		//           12 + 3*Dungeon.scalingDepth() ));
		//       ch.damage(damage, this); (:80-81)
		// NormalIntRange already returns an int, so Java's Math.round is the
		// identity; the hit is NOT reduced by drRoll (armor is pierced).
		const int32_t damage = wutils::Random::NormalIntRange(
			4 + Dungeon::scalingDepth(), 12 + 3 * Dungeon::scalingDepth());
		ch->damage(damage, actors::Char::DamageSource(javaClassName()));

		// Java: if (ch == Dungeon.hero && !ch.isAlive()) {
		//           Badges.validateDeathFromFriendlyMagic();
		//           Dungeon.fail(this); } (:82-85)
		if (isDungeonHero(*ch) && !ch->isAlive()) {
			Badges::validateDeathFromFriendlyMagic();
			Dungeon::fail(spd::findClass(javaClassName()));
		}
	}
}

// Java (:90).
int ArcaneBomb::value() {
	// Java: quantity * (20 + 30) -- the prices of ingredients.
	return quantity() * (20 + 30);
}

const char* ArcaneBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* ArcaneBomb::staticMessageClass() {
	static const messages::MessageClass kArcaneBombClass{
		kName, Bomb::staticMessageClass()};
	return &kArcaneBombClass;
}

const messages::MessageClass* ArcaneBomb::messageClass() const {
	return staticMessageClass();
}

bool ArcaneBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// ArcaneBomb::ArcaneBombFuse (Java :96-141)
// ---------------------------------------------------------------------------

// Java (:104-129): the anonymous Actor that pours the goo warning one turn
// later, so a game being loaded has its scene set up first. Java's inner class
// captures the outer fuse (and with it gooWarnEmitters) and the Bomb; the port
// spells those captures as members, holding the fuse through a Ref exactly
// like Java's implicit strong outer reference.
class ArcaneBomb::ArcaneBombFuse::GooWarnActor
	: public actors::Actor,
	  public std::enable_shared_from_this<GooWarnActor> {
public:
	GooWarnActor(ArcaneBomb& bomb, spd::Ref<ArcaneBombFuse> fuse)
	    : bomb_(&bomb), fuse_(std::move(fuse)) {
		// Java: { actPriority = VFX_PRIO; }
		actPriority_ = actors::Actor::VFX_PRIO;
	}

	const char* javaClassName() const override {
		// Java's anonymous class binary name; never saved.
		return "com.shatteredpixel.shatteredpixeldungeon.items.bombs."
		       "ArcaneBomb$ArcaneBombFuse$1";
	}

protected:
	// Java (:106-128): @Override protected boolean act().
	bool act() override {
		levels::Level& level = requireLevel("ArcaneBomb$GooWarnActor::act");

		// Java: int bombPos = -1;
		//       for (Heap heap : Dungeon.level.heaps.valueList())
		//           if (heap.items.contains(bomb)) bombPos = heap.pos;
		int bombPos = -1;
		for (const spd::Ref<Heap>& heap : level.heaps.valueList()) {
			if (heap == nullptr) {
				continue;
			}
			for (const spd::Ref<Item>& item : heap->items) {
				if (item.get() == bomb_) {
					bombPos = heap->pos;
				}
			}
		}

		if (bombPos != -1) {
			// Java: PathFinder.buildDistanceMap(bombPos,
			//           BArray.not(Dungeon.level.solid, null),
			//           bomb.explosionRange());
			wutils::BoolArray passable = wutils::BArray::not_(level.solid);
			wutils::PathFinder::buildDistanceMap(bombPos, passable,
			                                    bomb_->explosionRange());

			// Java: Emitter e = CellEmitter.get(i);
			//       if (e != null) { e.pour(GooParticle.FACTORY, 0.03f);
			//                        gooWarnEmitters.add(e); }
			const std::vector<int32_t>& distance = wutils::PathFinder::distance;
			for (int i = 0; i < static_cast<int>(distance.size()); i++) {
				if (distance[static_cast<size_t>(i)] >=
				    spd::Integer::MAX_VALUE) {
					continue;
				}
				watabou::noosa::particles::Emitter* const e =
					effects::CellEmitter::get(i);
				if (e != nullptr) {
					e->pour(effects::GooParticle::FACTORY, 0.03f);
					fuse_->gooWarnEmitters_.push_back(e);
				}
			}
		}

		// Java: Actor.remove(this); return true;
		actors::Actor::remove(shared_from_this());
		return true;
	}

private:
	ArcaneBomb* bomb_;
	spd::Ref<ArcaneBombFuse> fuse_;
};

// Java (:102-131). Real override of the virtual Fuse::ignite: Bomb::onThrow
// and Bomb::restoreFromBundle call it through a Fuse, so the goo warning is
// poured in the live path.
Bomb::Fuse& ArcaneBomb::ArcaneBombFuse::ignite(Bomb& bomb) {
	Bomb::Fuse::ignite(bomb);

	// Java's actor calls bomb.explosionRange() (protected in Bomb; Java's
	// same-package access allows it). A C++ nested class may only reach a
	// protected member through an object of the derived class, so the port
	// uses the public ArcaneBomb override after a guarded downcast.
	//
	// The refusal stays as a defensive precondition check rather than a
	// live-path branch: ArcaneBomb::createFuse is the only producer of this
	// fuse, and every live ignite pairs it with its own ArcaneBomb
	// (Bomb::onThrow, Bomb::restoreFromBundle). ignite(Bomb&) is public, so
	// a mismatched pair is still representable in C++ and must not be UB.
	if (!bomb.isInstanceOf(kName)) {
		unportedMethod(
			"ArcaneBomb$ArcaneBombFuse::ignite",
			"a Bomb::explosionRange() accessor on the public surface (the "
			"port's nested class cannot reach Bomb's protected member)");
	}

	const spd::Ref<ArcaneBombFuse> self =
		std::static_pointer_cast<ArcaneBombFuse>(shared_from_this());
	actors::Actor::add(spd::makeRef<GooWarnActor>(
		static_cast<ArcaneBomb&>(bomb), self));
	return *this;
}

// Java (:133-140). Real override of the virtual Fuse::snuff: Bomb::doPickUp
// and Bomb::explode reach it through a Fuse.
void ArcaneBomb::ArcaneBombFuse::snuff() {
	Bomb::Fuse::snuff();
	// Java: for (Emitter e : gooWarnEmitters) e.on = false;
	//       gooWarnEmitters.clear();
	for (watabou::noosa::particles::Emitter* const e : gooWarnEmitters_) {
		e->on = false;
	}
	gooWarnEmitters_.clear();
}

const char* ArcaneBomb::ArcaneBombFuse::javaClassName() const {
	return kFuseName;
}

namespace {

const bool kRegisteredArcaneBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb",
	ArcaneBomb);
const bool kRegisteredArcaneBombFuse = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb$"
	"ArcaneBombFuse",
	ArcaneBomb::ArcaneBombFuse);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
