// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.sprites.ItemSprite.
// See ItemSprite.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace sprites {

namespace {

// Java: heap.peek() instanceof Gold (ItemSprite.java:179). With no RTTI the
// port asks the item's class chain through Item::isInstanceOf, the same
// contract Heap's content-family branches use.
constexpr const char* GOLD_CLASS_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.items.Gold";

}  // namespace

// Java (:395-417).
ItemSprite::Glowing::Glowing(int32_t colorValue) : Glowing(colorValue, 1.0f) {}

ItemSprite::Glowing::Glowing(int32_t colorValue, float periodValue) {
	color = colorValue;

	// Java: red = (color >> 16) / 255f; -- no mask on red, a Java quirk kept.
	red = static_cast<float>(colorValue >> 16) / 255.0f;
	green = static_cast<float>((colorValue >> 8) & 0xFF) / 255.0f;
	blue = static_cast<float>(colorValue & 0xFF) / 255.0f;

	period = periodValue;
}

// Java (:78-80).
ItemSprite::ItemSprite() : ItemSprite(ItemSpriteSheet::SOMETHING, nullptr) {}

// Java (:82-85).
ItemSprite::ItemSprite(items::Heap* heapArg)
    : watabou::noosa::MovieClip(ItemSpriteSheet::itemsTexture()) {
	view(heapArg);
}

// Java (:87-90).
ItemSprite::ItemSprite(items::Item* itemArg)
    : watabou::noosa::MovieClip(ItemSpriteSheet::itemsTexture()) {
	view(itemArg);
}

// Java (:92-94).
ItemSprite::ItemSprite(int image) : ItemSprite(image, nullptr) {}

// Java (:96-100).
ItemSprite::ItemSprite(int image, const Glowing* glowingArg)
    : watabou::noosa::MovieClip(ItemSpriteSheet::itemsTexture()) {
	view(image, glowingArg);
}

// Java (:102-104).
void ItemSprite::link() {
	link(heap);
}

// Java (:106-112).
void ItemSprite::link(items::Heap* heapArg) {
	SPD_ASSERT(heapArg != nullptr, "ItemSprite::link: null heap");
	if (heapArg == nullptr) return;

	heap = heapArg;
	view(heapArg);
	renderShadow = true;
	visible = heapArg->seen;
	place(heapArg->pos);
}

// Java (:114-127). Gizmo::revive() is virtual now, so this is a real override
// (it was a hide seam before).
void ItemSprite::revive() {
	watabou::noosa::Gizmo::revive();

	speed.set(0);
	acc.set(0);
	dropInterval = 0;

	heap = nullptr;
	if (emitter != nullptr) {
		emitter->killAndErase();
		emitter = nullptr;
	}
	emitterOwned_ = nullptr;
}

// Java (:129-137).
void ItemSprite::copy(const watabou::noosa::Image& other) {
	watabou::noosa::Image::copy(other);
}

// Java (:129-137), the instanceof ItemSprite branch the Image overload cannot
// reach without RTTI.
void ItemSprite::copy(const ItemSprite& other) {
	watabou::noosa::Image::copy(other);
	if (other.glowing_ != nullptr) glow(other.glowing_);
}

// Java (:139-145). Renamed from visible(boolean): Gizmo::visible is a field
// and C++ cannot have a method with the same name.
void ItemSprite::setVisible(bool value) {
	visible = value;
	if (emitter != nullptr && !visible) {
		emitter->killAndErase();
		emitter = nullptr;
		emitterOwned_ = nullptr;
	}
}

// Java (:147-154).
watabou::utils::PointF ItemSprite::worldToCamera(int cell) {
	const levels::Level* level = Dungeon::level.get();
	SPD_ASSERT(level != nullptr, "ItemSprite::worldToCamera: no level");
	if (level == nullptr) return watabou::utils::PointF();

	const int csize = tiles::DungeonTilemap::SIZE;
	watabou::noosa::Camera* cam = watabou::noosa::Camera::main.get();

	const int mapWidth = level->width();
	return watabou::utils::PointF(
	    scenes::PixelScene::align(
	        cam, (static_cast<float>(cell % mapWidth) + 0.5f) * csize -
	                 widthScaled() * 0.5f),
	    scenes::PixelScene::align(
	        cam, (static_cast<float>(cell / mapWidth) + 1.0f) * csize -
	                 heightScaled() - csize * perspectiveRaise));
}

// Java (:156-161).
void ItemSprite::place(int p) {
	if (Dungeon::level != nullptr) {
		watabou::utils::PointF pos = worldToCamera(p);
		point(pos);
		shadowOffset = 0.5f;
	}
}

// Java (:163-183).
void ItemSprite::drop() {
	SPD_ASSERT(heap != nullptr, "ItemSprite::drop: no heap");
	if (heap == nullptr) return;

	if (heap->isEmpty()) {
		return;
	} else if (heap->size() == 1) {
		// normally this would happen for any heap, however this is not
		// applied to heaps greater than 1 in size in order to preserve an
		// amusing visual bug/feature (Java comment, kept).
		place(heap->pos);
	}

	dropInterval = DROP_INTERVAL;

	speed.set(0, -100);
	acc.set(0, -speed.y / DROP_INTERVAL * 2);

	// Java (:179-182): when the heap shows Gold, burst Speck.COIN particles
	// and play the gold sample.
	if (heap != nullptr && heap->seen) {
		const spd::Ref<items::Item> top = heap->peek();
		if (top != nullptr && top->isInstanceOf(GOLD_CLASS_NAME)) {
			// Java: CellEmitter.center( heap.pos ).burst(
			//           Speck.factory( Speck.COIN ), 5 );
			watabou::noosa::particles::Emitter* const emitter =
			    effects::CellEmitter::center(heap->pos);
			if (emitter != nullptr) {
				emitter->burst(effects::Speck::factory(effects::Speck::COIN),
				               5);
			}
			// Java: Sample.INSTANCE.play( Assets.Sounds.GOLD, 1, 1,
			//       Random.Float( 0.9f, 1.1f ) ) -- left/right volume and
			// pitch; the port keeps the pitch draw.
			watabou::noosa::Sample::instance().play(
			    Assets::Sounds::GOLD, 1.0f,
			    watabou::utils::Random::Float(0.9f, 1.1f));
		}
	}
}

// Java (:185-199).
void ItemSprite::drop(int from) {
	SPD_ASSERT(heap != nullptr, "ItemSprite::drop(from): no heap");
	if (heap == nullptr) return;

	if (heap->pos == from) {
		drop();
	} else {
		const float px = x;
		const float py = y;
		drop();

		place(from);

		speed.offset((px - x) / DROP_INTERVAL, (py - y) / DROP_INTERVAL);
	}
}

// Java (:201-210).
ItemSprite& ItemSprite::view(items::Item* itemArg) {
	SPD_ASSERT(itemArg != nullptr, "ItemSprite::view: null item");
	if (itemArg == nullptr) return *this;

	// Java: view(item.image(), item.glowing()).
	view(itemArg->image(), itemArg->glowing());

	// Java (:203-208): attach item.emitter() to the parent group.
	// OWNERSHIP: every Java override returns a freshly created Emitter that
	// the parent Group then owns (the GC would collect an unattached one).
	// C++ has no GC and Group::add takes spd::Ref<Gizmo>, so the sprite
	// adopts the raw pointer in emitterOwned_ and shares it with the parent.
	watabou::noosa::particles::Emitter* const itemEmitter = itemArg->emitter();
	if (itemEmitter != nullptr) {
		emitterOwned_ = spd::Ref<watabou::noosa::particles::Emitter>(itemEmitter);
		if (parent != nullptr) {
			itemEmitter->pos(this);
			parent->add(emitterOwned_);
			emitter = itemEmitter;
		}
	}

	return *this;
}

// Java (:212-239).
ItemSprite& ItemSprite::view(items::Heap* heapArg) {
	// Java also tests heap.items == null; the port's LinkedList is a value
	// member (Heap.h), so it can never be null.
	if (heapArg == nullptr || heapArg->size() <= 0) {
		return view(0, nullptr);
	}

	switch (heapArg->type) {
	case items::Heap::Type::HEAP:
	case items::Heap::Type::FOR_SALE:
		view(heapArg->peek().get());
		break;
	case items::Heap::Type::CHEST:
		view(ItemSpriteSheet::CHEST, nullptr);
		break;
	case items::Heap::Type::LOCKED_CHEST:
		view(ItemSpriteSheet::LOCKED_CHEST, nullptr);
		break;
	case items::Heap::Type::CRYSTAL_CHEST:
		view(ItemSpriteSheet::CRYSTAL_CHEST, nullptr);
		break;
	case items::Heap::Type::TOMB:
		view(ItemSpriteSheet::TOMB, nullptr);
		break;
	case items::Heap::Type::SKELETON:
		view(ItemSpriteSheet::BONES, nullptr);
		break;
	case items::Heap::Type::REMAINS:
		view(ItemSpriteSheet::REMAINS, nullptr);
		break;
	default:
		view(0, nullptr);
	}

	alpha(heapArg->hidden ? 0.1f : 1.0f);

	return *this;
}

// Java (:241-247).
ItemSprite& ItemSprite::view(int image, const Glowing* glowingArg) {
	if (emitter != nullptr) emitter->killAndErase();
	emitter = nullptr;
	emitterOwned_ = nullptr;
	frame(image);
	glow(glowingArg);
	return *this;
}

// Java (:249-257).
void ItemSprite::frame(int image) {
	const watabou::utils::RectF* filmFrame = ItemSpriteSheet::film.get(image);
	SPD_ASSERT(filmFrame != nullptr, "ItemSprite::frame: no frame for image id");
	if (filmFrame == nullptr) return;

	watabou::noosa::Image::frame(*filmFrame);

	const float frameHeight = ItemSpriteSheet::film.height(image);
	// adds extra raise to very short items, so they are visible
	if (frameHeight < 8.0f) {
		perspectiveRaise = (5 + 8 - frameHeight) / 16.0f;
	}
}

// Java (:259-262). `synchronized` dropped: the port is single-threaded.
void ItemSprite::glow(const Glowing* glowingArg) {
	glowing_ = glowingArg;
	if (glowingArg == nullptr) resetColor();
}

const ItemSprite::Glowing* ItemSprite::glowing() const {
	return glowing_;
}

// Java (:264-272).
void ItemSprite::kill() {
	watabou::noosa::MovieClip::kill();
	if (emitter != nullptr) {
		emitter->on = false;
		emitter->autoKill = true;
	}
	emitter = nullptr;
	// Java keeps the parent's reference and lets autoKill retire it; the
	// parent group keeps its own Ref, so dropping ours here is safe.
	emitterOwned_ = nullptr;
}

// Java (:276-284). Hides Visual::updateMatrix, which is not virtual in C++;
// draw() calls it explicitly before the shadow pass.
void ItemSprite::updateMatrix() {
	watabou::noosa::Visual::updateMatrix();

	shadowMatrix_ = matrix_;
	shadowMatrix_.translate(
	    (widthScaled() * (1.0f - shadowWidth)) / 2.0f,
	    (heightScaled() * (1.0f - shadowHeight)) + shadowOffset);
	shadowMatrix_.scale(shadowWidth, shadowHeight);
}

// Java (:286-320).
void ItemSprite::draw() {
	// Java (:288-289): if (texture == null || (!dirty && buffer == null))
	// return. `dirty`/`buffer` are GL vertex-cache state; the port's Renderer
	// owns the equivalent, so only the null-texture guard remains here.
	if (texture == nullptr) return;

	if (renderShadow) {
		// Java (:291-316): reuse the sprite quad with the shadow matrix and
		// black lighting.
		updateMatrix();

		watabou::noosa::Camera* cam = camera();
		watabou::noosa::Renderer* renderer = watabou::noosa::Game::renderer();
		if (cam != nullptr && renderer != nullptr) {
			watabou::noosa::Lighting lighting;
			lighting.rm = 0;
			lighting.gm = 0;
			lighting.bm = 0;
			lighting.am = am * 0.6f;
			lighting.ra = 0;
			lighting.ga = 0;
			lighting.ba = 0;
			lighting.aa = aa * 0.6f;

			renderer->drawTexture(*texture, frame(), width, height,
			                      shadowMatrix_, *cam, flipHorizontal,
			                      flipVertical, lighting);
		}
	}

	watabou::noosa::MovieClip::draw();
}

// Java (:322-385).
void ItemSprite::update() {
	watabou::noosa::MovieClip::update();

	visible = (heap == nullptr || heap->seen);

	if (emitter != nullptr) {
		emitter->visible = visible;
	}

	if (dropInterval > 0) {
		shadowOffset -= speed.y * watabou::noosa::Game::elapsed * 0.8f;

		if ((dropInterval -= watabou::noosa::Game::elapsed) <= 0) {
			speed.set(0);
			acc.set(0);
			shadowOffset = 0.25f;

			SPD_ASSERT(heap != nullptr,
			           "ItemSprite::update: dropping without a heap");
			if (heap != nullptr) place(heap->pos);

			// Java (:342-362): when visible, ripple on water and play a
			// water/sturdy/grass/step sound from the terrain under the heap.
			if (visible && heap != nullptr) {
				if (Dungeon::level == nullptr) {
					spd::throwJavaException(
					    "NullPointerException",
					    "ItemSprite::update(): Dungeon.level is null (Java "
					    "NPE'd at Dungeon.level.water, ItemSprite.java:344)");
				}
				if (Dungeon::level->water[static_cast<size_t>(heap->pos)]) {
					// Java: GameScene.ripple( heap.pos );
					scenes::GameScene::ripple(heap->pos);
				}
				const int32_t terrain =
				    Dungeon::level->map[static_cast<size_t>(heap->pos)];
				if (Dungeon::level->water[static_cast<size_t>(heap->pos)]) {
					watabou::noosa::Sample::instance().play(
					    Assets::Sounds::WATER, 0.8f,
					    watabou::utils::Random::Float(1.0f, 1.45f));
				} else if (terrain == levels::Terrain::EMPTY_SP) {
					watabou::noosa::Sample::instance().play(
					    Assets::Sounds::STURDY, 0.8f,
					    watabou::utils::Random::Float(1.16f, 1.25f));
				} else if (terrain == levels::Terrain::GRASS ||
				           terrain == levels::Terrain::EMBERS ||
				           terrain == levels::Terrain::FURROWED_GRASS) {
					watabou::noosa::Sample::instance().play(
					    Assets::Sounds::GRASS, 0.8f,
					    watabou::utils::Random::Float(1.16f, 1.25f));
				} else if (terrain == levels::Terrain::HIGH_GRASS) {
					watabou::noosa::Sample::instance().play(
					    Assets::Sounds::STEP, 0.8f,
					    watabou::utils::Random::Float(1.16f, 1.25f));
				} else {
					watabou::noosa::Sample::instance().play(
					    Assets::Sounds::STEP, 0.8f,
					    watabou::utils::Random::Float(1.16f, 1.25f));
				}
			}
		}
	}

	if (visible && glowing_ != nullptr) {
		// The glow pulse (Java :365-384): phase ramps up to `period` and back
		// down, and the lighting values follow phase/period * 0.6.
		if (glowUp &&
		    (phase += watabou::noosa::Game::elapsed) > glowing_->period) {
			glowUp = false;
			phase = glowing_->period;
		} else if (!glowUp &&
		           (phase -= watabou::noosa::Game::elapsed) < 0) {
			glowUp = true;
			phase = 0;
		}

		const float value = phase / glowing_->period * 0.6f;

		rm = gm = bm = 1 - value;
		ra = glowing_->red * value;
		ga = glowing_->green * value;
		ba = glowing_->blue * value;
	}
}

// Java (:387-393).
int ItemSprite::pick(int index, int x, int y) {
	const spd::Ref<watabou::noosa::Texture>& tx =
	    ItemSpriteSheet::itemsTexture();
	SPD_ASSERT(tx != nullptr, "ItemSprite::pick: items texture not initialized");
	if (tx == nullptr) return 0;

	const int rows = tx->width() / SIZE;
	const int row = index / rows;
	const int col = index % rows;
	return static_cast<int>(
	    tx->bitmap().get(col * SIZE + x, row * SIZE + y));
}

}  // namespace sprites
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
