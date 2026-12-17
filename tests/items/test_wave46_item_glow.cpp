// Tests for wave-46 lane B: the item-visual path (Item::glowing, the
// ItemSprite glow overlay, the catalog helper and Enchanting::show).
//
// WHAT THIS PINS
//  1. Item::glowing() is Java's base null for ordinary items, and the
//     class-name registry returns the Java colours: Embers (0x660000, 3f),
//     VaultBeacon (white), a blessed Ankh (0xFFFFCC), a lit Bomb fuse
//     (0xFF0000, 0.6f, inherited by Firebomb) and a resin-boosted Wand
//     (white, period 1/resinBonus).
//  2. ItemSprite::view(Item) forwards the item's glow, and update() pulses
//     the lighting values from it (the Java phase ramp).
//  3. ItemSprite::copy(ItemSprite) carries the glow; the Image overload
//     cannot (Java's instanceof branch has no RTTI here).
//  4. ItemSpriteSheet exposes the icons texture the catalog grid's second
//     icon needs, and the Icons film slices it.
//  5. Enchanting::show frames the effect on the item's sheet cell, adds it to
//     the target's group, follows the target, tints only when the item glows,
//     and skips an invisible or detached sprite.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_item_sprite.cpp.

#include <cstdio>
#include <type_traits>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Firebomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Embers.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/VaultBeacon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {

// Char's javaClassName() is pure; everything else has a base body.
class Wave46GlowChar : public Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.Wave46GlowChar";
	}
};

}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = game::items;
namespace sprites = game::sprites;
namespace effects = game::effects;
namespace actors = game::actors;
namespace actor_sprites = game::actors::sprites;
namespace noosa = spd::game::com::watabou::noosa;
namespace watabou = spd::game::com::watabou;

using Glowing = sprites::ItemSprite::Glowing;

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

void checkGlow(const Glowing* glow, int32_t color, float period,
               const char* what) {
	++g_checks;
	if (glow == nullptr) {
		std::fprintf(stderr, "FAIL: %s (no glow)\n", what);
		++g_failures;
		return;
	}
	if (glow->color != color || glow->period != period) {
		std::fprintf(stderr, "FAIL: %s (color %#x period %f)\n", what,
		             static_cast<unsigned>(glow->color),
		             static_cast<double>(glow->period));
		++g_failures;
	}
}

}  // namespace

int main() {
	// Item::glowing() returns the sprite layer's nested Java type.
	static_assert(
	    std::is_same<decltype(std::declval<const items::Item&>().glowing()),
	                 const sprites::ItemSprite::Glowing*>::value,
	    "Item::glowing() must return const ItemSprite::Glowing*");

	// ------------------------------------ 0: install the two sheets
	const spd::Ref<noosa::Texture> itemsTex = spd::makeRef<noosa::Texture>(
	    spd::makeRef<noosa::Bitmap>(256, 512, 0u));
	const spd::Ref<noosa::Texture> iconsTex = spd::makeRef<noosa::Texture>(
	    spd::makeRef<noosa::Bitmap>(128, 64, 0u));
	sprites::ItemSpriteSheet::init(itemsTex, iconsTex);

	// ------------------------------- 1: Item::glowing() base cases
	{
		items::Item plain;
		check(plain.glowing() == nullptr, "a plain Item does not glow");

		items::Gold gold;
		check(gold.glowing() == nullptr, "Gold does not glow");

		items::potions::PotionOfHealing potion;
		check(potion.glowing() == nullptr, "an unmodified potion does not glow");
	}

	// ----------------------------- 2: item kinds that do glow
	{
		items::quest::Embers embers;
		const Glowing* const embersGlow = embers.glowing();
		checkGlow(embersGlow, 0x660000, 3.0f, "Embers is 0x660000/3f");
		if (embersGlow != nullptr) {
			checkNear(embersGlow->red, 102.0f / 255.0f, "Embers red");
			checkNear(embersGlow->green, 0.0f, "Embers green");
			checkNear(embersGlow->blue, 0.0f, "Embers blue");
		}

		items::quest::VaultBeacon beacon;
		checkGlow(beacon.glowing(), 0xFFFFFF, 1.0f,
		          "VaultBeacon is white/1f");

		items::Ankh ankh;
		check(ankh.glowing() == nullptr, "an unblessed Ankh does not glow");
		ankh.bless();
		checkGlow(ankh.glowing(), 0xFFFFCC, 1.0f,
		          "a blessed Ankh is 0xFFFFCC/1f");
	}

	// ------------------------- 3: stateful glows (Bomb, Wand)
	{
		items::bombs::Bomb bomb;
		check(bomb.glowing() == nullptr, "an unlit Bomb does not glow");
		bomb.fuse = spd::makeRef<items::bombs::Bomb::Fuse>();
		checkGlow(bomb.glowing(), 0xFF0000, 0.6f, "a lit Bomb is red/0.6f");

		items::bombs::Firebomb firebomb;
		firebomb.fuse = spd::makeRef<items::bombs::Bomb::Fuse>();
		check(firebomb.glowing() == bomb.glowing(),
		      "Firebomb inherits Bomb's fuse glow");

		items::wands::WandOfMagicMissile wand;
		check(wand.glowing() == nullptr, "a wand with no resin does not glow");
		wand.resinBonus = 4;
		checkGlow(wand.glowing(), 0xFFFFFF, 0.25f,
		          "resin 4 gives white/0.25f");
		const Glowing* resin4 = wand.glowing();
		wand.resinBonus = 2;
		checkGlow(wand.glowing(), 0xFFFFFF, 0.5f, "resin 2 gives white/0.5f");
		check(wand.glowing() != resin4,
		      "a different resin period is a different glow object");
		wand.resinBonus = 4;
		check(wand.glowing() == resin4,
		      "the same resin period returns the stable cached glow");
	}

	// --------------------- 4: ItemSprite honours the item's glow
	{
		items::Ankh ankh;
		ankh.bless();
		const Glowing* const ankhGlow = ankh.glowing();

		sprites::ItemSprite sprite;
		sprite.view(&ankh);
		check(sprite.glowing() == ankhGlow, "view(Item) forwards glowing()");

		// Java's phase ramp: the first update starts the ramp at 0, the next
		// one advances it by elapsed/period * 0.6.
		noosa::Game::elapsed = 0.5f;
		sprite.update();
		checkNear(sprite.rm, 1.0f, "the glow starts at full brightness");
		sprite.update();
		checkNear(sprite.rm, 0.7f, "the glow dims the multiplier");
		checkNear(sprite.ra, 0.3f, "the glow adds the colour");

		sprite.glow(nullptr);
		checkNear(sprite.rm, 1.0f, "glow(null) resets the multiplier");
		checkNear(sprite.ra, 0.0f, "glow(null) resets the colour");
		noosa::Game::elapsed = 0.0f;
	}

	// --------------------------- 5: copy carries the glow
	{
		const Glowing white(0xFFFFFF, 0.5f);
		sprites::ItemSprite source(sprites::ItemSpriteSheet::SOMETHING,
		                          &white);
		sprites::ItemSprite copied;
		copied.copy(source);
		check(copied.glowing() == &white, "ItemSprite::copy keeps the glow");

		noosa::Image plain;
		sprites::ItemSprite copiedFromImage;
		copiedFromImage.copy(plain);
		check(copiedFromImage.glowing() == nullptr,
		      "Image::copy has no glow to keep");
	}

	// ----------------- 6: the catalog grid's second-icon helper
	{
		check(sprites::ItemSpriteSheet::iconsTexture() == iconsTex,
		      "iconsTexture() exposes Assets.Sprites.ITEM_ICONS");
		check(sprites::ItemSpriteSheet::Icons::film != nullptr,
		      "the icons film is built");

		const watabou::utils::RectF* const iconFrame =
		    sprites::ItemSpriteSheet::Icons::film->get(
		        sprites::ItemSpriteSheet::Icons::RING_ACCURACY);
		check(iconFrame != nullptr, "RING_ACCURACY has an icon frame");
		noosa::Image secondIcon(sprites::ItemSpriteSheet::iconsTexture());
		if (iconFrame != nullptr) secondIcon.frame(*iconFrame);
		checkNear(secondIcon.width, 7.0f, "the 7x7 icon keeps its width");
		checkNear(secondIcon.height, 7.0f, "the 7x7 icon keeps its height");
	}

	// ------------------------------ 7: Enchanting::show
	{
		const spd::Ref<actors::Wave46GlowChar> ch =
		    spd::makeRef<actors::Wave46GlowChar>();
		const spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
		const spd::Ref<actor_sprites::RatSprite> sprite =
		    spd::makeRef<actor_sprites::RatSprite>();
		group->add(sprite);
		ch->sprite = sprite.get();
		sprite->ch = ch.get();

		// A blessed Ankh glows 0xFFFFCC, and its image frame slices the icon.
		const spd::Ref<items::Ankh> ankh = spd::makeRef<items::Ankh>();
		ankh->bless();
		check(group->length == 1, "the group holds only the sprite");
		effects::Enchanting::show(*ch, *ankh);
		check(group->length == 2, "show adds the enchanting glow");

		auto* const glow =
		    static_cast<effects::Enchanting*>(group->get(1).get());
		const watabou::utils::RectF* const frame =
		    sprites::ItemSpriteSheet::film.get(ankh->image());
		check(frame != nullptr, "the Ankh image has a sheet frame");
		if (frame != nullptr) {
			checkNear(glow->frame().left, frame->left,
			          "the glow is framed on the item's cell");
			checkNear(glow->frame().top, frame->top,
			          "the glow keeps the item's top");
			checkNear(glow->width,
			          sprites::ItemSpriteSheet::film.width(ankh->image()),
			          "the glow is as wide as the item frame");
			checkNear(glow->height,
			          sprites::ItemSpriteSheet::film.height(ankh->image()),
			          "the glow is as tall as the item frame");
		}

		// Five tenth-of-a-second frames take it through FADE_IN into STATIC,
		// where the glow's colour tints the effect.
		noosa::Game::elapsed = 0.1f;
		for (int i = 0; i < 5; ++i) glow->update();
		checkNear(glow->x, sprite->center().x - glow->widthScaled() / 2.0f,
		          "the glow follows the target horizontally");
		checkNear(glow->y,
		          sprite->y - 8.0f - glow->heightScaled() / 2.0f,
		          "the glow follows the target vertically");
		check(glow->rm < 1.0f, "a glowing item tints the effect");
		check(glow->ra > 0.0f, "the tint carries the glow colour");

		// A non-glowing item (color -1) never tints.
		const spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();
		effects::Enchanting::show(*ch, *gold);
		check(group->length == 3, "the second show adds another glow");
		auto* const plainGlow =
		    static_cast<effects::Enchanting*>(group->get(2).get());
		for (int i = 0; i < 5; ++i) plainGlow->update();
		checkNear(plainGlow->rm, 1.0f,
		          "an item without a glow is not tinted");
		noosa::Game::elapsed = 0.0f;

		// Invisible target: Java's early return, nothing added.
		sprite->visible = false;
		effects::Enchanting::show(*ch, *ankh);
		check(group->length == 3, "an invisible target adds no glow");
		sprite->visible = true;

		// Detached target: headless no-op instead of Java's NPE at add.
		ch->sprite = nullptr;
		effects::Enchanting::show(*ch, *ankh);
		check(group->length == 3, "a sprite-less target adds no glow");
		ch->sprite = sprite.get();

		// The port-only half keeps working and now takes a frame.
		effects::Enchanting::showGlow(
		    *ch, itemsTex, 0x00FF00,
		    sprites::ItemSpriteSheet::film.get(
		        sprites::ItemSpriteSheet::DAGGER));
		check(group->length == 4, "showGlow adds with a frame");
		auto* const framedGlow =
		    static_cast<effects::Enchanting*>(group->get(3).get());
		checkNear(framedGlow->width,
		          sprites::ItemSpriteSheet::film.width(
		              sprites::ItemSpriteSheet::DAGGER),
		          "showGlow slices the supplied frame");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave46 item glow: all %d checks passed\n", g_checks);
	return 0;
}
