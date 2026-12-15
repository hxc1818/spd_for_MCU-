// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// Noisemaker (SPN v4.0.3), implementation. Noisemaker.h owns the port's
// scope, the seams and the shadow notes; the bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Noisemaker.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Noisemaker";
const char* const kFuseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Noisemaker$"
	"NoisemakerFuse";

// Java: private static final String LEFT = "left"; (:141)
//       private static final String TRIGGERED = "triggered"; (:142)
const char* const kLeft = "left";
const char* const kTriggered = "triggered";

// Java dereferences Dungeon.level directly (Noisemaker.java:75).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: heap.items.contains(bomb) -- identity for Items (no equals override).
bool heapHolds(Heap& heap, const Item& item) {
	for (const spd::Ref<Item>& other : heap.items) {
		if (other.get() == &item) {
			return true;
		}
	}
	return false;
}

}  // namespace

// Java's instance initializer (:38-40) only assigns the sprite image.
Noisemaker::Noisemaker() = default;

// Java (:43).
int32_t Noisemaker::explosionRange() {
	return 2;
}

// Java (:48).
spd::Ref<Bomb::Fuse> Noisemaker::createFuse() {
	const spd::Ref<NoisemakerFuse> f = spd::makeRef<NoisemakerFuse>();
	// Bind the fuse's own bomb pointer: Fuse's field is private in the port
	// (see the header note).
	f->bomb = this;
	return f;
}

// Java (:53-59).
bool Noisemaker::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	// Java: if (fuse instanceof NoisemakerFuse &&
	//           ((NoisemakerFuse) fuse).triggered) return false;
	// No subclass of NoisemakerFuse exists, so the exact class-name test is
	// Java's instanceof.
	if (fuse != nullptr &&
	    std::strcmp(fuse->javaClassName(), kFuseName) == 0 &&
	    static_cast<NoisemakerFuse*>(fuse.get())->triggered) {
		return false;
	}
	return Bomb::doPickUp(hero, pos);
}

// Not overridden in Java: after the base restore rebuilt the saved fuse
// through the registry, the port must rebind the fuse's bomb pointer.
void Noisemaker::restoreFromBundle(spd::Bundle& bundle) {
	Bomb::restoreFromBundle(bundle);
	if (fuse != nullptr &&
	    std::strcmp(fuse->javaClassName(), kFuseName) == 0) {
		static_cast<NoisemakerFuse*>(fuse.get())->bomb = this;
	}
}

// Java (:160).
int Noisemaker::value() {
	// Java: quantity * (20 + 40) -- the prices of ingredients.
	return quantity() * (20 + 40);
}

const char* Noisemaker::javaClassName() const {
	return kName;
}

const messages::MessageClass* Noisemaker::staticMessageClass() {
	static const messages::MessageClass kNoisemakerClass{
		kName, Bomb::staticMessageClass()};
	return &kNoisemakerClass;
}

const messages::MessageClass* Noisemaker::messageClass() const {
	return staticMessageClass();
}

bool Noisemaker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Noisemaker::NoisemakerFuse (Java :62-158)
// ---------------------------------------------------------------------------

Noisemaker::NoisemakerFuse::NoisemakerFuse() = default;

// Java (:69-119). The first branch reproduces Fuse::act() because Java's
// super.act() dispatched trigger() to this class's override, while C++'s
// Fuse::trigger is non-virtual (see the header note).
bool Noisemaker::NoisemakerFuse::act() {
	// Pin this fuse for the whole act (Bomb::Fuse::act's reason): the act can
	// clear the last owning Ref.
	const spd::Ref<NoisemakerFuse> self =
		std::static_pointer_cast<NoisemakerFuse>(shared_from_this());
	(void)self;

	if (!triggered) {
		// Java: return super.act(); (:71)
		if (bomb == nullptr || bomb->fuse.get() != this) {
			snuff();
			return true;
		}
		levels::Level& level = requireLevel("NoisemakerFuse::act");
		for (const spd::Ref<Heap>& heap : level.heaps.valueList()) {
			if (heap != nullptr && heapHolds(*heap, *bomb)) {
				// Java's virtual dispatch reached NoisemakerFuse::trigger,
				// which only arms the alarm on the first trigger.
				trigger(*heap);
				return true;
			}
		}
		bomb->fuse = nullptr;
		snuff();
		return true;
	}

	// Java: for (Heap heap : Dungeon.level.heaps.valueList())
	//           if (heap.items.contains(bomb)) { ... return true; } (:75-118)
	if (bomb == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Noisemaker$NoisemakerFuse::act: no bomb is bound "
			"(Noisemaker.java:79)");
	}
	levels::Level& level = requireLevel("NoisemakerFuse::act");
	for (const spd::Ref<Heap>& heap : level.heaps.valueList()) {
		if (heap == nullptr || !heapHolds(*heap, *bomb)) {
			continue;
		}

		// Java: if (bomb.fuse != this) { trigger(heap); } (:79-81)
		if (bomb->fuse.get() != this) {
			trigger(*heap);
		} else if (actors::Actor::findChar(heap->pos) != nullptr) {
			// Java: heap.items.remove(bomb);
			//       if (heap.items.isEmpty()) heap.destroy();
			//       trigger(heap); (:83-91)
			// Fuse::trigger refuses an already-emptied heap, so the port lets
			// its Heap::remove do the same removal and empty-heap destroy.
			trigger(*heap);
		} else {
			// Java: spend(TICK); left--;
			//       if (left <= 0) { ...alert...; left = 6; } (:94-112)
			spend(TICK);
			left--;
			if (left <= 0) {
				// CellEmitter/Speck + Sample ALERT -- pure VFX/audio.
				// Java: for (Mob mob : Dungeon.level.mobs.toArray(new
				//       Mob[0])) mob.beckon(heap.pos);
				const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobs =
					level.mobs.toArray();
				for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
					mob->beckon(heap->pos);
				}
				left = 6;
			}
		}
		return true;
	}

	// Java: bomb.fuse = null; Actor.remove(this); return true; (:115-118)
	bomb->fuse = nullptr;
	actors::Actor::remove(shared_from_this());
	return true;
}

// Java (:123-129). C++ SHADOW of the non-virtual Fuse::trigger.
void Noisemaker::NoisemakerFuse::trigger(Heap& heap) {
	if (!triggered) {
		// First trigger sets the alarm mechanism.
		triggered = true;
	} else {
		// Second trigger explodes.
		Fuse::trigger(heap);
	}
}

// Java (:132-139). C++ SHADOW of the non-virtual Fuse::freeze (see the header
// note): Heap::freeze(), which holds a Fuse, runs the base version.
bool Noisemaker::NoisemakerFuse::freeze() {
	if (!triggered) {
		return Fuse::freeze();
	}
	// Noisemakers cannot have their fuse snuffed once triggered.
	return false;
}

// Java (:145-150).
void Noisemaker::NoisemakerFuse::storeInBundle(spd::Bundle& bundle) const {
	actors::Actor::storeInBundle(bundle);
	bundle.putInt(kLeft, left);
	bundle.putBool(kTriggered, triggered);
}

// Java (:152-157).
void Noisemaker::NoisemakerFuse::restoreFromBundle(spd::Bundle& bundle) {
	actors::Actor::restoreFromBundle(bundle);
	left = bundle.getInt(kLeft);
	triggered = bundle.getBoolean(kTriggered);
}

const char* Noisemaker::NoisemakerFuse::javaClassName() const {
	return kFuseName;
}

namespace {

const bool kRegisteredNoisemaker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Noisemaker",
	Noisemaker);
const bool kRegisteredNoisemakerFuse = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Noisemaker$"
	"NoisemakerFuse",
	Noisemaker::NoisemakerFuse);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
