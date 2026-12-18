// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.sprites.ItemSprite (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   ItemSprite.java (418 lines)
//
// WHAT IS PORTED: the sprite state and behaviour that does not need the GL
// script objects -- SIZE/DROP_INTERVAL, heap wiring (link/place/drop), the
// view() family, frame()/glow(), update()'s drop physics and glowing pulse,
// kill()/revive(), the shadow matrix, and the nested Glowing colour holder.
//
// DEVIATIONS (forced by the C++ port, documented rather than hidden):
//  * Assets.Sprites.ITEMS is not ported (Assets is another batch). The
//    texture comes from ItemSpriteSheet::init(); before it the sprite has no
//    texture and draws nothing, exactly like Image with a null texture.
//  * Item.emitter() IS ported (items/Item.h) and returns a raw pointer, so
//    view(Item) adopts the fresh Emitter in emitterOwned_ and adds it to the
//    sprite's parent group, mirroring Java's parent.add ownership. Item.
//    glowing() is passed to glow(), so the glow pulse below runs for glowing
//    items.
//  * The gold burst in drop() (CellEmitter, Speck, Assets.Sounds.GOLD) and
//    the landing sounds/ripple in update() (Sample, Assets.Sounds,
//    GameScene.ripple) have no ported types; the branches are omitted with
//    the Java line ranges at the call sites. The pure state changes around
//    them are kept.
//  * Java's `public void visible(boolean)` is `setVisible`: Gizmo already has
//    a `visible` FIELD and C++ cannot have both spellings.
//  * Java's @Override revive()/copy()/updateMatrix() cannot override in C++:
//    Gizmo::revive, Image::copy and Visual::updateMatrix are not virtual.
//    The ItemSprite versions HIDE the base ones; draw() calls updateMatrix()
//    explicitly, and normal calls through an ItemSprite* match Java. copy()'s
//    `instanceof ItemSprite` branch cannot run through Image& without RTTI,
//    so the typed copy(const ItemSprite&) overload carries the glow instead.
//  * The shadow pass is drawn through the software Renderer (same quad, same
//    black lighting, same shadow matrix); Java's Vertexbuffer/NoosaScript
//    caching fields (`dirty`, `buffer`, `verticesBuffer`) have no C++
//    equivalent and stay inside Renderer.
//  * `synchronized` is dropped: the port is single-threaded.
//
// OWNERSHIP: `heap` is a non-owning borrow (Level owns heaps, and Heap::sprite
// is the matching borrow back), `glowing` borrows the colour object (Java's
// item subclasses keep them in static fields; the port's Item.cpp registry
// does the same), and `emitter` is a non-owning mirror of the Emitter that
// `emitterOwned_` keeps alive (shared with the parent Group once attached).
// None is deleted directly here.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Transform2D.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {

// The particle emitter, forward-declared in its package: the header only
// names it through pointers and shared_ptr (ItemSprite.cpp includes
// particles/Emitter.h for the complete type).
namespace watabou {
namespace noosa {
namespace particles {
class Emitter;
}  // namespace particles
}  // namespace noosa
}  // namespace watabou

namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Heap;
class Item;
}

namespace sprites {

class ItemSprite : public watabou::noosa::MovieClip {
public:
	// Java (:53): public static final int SIZE = 16;
	static constexpr int SIZE = 16;

	// Java (:395-417): the glowing colour holder. Java's fields are int
	// color and the four floats; the constructors split the colour exactly
	// like the Java code (including the unmasked red shift).
	class Glowing {
	public:
		int32_t color;
		float red;
		float green;
		float blue;
		float period;

		explicit Glowing(int32_t color);
		Glowing(int32_t color, float period);
	};

	// Java (:78-100).
	ItemSprite();
	explicit ItemSprite(items::Heap* heap);
	explicit ItemSprite(items::Item* item);
	explicit ItemSprite(int image);
	ItemSprite(int image, const Glowing* glowing);

	// Java (:57): public Heap heap; -- non-owning borrow, see the header note.
	items::Heap* heap = nullptr;

	// Java (:102-112).
	void link();
	void link(items::Heap* heapArg);

	// Java (:114-127): @Override public void revive().
	void revive() override;

	// Java (:129-137): @Override public void copy(Image other). The Java body
	// copies the Image state and, for an ItemSprite, propagates its glow. C++
	// has no RTTI, so the Image overload keeps only the super.copy() half; the
	// typed ItemSprite overload below is the instanceof branch. Catalog grids
	// should keep their entry icon typed as ItemSprite and call it.
	void copy(const watabou::noosa::Image& other);
	void copy(const ItemSprite& other);

	// Java (:139-145): public void visible(boolean value) -- renamed, see the
	// header note.
	void setVisible(bool value);

	// Java (:147-161).
	watabou::utils::PointF worldToCamera(int cell);
	void place(int p);

	// Java (:163-199). drop() is virtual because DiscardedItemSprite overrides
	// it (Java methods are virtual by default).
	virtual void drop();
	void drop(int from);

	// Java (:201-247).
	ItemSprite& view(items::Item* item);
	ItemSprite& view(items::Heap* heapArg);
	ItemSprite& view(int image, const Glowing* glowingArg);

	// Java (:249-257): public void frame( int image ). The using-declaration
	// keeps Image's frame(RectF)/frame(int,int,int,int)/frame() overloads
	// visible, which Java gets for free.
	using watabou::noosa::Image::frame;
	void frame(int image);

	// Java (:259-262): public synchronized void glow( Glowing glowing )
	void glow(const Glowing* glowingArg);

	// Port-only accessor (Java has no getter): the current glow, or null. The
	// pointer is borrowed, exactly like the field.
	const Glowing* glowing() const;

	// Java (:264-272).
	void kill() override;

	// Java (:286-320): @Override public void draw().
	void draw() override;

	// Java (:322-385): @Override public synchronized void update().
	void update() override;

	// Java (:387-393): public static int pick( int index, int x, int y )
	static int pick(int index, int x, int y);

protected:
	// Java (:62): protected Emitter emitter;
	// Non-owning mirror of the item Emitter; the strong reference lives in
	// emitterOwned_ so that Group::add can take a Ref.
	watabou::noosa::particles::Emitter* emitter = nullptr;

	// Java (:69): protected float perspectiveRaise = 5 / 16f;
	float perspectiveRaise = 5 / 16.0f;

	// Java (:73-76): protected shadow state.
	bool renderShadow = false;
	float shadowWidth = 1.0f;
	float shadowHeight = 0.25f;
	float shadowOffset = 0.5f;

	// Java (:276-284): @Override protected void updateMatrix().
	// Visual::updateMatrix is NOT virtual in C++, so this hides it; draw()
	// calls it explicitly before painting the shadow.
	void updateMatrix();

private:
	// Java (:59): private Glowing glowing;
	const Glowing* glowing_ = nullptr;

	// Port-only: the strong reference for the item Emitter attached by
	// view(Item). Java leaves it to the parent Group and the GC; C++ names an
	// owner. Shared with the parent group after add(), released on the next
	// view()/revive()/kill()/setVisible(false).
	spd::Ref<watabou::noosa::particles::Emitter> emitterOwned_;

	// Java (:63-64): private float phase; private boolean glowUp;
	float phase = 0;
	bool glowUp = false;

	// Java (:66): private float dropInterval;
	float dropInterval = 0;

	// Java (:55): private static final float DROP_INTERVAL = 0.4f;
	static constexpr float DROP_INTERVAL = 0.4f;

	// Java (:274): private float[] shadowMatrix = new float[16];
	watabou::noosa::Transform2D shadowMatrix_;
};

}  // namespace sprites
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
