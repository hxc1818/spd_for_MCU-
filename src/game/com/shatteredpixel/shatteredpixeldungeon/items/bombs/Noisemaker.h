// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// Noisemaker (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   Noisemaker.java (164 lines)
//
// PORTED:
//   * explosionRange() = 2 (:43);
//   * createFuse() returns the nested NoisemakerFuse (:48);
//   * doPickUp() refuses while the fuse has been triggered (:53-59);
//   * the nested NoisemakerFuse (:62-158): its act() arms on the first
//     trigger instead of exploding, then either detonates when a Char stands
//     on its heap or ticks a 6-turn alarm down that beckons every Mob; its
//     trigger() override, freeze() refusal once triggered, and the
//     "left"/"triggered" save members;
//   * value() = quantity * (20 + 40) (:160-164).
// OMITTED: image = ItemSpriteSheet.NOISEMAKER (asset id), the Speck.SCREAM
//   emitter and the ALERT sound -- pure VFX/audio.
//
// SEAMS (documented at each site in the .cpp):
//   * Fuse::trigger and Fuse::freeze are NON-virtual in the C++ Fuse, so
//     NoisemakerFuse::act() reproduces Fuse::act()'s body (Java's virtual
//     dispatch reached the override on the first trigger), and trigger()/
//     freeze() are C++ SHADOWs: Heap::freeze(), which holds a Fuse, runs the
//     base freeze exactly as the Fuse path runs the base explode.
//   * Fuse's bomb field is private in the C++ port, so NoisemakerFuse keeps
//     its own `bomb` pointer, bound by createFuse() and patched after a
//     bundle restore.
//   * Java removes the bomb from the heap before triggering; Fuse::trigger
//     refuses an already-emptied heap, so the port lets Heap::remove (inside
//     Fuse::trigger) do the same removal and empty-heap destroy.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

class Noisemaker : public Bomb {
public:
	// Java: public static class NoisemakerFuse extends Fuse (:62-158).
	class NoisemakerFuse;

	Noisemaker();
	~Noisemaker() override = default;

	// Java: @Override protected int explosionRange() (:43). Public here for
	// the tests (the Sheep::lifespan rule).
	int32_t explosionRange() override;

	// Java: @Override public boolean doPickUp(Hero hero, int pos) (:53-59).
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) -- not
	// overridden in Java, but the port must rebind the fuse's bomb pointer
	// after the base class restores it (see the header note).
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public int value() (:160-164).
	int value() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected Fuse createFuse() (:48).
	spd::Ref<Fuse> createFuse() override;
};

// Java (:62-158).
class Noisemaker::NoisemakerFuse : public Bomb::Fuse {
public:
	NoisemakerFuse();
	~NoisemakerFuse() override = default;

	// Java: private boolean triggered = false; (:64) / private int left;
	// (:66). Private in Java; public here so the tests and doPickUp() can
	// observe them (the Sheep::lifespan rule).
	bool triggered = false;
	int32_t left = 0;

	// The bomb this fuse belongs to. Java inherits Fuse's protected `bomb`;
	// that field is private in the C++ port (see the header note).
	Bomb* bomb = nullptr;

	// Java: @Override protected boolean act() (:69-119). Public here (the
	// Blob::act rule: Java's protected override stays callable).
	bool act() override;

	// Java: @Override public boolean freeze() (:132-139). C++ SHADOW of the
	// non-virtual Fuse::freeze -- see the header note.
	bool freeze();

	// Java: @Override public void storeInBundle(Bundle) (:145-150) /
	// restoreFromBundle(Bundle) (:152-157).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void trigger(Heap heap) (:123-129).
	// C++ SHADOW of the non-virtual Fuse::trigger -- see the header note.
	void trigger(Heap& heap);
};

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
