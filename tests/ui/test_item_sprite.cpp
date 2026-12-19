// Tests for the SPD sprites ItemSpriteSheet / ItemSprite / DiscardedItemSprite
// port.
//
// WHAT THIS PINS
//  1. ItemSpriteSheet's geometry and every public block anchor: the ids are
//     Java's xy(col, row) values on a 16-wide grid (SOMETHING 0, GOLD 18,
//     CHEST 36, ... DOCUMENTS 496).
//  2. The sheet film slices 256x512 into 16x16 cells and every assigned frame
//     is a positive, in-bounds UV rectangle with the Java pixel size
//     (SOMETHING 8x13, ARMOR_CLERIC 13x14, ARTIFACT_KEY 8x16, ...).
//  3. The Icons film, built from a caller-supplied 128x64 texture, has the
//     same five id blocks as Java and every one of the 128 sliced frames is
//     valid; the per-icon overrides keep Java's sizes (RING_FORCE 5x6, ...).
//  4. ItemSprite wires an Item (frame follows item.image()) and a Heap
//     (type -> container frame, hidden -> 0.1 alpha), links to a heap
//     (renderShadow, visible = heap.seen), revives clean, and drops with
//     Java's speed/acc and interval.
//  5. ItemSprite::frame() raises very short items by (5 + 8 - height) / 16.
//  6. Glowing splits ARGB exactly like Java (including the unmasked red
//     shift), and update() pulses the lighting values.
//  7. worldToCamera/place use the level width, the camera zoom alignment and
//     the sprite's own scaled size.
//  8. DiscardedItemSprite::drop only resets the visual (no heap/drop physics)
//     and update() shrinks, falls and fades until it removes itself.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DiscardedItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Heap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Item;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::DiscardedItemSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::utils::PointF;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Exposes the protected state the Java tests would read through a subclass.
class ProbeItemSprite : public ItemSprite {
public:
	ProbeItemSprite() = default;
	using ItemSprite::ItemSprite;

	float shadowOffsetValue() const { return shadowOffset; }
	float perspectiveRaiseValue() const { return perspectiveRaise; }
	bool renderShadowValue() const { return renderShadow; }
};

// Level is abstract (build/createMobs/createItems/javaClassName); this is the
// minimal concrete floor used to exercise the cell -> world conversion.
class TestLevel
    : public spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.ItemSpriteLevel";
	}
};

void checkFrame(const TextureFilm& film, int id, float wantW, float wantH,
                const char* what) {
	++g_checks;
	const spd::game::com::watabou::utils::RectF* f = film.get(id);
	if (f == nullptr) {
		std::fprintf(stderr, "FAIL: %s (no film entry)\n", what);
		++g_failures;
		return;
	}
	const float w = film.width(id);
	const float h = film.height(id);
	if (w != wantW || h != wantH) {
		std::fprintf(stderr, "FAIL: %s (got %fx%f, want %fx%f)\n", what,
		             static_cast<double>(w), static_cast<double>(h),
		             static_cast<double>(wantW), static_cast<double>(wantH));
		++g_failures;
	}
}

}  // namespace

int main() {
	// ------------------------------------------ 0: install the two sheets
	auto itemsTex = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(256, 512, 0u));
	auto iconsTex = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(128, 64, 0u));
	ItemSpriteSheet::init(itemsTex, iconsTex);

	check(ItemSpriteSheet::itemsTexture() == itemsTex,
	      "init installs the items texture");
	check(ItemSpriteSheet::Icons::film != nullptr,
	      "init builds the icon film");

	// -------------------------------------------- 1: sheet id constants
	check(ItemSpriteSheet::SIZE == 16, "SIZE is 16");

	check(ItemSpriteSheet::SOMETHING == 0, "SOMETHING is xy(1,1) = 0");
	check(ItemSpriteSheet::DOCUMENT_HOLDER == 17, "DOCUMENT_HOLDER is 17");

	check(ItemSpriteSheet::GOLD == 18, "GOLD is xy(3,2) = 18");
	check(ItemSpriteSheet::ENERGY == 19, "ENERGY is 19");
	check(ItemSpriteSheet::DEWDROP == 21, "DEWDROP skips a slot (21)");
	check(ItemSpriteSheet::GEO_BOULDER == 28, "GEO_BOULDER is 28");

	check(ItemSpriteSheet::BONES == 32, "BONES is xy(1,3) = 32");
	check(ItemSpriteSheet::CHEST == 36, "CHEST is 36");
	check(ItemSpriteSheet::EBONY_CHEST == 39, "EBONY_CHEST is 39");

	check(ItemSpriteSheet::ANKH == 48, "ANKH is xy(1,4) = 48");
	check(ItemSpriteSheet::TRINKET_CATA == 70, "TRINKET_CATA is 70");

	check(ItemSpriteSheet::BOMB == 80, "BOMB is xy(1,6) = 80");
	check(ItemSpriteSheet::SHRAPNEL_BOMB == 91, "SHRAPNEL_BOMB is 91");

	check(ItemSpriteSheet::WORN_SHORTSWORD == 96,
	      "WORN_SHORTSWORD is xy(1,7) = 96");
	check(ItemSpriteSheet::MAGES_STAFF == 101, "MAGES_STAFF is 101");
	check(ItemSpriteSheet::SHORTSWORD == 104,
	      "SHORTSWORD is xy(9,7) = 104");
	check(ItemSpriteSheet::SWORD == 112, "SWORD is xy(1,8) = 112");
	check(ItemSpriteSheet::LONGSWORD == 120, "LONGSWORD is xy(9,8) = 120");
	check(ItemSpriteSheet::GREATSWORD == 128, "GREATSWORD is xy(1,9) = 128");
	check(ItemSpriteSheet::SPIRIT_BOW == 144, "SPIRIT_BOW is xy(1,10) = 144");
	check(ItemSpriteSheet::FORCE_CUBE == 159, "FORCE_CUBE is 159");

	check(ItemSpriteSheet::DARTS == 160, "DARTS is xy(1,11) = 160");
	check(ItemSpriteSheet::BLINDING_DART == 172, "BLINDING_DART is 172");

	check(ItemSpriteSheet::ARMOR_CLOTH == 176,
	      "ARMOR_CLOTH is xy(1,12) = 176");
	check(ItemSpriteSheet::ARMOR_CLERIC == 186, "ARMOR_CLERIC is 186");

	check(ItemSpriteSheet::WAND_MAGIC_MISSILE == 208,
	      "WAND_MAGIC_MISSILE is xy(1,14) = 208");
	check(ItemSpriteSheet::RING_GARNET == 224,
	      "RING_GARNET is xy(1,15) = 224");
	check(ItemSpriteSheet::ARTIFACT_CLOAK == 240,
	      "ARTIFACT_CLOAK is xy(1,16) = 240");
	check(ItemSpriteSheet::RAT_SKULL == 272,
	      "RAT_SKULL is xy(1,18) = 272");
	check(ItemSpriteSheet::SCROLL_KAUNAN == 304,
	      "SCROLL_KAUNAN is xy(1,20) = 304");
	check(ItemSpriteSheet::EXOTIC_KAUNAN == 320,
	      "EXOTIC_KAUNAN is xy(1,21) = 320");
	check(ItemSpriteSheet::STONE_AGGRESSION == 336,
	      "STONE_AGGRESSION is xy(1,22) = 336");
	check(ItemSpriteSheet::POTION_CRIMSON == 352,
	      "POTION_CRIMSON is xy(1,23) = 352");
	check(ItemSpriteSheet::EXOTIC_CRIMSON == 368,
	      "EXOTIC_CRIMSON is xy(1,24) = 368");
	check(ItemSpriteSheet::SEED_ROTBERRY == 384,
	      "SEED_ROTBERRY is xy(1,25) = 384");
	check(ItemSpriteSheet::BREW_INFERNAL == 400,
	      "BREW_INFERNAL is xy(1,26) = 400");
	check(ItemSpriteSheet::ELIXIR_HONEY == 408,
	      "ELIXIR_HONEY is xy(9,26) = 408");
	check(ItemSpriteSheet::WILD_ENERGY == 416,
	      "WILD_ENERGY is xy(1,27) = 416");
	check(ItemSpriteSheet::MEAT == 432, "MEAT is xy(1,28) = 432");
	check(ItemSpriteSheet::STEAMED_FISH == 448,
	      "STEAMED_FISH is xy(1,29) = 448");
	check(ItemSpriteSheet::DUST == 465, "DUST is QUEST+1 = 465");
	check(ItemSpriteSheet::WATERSKIN == 480,
	      "WATERSKIN is xy(1,31) = 480");
	check(ItemSpriteSheet::GUIDE_PAGE == 496,
	      "GUIDE_PAGE is xy(1,32) = 496");

	// ------------------------------------------- 2: sheet film slicing
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::SOMETHING, 8, 13,
	           "SOMETHING is 8x13");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::WEAPON_HOLDER, 14, 14,
	           "WEAPON_HOLDER is 14x14");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::TRINKET_HOLDER, 16, 11,
	           "TRINKET_HOLDER is 16x11");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::DOCUMENT_HOLDER, 10, 11,
	           "DOCUMENT_HOLDER is 10x11");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::GOLD, 15, 13,
	           "GOLD is 15x13");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::CHEST, 16, 14,
	           "CHEST is 16x14");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::DAGGER, 12, 13,
	           "DAGGER is 12x13");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::MAGES_STAFF, 15, 16,
	           "MAGES_STAFF is 15x16");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::SPIRIT_BOW, 16, 16,
	           "SPIRIT_BOW is 16x16");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::DART, 15, 15,
	           "DART is 15x15");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::ARMOR_CLERIC, 13, 14,
	           "ARMOR_CLERIC is 13x14");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::WAND_MAGIC_MISSILE, 14,
	           14, "WAND_MAGIC_MISSILE is 14x14");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::RING_GARNET, 8, 10,
	           "RING_GARNET is 8x10");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::ARTIFACT_KEY, 8, 16,
	           "ARTIFACT_KEY is 8x16");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::SCROLL_KAUNAN, 15, 14,
	           "SCROLL_KAUNAN is 15x14");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::LIQUID_METAL, 8, 15,
	           "LIQUID_METAL overrides the potion row (8x15)");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::BREW_AQUA, 9, 11,
	           "BREW_AQUA overrides the brew row (9x11)");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::ELIXIR_HONEY, 12, 14,
	           "ELIXIR_HONEY comes from the brew row (12x14)");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::WILD_ENERGY, 6, 15,
	           "WILD_ENERGY is 6x15");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::MEAT, 15, 11,
	           "MEAT is 15x11");
	checkFrame(ItemSpriteSheet::film, ItemSpriteSheet::GUIDE_PAGE, 10, 11,
	           "GUIDE_PAGE is 10x11");

	// The normalised rect is the raw cell over the 256x512 sheet.
	{
		const auto* something =
		    ItemSpriteSheet::film.get(ItemSpriteSheet::SOMETHING);
		check(something != nullptr, "SOMETHING has a frame");
		if (something != nullptr) {
			checkNear(something->left, 0.0f, "SOMETHING left is 0");
			checkNear(something->top, 0.0f, "SOMETHING top is 0");
			checkNear(something->right, 8.0f / 256.0f,
			          "SOMETHING right is 8/256");
			checkNear(something->bottom, 13.0f / 512.0f,
			          "SOMETHING bottom is 13/512");
		}
	}

	// Every assigned frame is positive and inside the sheet.
	{
		int bad = 0;
		int assigned = 0;
		for (int id = 0; id < 16 * 32; id++) {
			const auto* f = ItemSpriteSheet::film.get(id);
			if (f == nullptr) continue;
			++assigned;
			if (!(f->left >= 0.0f && f->top >= 0.0f && f->right <= 1.0f &&
			      f->bottom <= 1.0f && f->right > f->left &&
			      f->bottom > f->top)) {
				++bad;
			}
		}
		check(assigned > 300, "most of the sheet is assigned");
		check(bad == 0, "all assigned sheet frames are in bounds");
	}

	// ------------------------------------------------- 3: icon ids/film
	check(ItemSpriteSheet::Icons::SIZE == 8, "Icons.SIZE is 8");

	check(ItemSpriteSheet::Icons::RING_ACCURACY == 0,
	      "RING_ACCURACY is xy(1,1) = 0");
	check(ItemSpriteSheet::Icons::RING_WEALTH == 11, "RING_WEALTH is 11");
	check(ItemSpriteSheet::Icons::SCROLL_UPGRADE == 32,
	      "SCROLL_UPGRADE is xy(1,3) = 32");
	check(ItemSpriteSheet::Icons::SCROLL_TRANSMUTE == 43,
	      "SCROLL_TRANSMUTE is 43");
	check(ItemSpriteSheet::Icons::SCROLL_ENCHANT == 48,
	      "SCROLL_ENCHANT is xy(1,4) = 48");
	check(ItemSpriteSheet::Icons::SCROLL_METAMORPH == 59,
	      "SCROLL_METAMORPH is 59");
	check(ItemSpriteSheet::Icons::POTION_STRENGTH == 80,
	      "POTION_STRENGTH is xy(1,6) = 80");
	check(ItemSpriteSheet::Icons::POTION_EXP == 91, "POTION_EXP is 91");
	check(ItemSpriteSheet::Icons::POTION_MASTERY == 96,
	      "POTION_MASTERY is xy(1,7) = 96");
	check(ItemSpriteSheet::Icons::POTION_DIVINE == 107,
	      "POTION_DIVINE is 107");

	// The five blocks are 12 wide each and disjoint, so every id is unique.
	check(ItemSpriteSheet::Icons::RING_WEALTH <
	          ItemSpriteSheet::Icons::SCROLL_UPGRADE,
	      "ring and scroll icon blocks do not overlap");
	check(ItemSpriteSheet::Icons::SCROLL_TRANSMUTE <
	          ItemSpriteSheet::Icons::SCROLL_ENCHANT,
	      "scroll and exotic scroll blocks do not overlap");
	check(ItemSpriteSheet::Icons::SCROLL_METAMORPH <
	          ItemSpriteSheet::Icons::POTION_STRENGTH,
	      "exotic scroll and potion blocks do not overlap");
	check(ItemSpriteSheet::Icons::POTION_EXP <
	          ItemSpriteSheet::Icons::POTION_MASTERY,
	      "potion and exotic potion blocks do not overlap");
	check(ItemSpriteSheet::Icons::POTION_DIVINE < 16 * 8,
	      "every icon id is inside the 16x8 icon sheet");

	checkFrame(*ItemSpriteSheet::Icons::film,
	           ItemSpriteSheet::Icons::RING_ACCURACY, 7, 7,
	           "RING_ACCURACY icon is 7x7");
	checkFrame(*ItemSpriteSheet::Icons::film,
	           ItemSpriteSheet::Icons::RING_ENERGY, 7, 5,
	           "RING_ENERGY icon is 7x5");
	checkFrame(*ItemSpriteSheet::Icons::film,
	           ItemSpriteSheet::Icons::RING_FORCE, 5, 6,
	           "RING_FORCE icon is 5x6");
	checkFrame(*ItemSpriteSheet::Icons::film,
	           ItemSpriteSheet::Icons::SCROLL_IDENTIFY, 4, 7,
	           "SCROLL_IDENTIFY icon is 4x7");
	checkFrame(*ItemSpriteSheet::Icons::film,
	           ItemSpriteSheet::Icons::POTION_INVIS, 5, 7,
	           "POTION_INVIS icon is 5x7");
	checkFrame(*ItemSpriteSheet::Icons::film,
	           ItemSpriteSheet::Icons::POTION_STRMCLOUD, 7, 7,
	           "POTION_STRMCLOUD icon is 7x7");

	{
		int bad = 0;
		for (int id = 0; id < 16 * 8; id++) {
			const auto* f = ItemSpriteSheet::Icons::film->get(id);
			if (f == nullptr || !(f->left >= 0.0f && f->top >= 0.0f &&
			                      f->right <= 1.0f && f->bottom <= 1.0f &&
			                      f->right > f->left &&
			                      f->bottom > f->top)) {
				++bad;
			}
		}
		check(bad == 0, "all 128 sliced icon frames are in bounds");
	}

	// ---------------------------------------- 4: ItemSprite item wiring
	check(ItemSprite::SIZE == 16, "ItemSprite.SIZE is 16");

	auto item = spd::makeRef<Item>();
	item->image_ = ItemSpriteSheet::DAGGER;

	ItemSprite fromItem(item.get());
	checkNear(fromItem.width, 12.0f, "item dagger sprite width");
	checkNear(fromItem.height, 13.0f, "item dagger sprite height");

	item->image_ = ItemSpriteSheet::POTION_CRIMSON;
	fromItem.view(item.get());
	checkNear(fromItem.width, 12.0f, "re-viewed potion width");
	checkNear(fromItem.height, 14.0f, "re-viewed potion height");

	// Very short items are raised more so they stay visible.
	{
		ProbeItemSprite shortSprite(ItemSpriteSheet::ARTIFACT_SANDALS);
		checkNear(shortSprite.perspectiveRaiseValue(),
		          (5.0f + 8.0f - 6.0f) / 16.0f, "6px item raise");
		ProbeItemSprite tallSprite(ItemSpriteSheet::SPEAR);
		checkNear(tallSprite.perspectiveRaiseValue(), 5.0f / 16.0f,
		          "16px item keeps the default raise");
	}

	// ---------------------------------------- 5: ItemSprite heap wiring
	auto heap = spd::makeRef<Heap>();
	heap->type = Heap::Type::CHEST;
	heap->pos = 42;
	heap->seen = true;
	// Java's view(Heap) only reaches the container switch for a non-empty
	// heap (heap.size() <= 0 shows SOMETHING early); a real chest heap holds
	// its chest item, so give this fixture one.
	heap->items.add(item);

	ItemSprite fromHeap(heap.get());
	checkNear(fromHeap.width, 16.0f, "chest sprite width");
	checkNear(fromHeap.height, 14.0f, "chest sprite height");

	heap->hidden = true;
	fromHeap.view(heap.get());
	checkNear(fromHeap.am, 0.1f, "hidden heap is 0.1 alpha");
	checkNear(fromHeap.aa, 0.0f, "hidden heap has no additive alpha");

	heap->hidden = false;
	heap->type = Heap::Type::REMAINS;
	fromHeap.view(heap.get());
	checkNear(fromHeap.width, 14.0f, "remains sprite width");
	checkNear(fromHeap.height, 11.0f, "remains sprite height");

	// --------------------------------------------- 6: link / revive
	heap->items.clear();
	heap->type = Heap::Type::HEAP;
	heap->items.add(item);
	heap->seen = false;

	ProbeItemSprite linked;
	linked.link(heap.get());
	check(linked.heap == heap.get(), "link stores the heap borrow");
	check(linked.renderShadowValue(), "link turns the shadow on");
	check(!linked.visible, "an unseen heap hides its sprite");

	heap->seen = true;
	linked.update();
	check(linked.visible, "update follows heap.seen");

	linked.setVisible(false);
	check(!linked.visible, "setVisible writes the visible field");
	linked.setVisible(true);

	linked.revive();
	check(linked.heap == nullptr, "revive clears the heap");
	check(linked.speed.isZero(), "revive zeroes speed");
	check(linked.acc.isZero(), "revive zeroes acc");

	// ----------------------------------------------- 7: drop physics
	auto dropHeap = spd::makeRef<Heap>();
	dropHeap->items.add(item);
	dropHeap->pos = 7;
	dropHeap->seen = true;

	ProbeItemSprite dropping;
	dropping.link(dropHeap.get());
	dropping.drop();
	checkNear(dropping.speed.y, -100.0f, "drop launches upward");
	checkNear(dropping.acc.y, 500.0f, "drop accelerates downward");

	Game::elapsed = 0.1f;
	dropping.update();
	checkNear(dropping.shadowOffsetValue(), 4.5f,
	          "shadow offset integrates speed while dropping");

	// The landing branch below reads Dungeon.level (Java NPEs without one), so
	// install the same minimal floor section 10 uses; tear it down after.
	auto dropLevel = spd::makeRef<TestLevel>();
	dropLevel->setSize(16, 16);
	Dungeon::level = dropLevel;

	Game::elapsed = 1.0f;
	dropping.update();
	check(dropping.speed.isZero(), "drop interval zeroes speed");
	check(dropping.acc.isZero(), "drop interval zeroes acc");
	// Java sets shadowOffset = 0.25f and then calls place(heap.pos), which
	// (Dungeon.level != null) overwrites it with 0.5f (ItemSprite.java:339-340
	// and :156-161). 0.5 is the observable post-landing value.
	checkNear(dropping.shadowOffsetValue(), 0.5f,
	          "landing ends on place()'s shadow offset");

	Dungeon::level = nullptr;

	// The reverse order matters: with no level Java's place() is a no-op, so
	// the 0.25f assignment survives -- but only when the sprite is invisible
	// (the water read after it would NPE otherwise).
	{
		auto heap2 = spd::makeRef<Heap>();
		heap2->items.add(item);
		heap2->pos = 7;
		heap2->seen = false;  // link() makes the sprite invisible
		ProbeItemSprite dropping2;
		dropping2.link(heap2.get());
		dropping2.drop();
		Game::elapsed = 1.0f;
		dropping2.update();
		checkNear(dropping2.shadowOffsetValue(), 0.25f,
		          "without a level the landing keeps 0.25");
	}

	// ------------------------------------------------ 8: Glowing/glow
	{
		ItemSprite::Glowing orange(0xFF8000);
		checkNear(orange.red, 1.0f, "Glowing red");
		checkNear(orange.green, 128.0f / 255.0f, "Glowing green");
		checkNear(orange.blue, 0.0f, "Glowing blue");

		// Java does not mask red before shifting, so a colour whose red
		// channel is wider than one byte yields red > 1; kept deliberately.
		ItemSprite::Glowing wideRed(0x01FFFFFF);
		check(wideRed.red > 1.0f, "Glowing red keeps Java's unmasked shift");
		checkNear(wideRed.red, 511.0f / 255.0f, "Glowing unmasked red value");
		checkNear(wideRed.green, 1.0f, "Glowing green stays masked");
		checkNear(wideRed.blue, 1.0f, "Glowing blue stays masked");

		ItemSprite::Glowing white(0xFFFFFF, 1.0f);
		checkNear(white.period, 1.0f, "Glowing period");

		ItemSprite glowingSprite(ItemSpriteSheet::SOMETHING);
		glowingSprite.glow(&white);

		Game::elapsed = 0.5f;
		glowingSprite.update();  // starts the ramp: phase 0, glowUp true
		checkNear(glowingSprite.rm, 1.0f, "glow starts at full brightness");

		glowingSprite.update();  // phase 0.5 -> value 0.3
		checkNear(glowingSprite.rm, 0.7f, "glow dims the multiplier");
		checkNear(glowingSprite.ra, 0.3f, "glow adds the colour");

		glowingSprite.glow(nullptr);
		checkNear(glowingSprite.rm, 1.0f, "glow(null) resets the multiplier");
		checkNear(glowingSprite.ra, 0.0f, "glow(null) resets the colour");
	}

	// ------------------------------------------------ 9: pick / pixels
	{
		auto& bitmap = ItemSpriteSheet::itemsTexture()->bitmap();
		bitmap.set(5, 7, 0xFF112233u);
		check(ItemSprite::pick(0, 5, 7) == static_cast<int>(0xFF112233u),
		      "pick reads cell (0,0)");

		bitmap.set(16 + 5, 16 + 7, 0x80402010u);
		check(ItemSprite::pick(17, 5, 7) != ItemSprite::pick(0, 5, 7),
		      "pick(17) does not read cell (0,0)");
		check(ItemSprite::pick(17, 5, 7) == static_cast<int>(0x80402010u),
		      "pick reads cell (1,1) for index 17");
	}

	// ------------------------------------- 10: worldToCamera / place
	{
		auto camera = spd::makeRef<Camera>(0, 0, 480, 320, 1.0f);
		Camera::main = camera;

		auto level = spd::makeRef<TestLevel>();
		level->setSize(16, 16);
		Dungeon::level = level;

		ItemSprite positioned(ItemSpriteSheet::SOMETHING);  // 8x13
		const PointF p0 = positioned.worldToCamera(0);
		// Java: ((cell % width) + 0.5f) * csize - width() * 0.5f -- the same
		// half-sprite offset as cell 17 below (20 = 24 - 4), so cell 0 is
		// 8 - 4 = 4, not the tile centre.
		checkNear(p0.x, 4.0f, "cell 0 world x");
		checkNear(p0.y, -2.0f, "cell 0 world y");

		const PointF p17 = positioned.worldToCamera(17);
		checkNear(p17.x, 20.0f, "cell 17 world x");
		checkNear(p17.y, 14.0f, "cell 17 world y");

		ProbeItemSprite placed(ItemSpriteSheet::SOMETHING);
		placed.place(0);
		checkNear(placed.x, 4.0f, "place sets x");
		checkNear(placed.y, -2.0f, "place sets y");
		checkNear(placed.shadowOffsetValue(), 0.5f, "place resets the shadow");

		Dungeon::level = nullptr;
		Camera::main = nullptr;
	}

	// -------------------------------- 11: DiscardedItemSprite behaviour
	{
		DiscardedItemSprite discarded;
		discarded.drop();

		checkNear(discarded.scale.x, 1.0f, "discard drop resets scale x");
		checkNear(discarded.scale.y, 1.0f, "discard drop resets scale y");
		checkNear(discarded.am, 1.0f, "discard drop resets alpha");
		checkNear(discarded.origin.x, discarded.width / 2.0f,
		          "discard origin x is the sprite centre");
		checkNear(discarded.origin.y,
		          discarded.height - 16.0f / 2.0f,
		          "discard origin y sits on the tile");
		checkNear(discarded.angularSpeed, 720.0f, "discard spins");
		// Unlike ItemSprite::drop it launches nothing: the heap physics is
		// not touched.
		check(discarded.speed.isZero(), "discard drop keeps speed zero");
		check(discarded.acc.isZero(), "discard drop keeps acc zero");

		Game::elapsed = 0.5f;
		discarded.update();
		checkNear(discarded.scale.x, 0.5f, "discard shrinks x");
		checkNear(discarded.scale.y, 0.5f, "discard shrinks y");
		checkNear(discarded.y, 6.0f, "discard falls 12px/s");
		checkNear(discarded.am, 0.5f, "discard fades");

		discarded.am = 0.25f;
		discarded.update();
		check(discarded.am <= 0.0f, "discard removes itself when faded out");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("item_sprite: all %d checks passed\n", g_checks);
	return 0;
}
