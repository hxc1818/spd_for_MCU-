// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.sprites.ItemSpriteSheet.
// See ItemSpriteSheet.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace sprites {

// Java's static{} blocks, run in declaration order while `film` initialises.
// `assignItemRect` is Java's private helper with the film passed explicitly:
// the film does not exist yet while this function builds it.
watabou::noosa::TextureFilm ItemSpriteSheet::buildFilm() {
	watabou::noosa::TextureFilm f(TX_WIDTH, TX_HEIGHT, SIZE, SIZE);

	auto assignItemRect = [&f](int item, int width, int height) {
		const int x = (item % WIDTH) * SIZE;
		const int y = (item / WIDTH) * SIZE;
		f.add(item, static_cast<float>(x), static_cast<float>(y),
		      static_cast<float>(x + width), static_cast<float>(y + height));
	};

	// Java (:69-88): placeholders.
	assignItemRect(SOMETHING, 8, 13);
	assignItemRect(WEAPON_HOLDER, 14, 14);
	assignItemRect(ARMOR_HOLDER, 14, 12);
	assignItemRect(MISSILE_HOLDER, 15, 15);
	assignItemRect(WAND_HOLDER, 14, 14);
	assignItemRect(RING_HOLDER, 8, 10);
	assignItemRect(ARTIFACT_HOLDER, 15, 15);
	assignItemRect(TRINKET_HOLDER, 16, 11);
	assignItemRect(FOOD_HOLDER, 15, 11);
	assignItemRect(BOMB_HOLDER, 10, 13);
	assignItemRect(POTION_HOLDER, 12, 14);
	assignItemRect(SEED_HOLDER, 10, 10);
	assignItemRect(SCROLL_HOLDER, 15, 14);
	assignItemRect(STONE_HOLDER, 14, 12);
	assignItemRect(ELIXIR_HOLDER, 12, 14);
	assignItemRect(SPELL_HOLDER, 8, 16);
	assignItemRect(MOB_HOLDER, 15, 14);
	assignItemRect(DOCUMENT_HOLDER, 10, 11);

	// Java (:102-114): uncollectible / world effects.
	assignItemRect(GOLD, 15, 13);
	assignItemRect(ENERGY, 16, 16);

	assignItemRect(DEWDROP, 10, 9);
	assignItemRect(PETAL, 8, 8);
	assignItemRect(SANDBAG, 10, 10);
	assignItemRect(SPIRIT_ARROW, 11, 11);

	assignItemRect(TENGU_BOMB, 10, 10);
	assignItemRect(TENGU_SHOCKER, 10, 10);
	assignItemRect(GEO_BOULDER, 16, 15);

	// Java (:125-134): containers.
	assignItemRect(BONES, 14, 11);
	assignItemRect(REMAINS, 14, 11);
	assignItemRect(TOMB, 14, 15);
	assignItemRect(GRAVE, 14, 15);
	assignItemRect(CHEST, 16, 14);
	assignItemRect(LOCKED_CHEST, 16, 14);
	assignItemRect(CRYSTAL_CHEST, 16, 14);
	assignItemRect(EBONY_CHEST, 16, 14);

	// Java (:161-189): misc consumables.
	assignItemRect(ANKH, 10, 16);
	assignItemRect(STYLUS, 12, 13);

	assignItemRect(SEAL, 13, 13);
	assignItemRect(TORCH, 12, 15);
	assignItemRect(BEACON, 16, 15);

	assignItemRect(HONEYPOT, 14, 12);
	assignItemRect(SHATTPOT, 14, 12);
	assignItemRect(IRON_KEY, 8, 14);
	assignItemRect(GOLDEN_KEY, 8, 14);
	assignItemRect(CRYSTAL_KEY, 8, 14);
	assignItemRect(WORN_KEY, 8, 14);
	assignItemRect(MASK, 11, 9);
	assignItemRect(CROWN, 13, 7);
	assignItemRect(AMULET, 16, 16);
	assignItemRect(MASTERY, 13, 16);
	assignItemRect(KIT, 16, 15);

	assignItemRect(SEAL_SHARD, 12, 12);
	assignItemRect(BROKEN_STAFF, 14, 10);
	assignItemRect(CLOAK_SCRAP, 9, 9);
	assignItemRect(BOW_FRAGMENT, 12, 9);
	assignItemRect(BROKEN_HILT, 9, 9);
	assignItemRect(TORN_PAGE, 11, 13);

	assignItemRect(TRINKET_CATA, 12, 11);

	// Java (:205-218): bombs.
	assignItemRect(BOMB, 10, 13);
	assignItemRect(DBL_BOMB, 14, 13);
	assignItemRect(FIRE_BOMB, 13, 12);
	assignItemRect(FROST_BOMB, 13, 12);
	assignItemRect(REGROWTH_BOMB, 13, 12);
	assignItemRect(SMOKE_BOMB, 13, 12);
	assignItemRect(FLASHBANG, 10, 13);
	assignItemRect(HOLY_BOMB, 10, 13);
	assignItemRect(WOOLY_BOMB, 10, 13);
	assignItemRect(NOISEMAKER, 10, 13);
	assignItemRect(ARCANE_BOMB, 10, 13);
	assignItemRect(SHRAPNEL_BOMB, 10, 13);

	// Java (:227-234): tier-1 weapons.
	assignItemRect(WORN_SHORTSWORD, 13, 13);
	assignItemRect(CUDGEL, 15, 15);
	assignItemRect(GLOVES, 12, 16);
	assignItemRect(RAPIER, 13, 14);
	assignItemRect(DAGGER, 12, 13);
	assignItemRect(MAGES_STAFF, 15, 16);

	// Java (:243-250): tier-2 weapons.
	assignItemRect(SHORTSWORD, 13, 13);
	assignItemRect(HAND_AXE, 12, 14);
	assignItemRect(SPEAR, 16, 16);
	assignItemRect(QUARTERSTAFF, 16, 16);
	assignItemRect(DIRK, 13, 14);
	assignItemRect(SICKLE, 15, 15);

	// Java (:259-266): tier-3 weapons.
	assignItemRect(SWORD, 14, 14);
	assignItemRect(MACE, 15, 15);
	assignItemRect(SCIMITAR, 13, 16);
	assignItemRect(ROUND_SHIELD, 16, 16);
	assignItemRect(SAI, 16, 16);
	assignItemRect(WHIP, 14, 14);

	// Java (:276-284): tier-4 weapons.
	assignItemRect(LONGSWORD, 15, 15);
	assignItemRect(BATTLE_AXE, 16, 16);
	assignItemRect(FLAIL, 14, 14);
	assignItemRect(RUNIC_BLADE, 14, 14);
	assignItemRect(ASSASSINS_BLADE, 14, 15);
	assignItemRect(CROSSBOW, 15, 15);
	assignItemRect(KATANA, 15, 16);

	// Java (:294-302): tier-5 weapons.
	assignItemRect(GREATSWORD, 16, 16);
	assignItemRect(WAR_HAMMER, 16, 16);
	assignItemRect(GLAIVE, 16, 16);
	assignItemRect(GREATAXE, 12, 16);
	assignItemRect(GREATSHIELD, 12, 16);
	assignItemRect(GAUNTLETS, 13, 15);
	assignItemRect(WAR_SCYTHE, 14, 15);

	// Java (:329-351): missile weapons.
	assignItemRect(SPIRIT_BOW, 16, 16);

	assignItemRect(THROWING_SPIKE, 11, 10);
	assignItemRect(THROWING_KNIFE, 12, 13);
	assignItemRect(THROWING_STONE, 12, 10);

	assignItemRect(FISHING_SPEAR, 11, 11);
	assignItemRect(SHURIKEN, 12, 12);
	assignItemRect(THROWING_CLUB, 12, 12);

	assignItemRect(THROWING_SPEAR, 13, 13);
	assignItemRect(BOLAS, 15, 14);
	assignItemRect(KUNAI, 15, 15);

	assignItemRect(JAVELIN, 16, 16);
	assignItemRect(TOMAHAWK, 13, 13);
	assignItemRect(BOOMERANG, 14, 14);

	assignItemRect(TRIDENT, 16, 16);
	assignItemRect(THROWING_HAMMER, 12, 12);
	assignItemRect(FORCE_CUBE, 11, 12);

	// Java (:367-370): darts.
	for (int i = DARTS; i < DARTS + 16; i++) {
		assignItemRect(i, 15, 15);
	}

	// Java (:384-396): armor.
	assignItemRect(ARMOR_CLOTH, 15, 12);
	assignItemRect(ARMOR_LEATHER, 14, 13);
	assignItemRect(ARMOR_MAIL, 14, 12);
	assignItemRect(ARMOR_SCALE, 14, 11);
	assignItemRect(ARMOR_PLATE, 12, 12);
	assignItemRect(ARMOR_WARRIOR, 12, 12);
	assignItemRect(ARMOR_MAGE, 15, 15);
	assignItemRect(ARMOR_ROGUE, 14, 12);
	assignItemRect(ARMOR_HUNTRESS, 13, 15);
	assignItemRect(ARMOR_DUELIST, 12, 13);
	assignItemRect(ARMOR_CLERIC, 13, 14);

	// Java (:414-417): wands.
	for (int i = WANDS; i < WANDS + 16; i++) {
		assignItemRect(i, 14, 14);
	}

	// Java (:432-435): rings.
	for (int i = RINGS; i < RINGS + 16; i++) {
		assignItemRect(i, 8, 10);
	}

	// Java (:463-489): artifacts.
	assignItemRect(ARTIFACT_CLOAK, 9, 15);
	assignItemRect(ARTIFACT_ARMBAND, 16, 13);
	assignItemRect(ARTIFACT_CAPE, 16, 14);
	assignItemRect(ARTIFACT_TALISMAN, 15, 13);
	assignItemRect(ARTIFACT_HOURGLASS, 13, 16);
	assignItemRect(ARTIFACT_TOOLKIT, 15, 13);
	assignItemRect(ARTIFACT_SPELLBOOK, 13, 16);
	assignItemRect(ARTIFACT_BEACON, 16, 16);
	assignItemRect(ARTIFACT_CHAINS, 16, 16);
	assignItemRect(ARTIFACT_HORN1, 15, 15);
	assignItemRect(ARTIFACT_HORN2, 15, 15);
	assignItemRect(ARTIFACT_HORN3, 15, 15);
	assignItemRect(ARTIFACT_HORN4, 15, 15);
	assignItemRect(ARTIFACT_CHALICE1, 12, 15);
	assignItemRect(ARTIFACT_CHALICE2, 12, 15);
	assignItemRect(ARTIFACT_CHALICE3, 12, 15);
	assignItemRect(ARTIFACT_SANDALS, 16, 6);
	assignItemRect(ARTIFACT_SHOES, 16, 6);
	assignItemRect(ARTIFACT_BOOTS, 16, 9);
	assignItemRect(ARTIFACT_GREAVES, 16, 14);
	assignItemRect(ARTIFACT_ROSE1, 14, 14);
	assignItemRect(ARTIFACT_ROSE2, 14, 14);
	assignItemRect(ARTIFACT_ROSE3, 14, 14);
	assignItemRect(ARTIFACT_TOME, 14, 16);
	assignItemRect(ARTIFACT_KEY, 8, 16);

	// Java (:509-527): trinkets.
	assignItemRect(RAT_SKULL, 16, 11);
	assignItemRect(PARCHMENT_SCRAP, 10, 14);
	assignItemRect(PETRIFIED_SEED, 9, 9);
	assignItemRect(EXOTIC_CRYSTALS, 15, 13);
	assignItemRect(MOSSY_CLUMP, 12, 11);
	assignItemRect(SUNDIAL, 16, 12);
	assignItemRect(CLOVER, 11, 15);
	assignItemRect(TRAP_MECHANISM, 13, 15);
	assignItemRect(MIMIC_TOOTH, 8, 15);
	assignItemRect(WONDROUS_RESIN, 12, 11);
	assignItemRect(EYE_OF_NEWT, 12, 12);
	assignItemRect(SALT_CUBE, 12, 13);
	assignItemRect(BLOOD_VIAL, 6, 15);
	assignItemRect(OBLIVION_SHARD, 7, 14);
	assignItemRect(CHAOTIC_CENSER, 13, 15);
	assignItemRect(FERRET_TUFT, 16, 15);
	assignItemRect(SPYGLASS, 15, 15);

	// Java (:544-548): scrolls, then the arcane resin override.
	for (int i = SCROLLS; i < SCROLLS + 16; i++) {
		assignItemRect(i, 15, 14);
	}
	assignItemRect(ARCANE_RESIN, 12, 11);

	// Java (:563-566): exotic scrolls.
	for (int i = EXOTIC_SCROLLS; i < EXOTIC_SCROLLS + 16; i++) {
		assignItemRect(i, 15, 14);
	}

	// Java (:581-584): stones.
	for (int i = STONES; i < STONES + 16; i++) {
		assignItemRect(i, 14, 12);
	}

	// Java (:601-605): potions, then the liquid metal override.
	for (int i = POTIONS; i < POTIONS + 16; i++) {
		assignItemRect(i, 12, 14);
	}
	assignItemRect(LIQUID_METAL, 8, 15);

	// Java (:620-623): exotic potions.
	for (int i = EXOTIC_POTIONS; i < EXOTIC_POTIONS + 16; i++) {
		assignItemRect(i, 12, 13);
	}

	// Java (:638-641): seeds.
	for (int i = SEEDS; i < SEEDS + 16; i++) {
		assignItemRect(i, 10, 10);
	}

	// Java (:660-668): the brew/elixir row, then the brew overrides. The loop
	// covers BREWS..BREWS+15, which includes the eight ELIXIRS slots.
	for (int i = BREWS; i < BREWS + 16; i++) {
		assignItemRect(i, 12, 14);
	}

	assignItemRect(BREW_INFERNAL, 11, 13);
	assignItemRect(BREW_BLIZZARD, 11, 13);
	assignItemRect(BREW_UNSTABLE, 11, 13);
	assignItemRect(BREW_AQUA, 9, 11);

	// Java (:687-705): spells.
	assignItemRect(WILD_ENERGY, 6, 15);
	assignItemRect(PHASE_SHIFT, 12, 10);
	assignItemRect(TELE_GRAB, 10, 10);
	assignItemRect(UNSTABLE_SPELL, 12, 13);

	assignItemRect(CURSE_INFUSE, 10, 16);
	assignItemRect(MAGIC_INFUSE, 10, 14);
	assignItemRect(ALCHEMIZE, 12, 12);
	assignItemRect(RECYCLE, 12, 13);

	assignItemRect(RECLAIM_TRAP, 14, 11);
	assignItemRect(RETURN_BEACON, 8, 16);
	assignItemRect(SUMMON_ELE, 8, 16);
	assignItemRect(SUMMON_ELE_FIRE, 8, 16);
	assignItemRect(SUMMON_ELE_FROST, 8, 16);
	assignItemRect(SUMMON_ELE_SHOCK, 8, 16);
	assignItemRect(SUMMON_ELE_CHAOS, 8, 16);

	// Java (:721-735): food.
	assignItemRect(MEAT, 15, 11);
	assignItemRect(STEAK, 15, 11);
	assignItemRect(STEWED, 15, 11);
	assignItemRect(OVERPRICED, 14, 11);
	assignItemRect(CARPACCIO, 15, 11);
	assignItemRect(RATION, 16, 12);
	assignItemRect(PASTY, 16, 11);
	assignItemRect(MEAT_PIE, 16, 12);
	assignItemRect(BLANDFRUIT, 9, 12);
	assignItemRect(BLAND_CHUNKS, 14, 6);
	assignItemRect(BERRY, 9, 11);
	assignItemRect(PHANTOM_MEAT, 15, 11);
	assignItemRect(SUPPLY_RATION, 16, 12);

	// Java (:748-759): holiday food.
	assignItemRect(STEAMED_FISH, 16, 12);
	assignItemRect(FISH_LEFTOVER, 16, 12);
	assignItemRect(CHOC_AMULET, 16, 16);
	assignItemRect(EASTER_EGG, 12, 14);
	assignItemRect(RAINBOW_POTION, 12, 14);
	assignItemRect(SHATTERED_CAKE, 14, 13);
	assignItemRect(PUMPKIN_PIE, 16, 12);
	assignItemRect(VANILLA_CAKE, 14, 13);
	assignItemRect(CANDY_CANE, 13, 16);
	assignItemRect(SPARKLING_POTION, 7, 16);

	// Java (:772-783): quest items.
	assignItemRect(DUST, 12, 11);
	assignItemRect(CANDLE, 12, 12);
	assignItemRect(EMBER, 12, 11);
	assignItemRect(PICKAXE, 14, 14);
	assignItemRect(ORE, 15, 15);
	assignItemRect(TOKEN, 12, 12);
	assignItemRect(BLOB, 10, 9);
	assignItemRect(SHARD, 8, 10);
	assignItemRect(ESCAPE, 8, 16);
	assignItemRect(STATUE, 10, 16);

	// Java (:793-801): bags.
	assignItemRect(WATERSKIN, 16, 14);
	assignItemRect(BACKPACK, 16, 16);
	assignItemRect(POUCH, 14, 15);
	assignItemRect(HOLDER, 16, 16);
	assignItemRect(BANDOLIER, 15, 16);
	assignItemRect(HOLSTER, 15, 16);
	assignItemRect(VIAL, 12, 12);

	// Java (:811-819): documents.
	assignItemRect(GUIDE_PAGE, 10, 11);
	assignItemRect(ALCH_PAGE, 10, 11);
	assignItemRect(SEWER_PAGE, 10, 11);
	assignItemRect(PRISON_PAGE, 10, 11);
	assignItemRect(CAVES_PAGE, 10, 11);
	assignItemRect(CITY_PAGE, 10, 11);
	assignItemRect(HALLS_PAGE, 10, 11);

	return f;
}

// Java: textures come from Assets; the caller supplies the same two sheets
// once (or initFromAssets resolves them).
void ItemSpriteSheet::init(const spd::Ref<watabou::noosa::Texture>& items,
                           const spd::Ref<watabou::noosa::Texture>& icons) {
	itemsTexture_ = items;
	Icons::init(icons);
}

// Port-only: Assets.Sprites.ITEMS / ITEM_ICONS through the texture cache.
void ItemSpriteSheet::initFromAssets() {
	itemsTexture_ = watabou::noosa::Texture::get(Assets::Sprites::ITEMS);
	const spd::Ref<watabou::noosa::Texture> icons =
	    watabou::noosa::Texture::get(Assets::Sprites::ITEM_ICONS);
	if (icons != nullptr) {
		Icons::init(icons);
	}
}

const spd::Ref<watabou::noosa::Texture>& ItemSpriteSheet::itemsTexture() {
	return itemsTexture_;
}

const spd::Ref<watabou::noosa::Texture>& ItemSpriteSheet::iconsTexture() {
	return iconsTexture_;
}

// Java (:827): the icon film is sliced from Assets.Sprites.ITEM_ICONS.
void ItemSpriteSheet::Icons::init(
    const spd::Ref<watabou::noosa::Texture>& iconTexture) {
	SPD_ASSERT(iconTexture != nullptr,
	           "ItemSpriteSheet::Icons::init: null icon texture");
	iconsTexture_ = iconTexture;
	film = std::make_unique<watabou::noosa::TextureFilm>(iconTexture, SIZE, SIZE);

	// Java (:853-866): ring icons.
	assignIconRect(RING_ACCURACY, 7, 7);
	assignIconRect(RING_ARCANA, 7, 7);
	assignIconRect(RING_ELEMENTS, 7, 7);
	assignIconRect(RING_ENERGY, 7, 5);
	assignIconRect(RING_EVASION, 7, 7);
	assignIconRect(RING_FORCE, 5, 6);
	assignIconRect(RING_FUROR, 7, 6);
	assignIconRect(RING_HASTE, 6, 6);
	assignIconRect(RING_MIGHT, 7, 7);
	assignIconRect(RING_SHARPSHOOT, 7, 7);
	assignIconRect(RING_TENACITY, 6, 6);
	assignIconRect(RING_WEALTH, 7, 6);

	// Java (:883-896): scroll icons.
	assignIconRect(SCROLL_UPGRADE, 7, 7);
	assignIconRect(SCROLL_IDENTIFY, 4, 7);
	assignIconRect(SCROLL_REMCURSE, 7, 7);
	assignIconRect(SCROLL_MIRRORIMG, 7, 5);
	assignIconRect(SCROLL_RECHARGE, 7, 5);
	assignIconRect(SCROLL_TELEPORT, 7, 7);
	assignIconRect(SCROLL_LULLABY, 7, 6);
	assignIconRect(SCROLL_MAGICMAP, 7, 7);
	assignIconRect(SCROLL_RAGE, 6, 6);
	assignIconRect(SCROLL_RETRIB, 5, 6);
	assignIconRect(SCROLL_TERROR, 5, 7);
	assignIconRect(SCROLL_TRANSMUTE, 7, 7);

	// Java (:911-924): exotic scroll icons.
	assignIconRect(SCROLL_ENCHANT, 7, 7);
	assignIconRect(SCROLL_DIVINATE, 7, 6);
	assignIconRect(SCROLL_ANTIMAGIC, 7, 7);
	assignIconRect(SCROLL_PRISIMG, 5, 7);
	assignIconRect(SCROLL_MYSTENRG, 7, 5);
	assignIconRect(SCROLL_PASSAGE, 5, 7);
	assignIconRect(SCROLL_SIREN, 7, 6);
	assignIconRect(SCROLL_FORESIGHT, 7, 5);
	assignIconRect(SCROLL_CHALLENGE, 7, 7);
	assignIconRect(SCROLL_PSIBLAST, 5, 6);
	assignIconRect(SCROLL_DREAD, 5, 7);
	assignIconRect(SCROLL_METAMORPH, 7, 7);

	// Java (:941-954): potion icons.
	assignIconRect(POTION_STRENGTH, 7, 7);
	assignIconRect(POTION_HEALING, 6, 7);
	assignIconRect(POTION_MINDVIS, 7, 5);
	assignIconRect(POTION_FROST, 7, 7);
	assignIconRect(POTION_LIQFLAME, 5, 7);
	assignIconRect(POTION_TOXICGAS, 7, 7);
	assignIconRect(POTION_HASTE, 6, 6);
	assignIconRect(POTION_INVIS, 5, 7);
	assignIconRect(POTION_LEVITATE, 6, 7);
	assignIconRect(POTION_PARAGAS, 7, 7);
	assignIconRect(POTION_PURITY, 5, 7);
	assignIconRect(POTION_EXP, 7, 7);

	// Java (:969-982): exotic potion icons.
	assignIconRect(POTION_MASTERY, 7, 7);
	assignIconRect(POTION_SHIELDING, 6, 6);
	assignIconRect(POTION_MAGISIGHT, 7, 5);
	assignIconRect(POTION_SNAPFREEZ, 7, 7);
	assignIconRect(POTION_DRGBREATH, 7, 7);
	assignIconRect(POTION_CORROGAS, 7, 7);
	assignIconRect(POTION_STAMINA, 6, 6);
	assignIconRect(POTION_SHROUDFOG, 7, 7);
	assignIconRect(POTION_STRMCLOUD, 7, 7);
	assignIconRect(POTION_EARTHARMR, 6, 6);
	assignIconRect(POTION_CLEANSE, 7, 7);
	assignIconRect(POTION_DIVINE, 7, 7);
}

// Port-only lazy retry accessor: Java builds the icon film at class load from
// an asset that always exists. The port can run before the HAL loader is
// installed, so a miss must never become final (the UiAtlas late-loading
// rule): resolve the sheet through uiAtlas() on every call and rebuild the
// film when it appears late or changes identity (e.g. after a cache clear).
const watabou::noosa::TextureFilm* ItemSpriteSheet::Icons::ensureFilm() {
	const spd::Ref<watabou::noosa::Texture>& icons =
	    ui::uiAtlas(Assets::Sprites::ITEM_ICONS);
	if (icons == nullptr ||
	    ui::uiAtlasIsFallback(Assets::Sprites::ITEM_ICONS, icons)) {
		// Still headless: keep the last successful film (if any) and retry
		// next call. The neutral UiAtlas stand-in is never sliced as art.
		return film.get();
	}
	if (film == nullptr || iconsTexture_ != icons) {
		init(icons);
	}
	return film.get();
}

// Java (:834-838): private static void assignIconRect( int item, int width,
// int height ) { int x = (item % WIDTH) * SIZE; int y = (item / WIDTH) * SIZE;
// film.add( item, x, y, x+width, y+height); }
void ItemSpriteSheet::Icons::assignIconRect(int item, int width, int height) {
	const int x = (item % WIDTH) * SIZE;
	const int y = (item / WIDTH) * SIZE;
	film->add(item, static_cast<float>(x), static_cast<float>(y),
	          static_cast<float>(x + width), static_cast<float>(y + height));
}

// Java assigns an icon id in each item class's instance initializer
// (`icon = ItemSpriteSheet.Icons.<NAME>;`). Those assignments are documented
// as unported asset ids in the item headers, so the exact Java id is kept here
// by JVM class name until the item classes carry their own field.
int ItemSpriteSheet::Icons::iconFor(const char* javaClassName) {
	if (javaClassName == nullptr) return -1;

	struct Entry {
		const char* className;
		int icon;
	};

	// One row per Java assignment, grouped like the Icons block (rings,
	// scrolls, exotic scrolls, potions, exotic potions).
	static const Entry kEntries[] = {
	    // Rings (Java RingOf*.java instance initializers).
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfAccuracy", RING_ACCURACY},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfArcana", RING_ARCANA},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfElements", RING_ELEMENTS},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEnergy", RING_ENERGY},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEvasion", RING_EVASION},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce", RING_FORCE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfFuror", RING_FUROR},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste", RING_HASTE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight", RING_MIGHT},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfSharpshooting", RING_SHARPSHOOT},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity", RING_TENACITY},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth", RING_WEALTH},
	    // Scrolls.
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify", SCROLL_IDENTIFY},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby", SCROLL_LULLABY},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping", SCROLL_MAGICMAP},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMirrorImage", SCROLL_MIRRORIMG},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage", SCROLL_RAGE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging", SCROLL_RECHARGE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse", SCROLL_REMCURSE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution", SCROLL_RETRIB},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation", SCROLL_TELEPORT},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror", SCROLL_TERROR},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation", SCROLL_TRANSMUTE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade", SCROLL_UPGRADE},
	    // Exotic scrolls.
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfAntiMagic", SCROLL_ANTIMAGIC},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfChallenge", SCROLL_CHALLENGE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfDivination", SCROLL_DIVINATE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfDread", SCROLL_DREAD},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfEnchantment", SCROLL_ENCHANT},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfForesight", SCROLL_FORESIGHT},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfMetamorphosis", SCROLL_METAMORPH},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfMysticalEnergy", SCROLL_MYSTENRG},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPassage", SCROLL_PASSAGE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPrismaticImage", SCROLL_PRISIMG},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPsionicBlast", SCROLL_PSIBLAST},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfSirensSong", SCROLL_SIREN},
	    // Potions.
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience", POTION_EXP},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost", POTION_FROST},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste", POTION_HASTE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing", POTION_HEALING},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility", POTION_INVIS},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation", POTION_LEVITATE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame", POTION_LIQFLAME},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfMindVision", POTION_MINDVIS},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas", POTION_PARAGAS},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity", POTION_PURITY},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength", POTION_STRENGTH},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas", POTION_TOXICGAS},
	    // Exotic potions.
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfCleansing", POTION_CLEANSE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfCorrosiveGas", POTION_CORROGAS},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfDivineInspiration", POTION_DIVINE},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfDragonsBreath", POTION_DRGBREATH},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfEarthenArmor", POTION_EARTHARMR},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfMagicalSight", POTION_MAGISIGHT},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfMastery", POTION_MASTERY},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfShielding", POTION_SHIELDING},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfShroudingFog", POTION_SHROUDFOG},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfSnapFreeze", POTION_SNAPFREEZ},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStamina", POTION_STAMINA},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStormClouds", POTION_STRMCLOUD},
	};

	for (const Entry& entry : kEntries) {
		if (std::strcmp(entry.className, javaClassName) == 0) return entry.icon;
	}
	return -1;
}

}  // namespace sprites
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
