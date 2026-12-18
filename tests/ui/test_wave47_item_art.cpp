// Wave 47 lane C: item/enchantment glow in the journal catalog plus the
// terrain-features tilemap.
//
// WHAT THIS PINS
//   1. Weapon::Enchantment::glowing() resolves each ported enchantment/curse
//      to its Java static Glowing (colour + pulse period), including Crystal's
//      state-dependent LIGHT_BLUE/FLAW/CRACK variants.
//   2. Armor::Glyph::glowing() does the same for glyphs/curses.
//   3. Weapon::glowing()/Armor::glowing() defer to the enchantment/glyph when
//      not holy-glowing, and hide a curse's glow until it is known.
//   4. The catalog icon must stay TYPED as an ItemSprite: ItemSprite's typed
//      copy carries the glow, while copying through the Image overload does
//      not (the reason WndJournal keeps the ItemSprite).
//   5. TerrainFeaturesTilemap: trap and plant frames come from the 16x16 film
//      of the 256x256 feature sheet, the live map's trap wins in tile(), and
//      the grass/statue feature tiles follow the region stage (and the
//      LastShopLevel stage-1 exception).
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Affection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Potential.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Annoying.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WornDartTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/RectF.h"

namespace {

namespace spdn =
    spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace armor = items::armor;
namespace glyphs = armor::glyphs;
namespace armorCurses = armor::curses;
namespace weapon = items::weapon;
namespace enchantments = weapon::enchantments;
namespace weaponCurses = weapon::curses;
namespace melee = weapon::melee;
namespace levels = spdn::levels;
namespace traps = levels::traps;
namespace plants = spdn::plants;
namespace tiles = spdn::tiles;
namespace sprites = spdn::sprites;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEqInt(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 0.001f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// One ItemSprite.Glowing worth of Java static field.
void checkGlow(const sprites::ItemSprite::Glowing* glow, int32_t color,
               float period, const char* what) {
	check(glow != nullptr, what);
	if (glow == nullptr) return;
	checkEqInt(glow->color, color, what);
	checkNear(glow->period, period, what);
}

// A frame of the 256x256, 16x16 terrain-features film, normalised.
void checkFeatureFrame(const utils::RectF& frame, int index, const char* what) {
	const float col = static_cast<float>(index % 16);
	const float row = static_cast<float>(index / 16);
	checkNear(frame.left, col / 16.0f, what);
	checkNear(frame.top, row / 16.0f, what);
	checkNear(frame.right, (col + 1.0f) / 16.0f, what);
	checkNear(frame.bottom, (row + 1.0f) / 16.0f, what);
}

// The smallest concrete Level (Level is abstract), like test_dungeon_terrain.
class TestLevel : public levels::Level {
public:
	const char* dottedName =
	    "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevelFeatures";

	const char* javaClassName() const override { return dottedName; }
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

void step(const char* what) {
	std::printf("[wave47c] %s\n", what);
	std::fflush(stdout);
}

}  // namespace

int main() {
	// ------------------------------------------------- 1: enchantment glow
	step("enchantment glow");
	{
		enchantments::Blazing blazing;
		checkGlow(blazing.glowing(), 0xFF4400, 1.0f, "Blazing is orange");

		enchantments::Chilling chilling;
		checkGlow(chilling.glowing(), 0x00FFFF, 1.0f, "Chilling is teal");

		enchantments::Shocking shocking;
		checkGlow(shocking.glowing(), 0xFFFFFF, 0.5f,
		          "Shocking is white with the fast pulse");

		// Crystal (:170-181) picks its glow from the durability state.
		enchantments::Crystal crystal;
		crystal.thrownWeapon = false;
		crystal.visualDurability = 100.0f;
		checkGlow(crystal.glowing(), 0x0088FF, 1.0f, "Crystal intact");
		crystal.visualDurability = 30.0f;
		checkGlow(crystal.glowing(), 0x0088FF, 0.5f, "Crystal flawed");
		crystal.visualDurability = 5.0f;
		checkGlow(crystal.glowing(), 0x0088FF, 0.25f, "Crystal cracked");
		crystal.thrownWeapon = true;
		checkGlow(crystal.glowing(), 0x0088FF, 1.0f,
		          "a thrown Crystal is intact");

		weaponCurses::Annoying annoying;
		checkGlow(annoying.glowing(), 0x000000, 1.0f,
		          "a weapon curse glows black");
	}

	// -------------------------------------------------------- 2: glyph glow
	step("glyph glow");
	{
		glyphs::Affection affection;
		checkGlow(affection.glowing(), 0xFF4488, 1.0f, "Affection is pink");

		glyphs::Potential potential;
		checkGlow(potential.glowing(), 0xFFFFFF, 0.6f,
		          "Potential is white with the slow pulse");

		glyphs::Thorns thorns;
		checkGlow(thorns.glowing(), 0x660022, 1.0f, "Thorns is dark red");

		armorCurses::Bulk bulk;
		checkGlow(bulk.glowing(), 0x000000, 1.0f, "an armor curse glows black");
	}

	// ------------------------------------- 3: the outer Weapon/Armor glow
	step("weapon/armor glow");
	{
		melee::WornShortsword sword;
		sword.enchantment = spd::makeRef<enchantments::Blazing>();
		check(sword.glowing() == sword.enchantment->glowing(),
		      "Weapon::glowing defers to the enchantment");

		sword.enchantment = spd::makeRef<weaponCurses::Annoying>();
		sword.cursedKnown = false;
		check(sword.glowing() == nullptr,
		      "an unknown curse hides the weapon glow");
		sword.cursedKnown = true;
		checkGlow(sword.glowing(), 0x000000, 1.0f,
		          "a known curse shows the weapon glow");

		spd::Ref<armor::LeatherArmor> leather = spd::makeRef<armor::LeatherArmor>();
		leather->glyph = spd::makeRef<glyphs::Affection>();
		check(leather->glowing() == leather->glyph->glowing(),
		      "Armor::glowing defers to the glyph");

		leather->glyph = spd::makeRef<armorCurses::Bulk>();
		leather->cursedKnown = false;
		check(leather->glowing() == nullptr,
		      "an unknown curse hides the armor glow");
		leather->cursedKnown = true;
		checkGlow(leather->glowing(), 0x000000, 1.0f,
		          "a known curse shows the armor glow");
	}

	// ------------------------------------------- 4: typed catalog icon copy
	step("typed icon copy");
	{
		static const sprites::ItemSprite::Glowing glow(0xFF4400, 0.5f);
		const sprites::ItemSprite source(sprites::ItemSpriteSheet::WORN_SHORTSWORD,
		                                &glow);

		sprites::ItemSprite typed;
		typed.copy(source);
		check(typed.glowing() == &glow,
		      "ItemSprite::copy(ItemSprite) keeps the glow");

		// Copying through the Image static type is what loses it: Image::copy
		// is the only reachable overload and it cannot see the glow.
		sprites::ItemSprite untyped;
		const noosa::Image& asImage = source;
		untyped.copy(asImage);
		check(untyped.glowing() == nullptr,
		      "copying through Image loses the glow");
	}

	// ------------------------------------------------ 5: terrain features
	step("terrain features");
	{
		const spd::Ref<levels::Level> oldLevel = spdn::Dungeon::level;
		const int32_t oldDepth = spdn::Dungeon::depth;
		const std::vector<int8_t> oldVariance =
		    tiles::DungeonTileSheet::tileVariance;

		spdn::Dungeon::depth = 1;
		tiles::DungeonTileSheet::tileVariance.assign(100, 99);

		// Trap frame: index = (active ? color : BLACK) + shape * 16.
		traps::WornDartTrap trap;
		trap.visible = true;
		trap.active = true;
		trap.color = traps::Trap::GREEN;
		trap.shape = traps::Trap::STARS;
		spd::Ref<noosa::Image> trapImg =
		    tiles::TerrainFeaturesTilemap::getTrapVisual(trap);
		check(trapImg != nullptr, "the trap visual resolves");
		if (trapImg != nullptr) {
			checkFeatureFrame(trapImg->frame(),
			                  traps::Trap::GREEN + traps::Trap::STARS * 16,
			                  "the trap frame is color + shape*16");
		}
		trap.active = false;
		trapImg = tiles::TerrainFeaturesTilemap::getTrapVisual(trap);
		check(trapImg != nullptr, "an inactive trap still has a visual");
		if (trapImg != nullptr) {
			checkFeatureFrame(trapImg->frame(),
			                  traps::Trap::BLACK + traps::Trap::STARS * 16,
			                  "an inactive trap uses BLACK");
		}

		// Plant frame: index = image + 7*16.
		plants::Firebloom firebloom;
		const spd::Ref<noosa::Image> plantImg =
		    tiles::TerrainFeaturesTilemap::getPlantVisual(firebloom);
		check(plantImg != nullptr, "the plant visual resolves");
		if (plantImg != nullptr) {
			checkFeatureFrame(plantImg->frame(), firebloom.image + 7 * 16,
			                  "the plant frame is image + 7*16");
		}

		// The live map: a trap on the cell wins inside tile().
		const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
		level->setSize(5, 5);
		for (int i = 0; i < level->length(); ++i) {
			level->map[static_cast<std::size_t>(i)] = levels::Terrain::EMPTY;
		}
		spdn::Dungeon::level = level;

		const int cell = 12;
		const spd::Ref<traps::WornDartTrap> liveTrap =
		    spd::makeRef<traps::WornDartTrap>();
		liveTrap->visible = true;
		liveTrap->active = true;
		liveTrap->color = traps::Trap::VIOLET;
		liveTrap->shape = traps::Trap::DIAMOND;
		level->traps.put(cell, liveTrap);

		{
			tiles::TerrainFeaturesTilemap features(&level->plants,
			                                       &level->traps);
			const spd::Ref<noosa::Image> cellImg =
			    tiles::TerrainFeaturesTilemap::tile(cell,
			                                       levels::Terrain::EMPTY);
			check(cellImg != nullptr, "tile() resolves the trap cell");
			if (cellImg != nullptr) {
				checkFeatureFrame(
				    cellImg->frame(),
				    traps::Trap::VIOLET + traps::Trap::DIAMOND * 16,
				    "tile() draws the live trap");
			}

			// A hidden trap draws nothing (Java's -1 film miss).
			liveTrap->visible = false;
			check(tiles::TerrainFeaturesTilemap::tile(
			              cell, levels::Terrain::EMPTY) == nullptr,
			      "a hidden trap draws nothing");
			liveTrap->visible = true;

			// Grass is a raised feature tile: 132 + 16*stage. A trap wins
			// over the terrain, so this uses a trap-free cell.
			const int featureCell = 7;
			level->map[static_cast<std::size_t>(featureCell)] =
			    levels::Terrain::GRASS;
			spdn::Dungeon::depth = 1;
			const spd::Ref<noosa::Image> grass1 =
			    tiles::TerrainFeaturesTilemap::tile(
			        featureCell, levels::Terrain::GRASS);
			check(grass1 != nullptr, "tile() resolves grass");
			if (grass1 != nullptr) {
				checkFeatureFrame(grass1->frame(), 132, "grass at stage 0");
			}
			spdn::Dungeon::depth = 6;
			const spd::Ref<noosa::Image> grass2 =
			    tiles::TerrainFeaturesTilemap::tile(
			        featureCell, levels::Terrain::GRASS);
			check(grass2 != nullptr, "tile() resolves grass at depth 6");
			if (grass2 != nullptr) {
				checkFeatureFrame(grass2->frame(), 148, "grass at stage 1");
			}

			// Statues use 136 + 16*stage.
			const spd::Ref<noosa::Image> statue =
			    tiles::TerrainFeaturesTilemap::tile(
			        featureCell, levels::Terrain::STATUE);
			check(statue != nullptr, "tile() resolves a statue");
			if (statue != nullptr) {
				checkFeatureFrame(statue->frame(), 152,
				                  "statue at stage 1");
			}

			// Depth 21 on LastShopLevel drops the stage by one (:69-71).
			level->dottedName =
			    "com.shatteredpixel.shatteredpixeldungeon.levels."
			    "LastShopLevel";
			spdn::Dungeon::depth = 21;
			const spd::Ref<noosa::Image> shopGrass =
			    tiles::TerrainFeaturesTilemap::tile(
			        featureCell, levels::Terrain::GRASS);
			check(shopGrass != nullptr, "tile() resolves shop grass");
			if (shopGrass != nullptr) {
				checkFeatureFrame(shopGrass->frame(), 180,
				                  "LastShopLevel drops the stage");
			}
		}

		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::depth = oldDepth;
		tiles::DungeonTileSheet::tileVariance = oldVariance;
	}

	step("done");
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave47_item_art: all %d checks passed\n", g_checks);
	return 0;
}
