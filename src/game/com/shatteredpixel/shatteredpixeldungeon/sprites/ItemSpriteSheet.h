// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.sprites.ItemSpriteSheet
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   ItemSpriteSheet.java (988 lines)
//
// WHAT IS PORTED: every id constant of the outer sheet and of the nested
// Icons sheet, with Java's names, values and access modifiers, and every film
// rectangle from the Java static blocks. `xy()` and the sheet geometry
// (SIZE 16, 256x512) are exactly Java's.
//
// DEVIATIONS (forced by the C++ port, documented rather than hidden):
//  * Assets.Sprites.ITEMS / ITEM_ICONS do not exist here (Assets is a separate
//    batch). The outer film is built from the texture SIZE alone through
//    TextureFilm's size-only constructor, so it needs no GL or texture at all.
//    The Icons film does need the icon texture's dimensions, so it is built by
//    init( items, icons ) (Java builds it at class load from Assets).
//    ItemSpriteSheet::init() also installs the items texture ItemSprite draws
//    with. Call it once at startup before creating sprites or icons.
//  * Icons::film is a std::unique_ptr because Java's field is created at class
//    load, before any texture could be supplied here; after init() the Java
//    spelling `Icons.film.get(id)` reads `Icons::film->get(id)`.
//  * Icons::film is a one-shot cache (init() builds it once), so a lookup that
//    ran before the asset loader was installed would stay null forever.
//    ensureFilm() is the port-only retrying accessor: it resolves the sheet
//    through ui::uiAtlas( ITEM_ICONS) and rebuilds the film when the real sheet
//    appears or changes identity. Draw callers use it; the raw field stays for
//    the Java-style reads and existing tests.
//  * The Java static{} blocks run in declaration order at class load. Here
//    buildFilm() runs all of them in Java's order while the outer film is
//    dynamically initialised; Icons::init() does the same for the icons.
//  * Java declares each private block base (PLACEHOLDERS, WEP_TIER1, ...)
//    directly above its block. They are grouped in one private section here so
//    the public constants can stay in Java order; names and values are
//    unchanged and every block keeps its Java line range.
#pragma once

#include <memory>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace sprites {

namespace detail {

// Java's private xy( x, y ) on both sheets: x -= 1; y -= 1; return x + WIDTH*y.
// The sheet width is a parameter because each nested scope has its own WIDTH,
// and a constexpr member function of an incomplete class cannot be used in a
// static data member initializer (the class is still incomplete there).
constexpr int xy(int x, int y, int width) {
	return (x - 1) + width * (y - 1);
}

}  // namespace detail

class ItemSpriteSheet {
public:
	// Java (:29): public static final int SIZE = 16;
	static constexpr int SIZE = 16;

private:
	// Java (:31-34).
	static constexpr int TX_WIDTH = 256;
	static constexpr int TX_HEIGHT = 512;
	static constexpr int WIDTH = TX_WIDTH / SIZE;

	// Java (:38-41): private static int xy(int x, int y) { x -= 1; y -= 1;
	//                return x + WIDTH*y; } -- detail::xy above.

	// The private block bases, in Java declaration order (see the header note).
	static constexpr int PLACEHOLDERS = detail::xy(1, 1, WIDTH);      // Java (:49)
	static constexpr int UNCOLLECTIBLE = detail::xy(3, 2, WIDTH);     // Java (:90)
	static constexpr int CONTAINERS = detail::xy(1, 3, WIDTH);        // Java (:116)
	static constexpr int MISC_CONSUMABLE = detail::xy(1, 4, WIDTH);   // Java (:136)
	static constexpr int BOMBS = detail::xy(1, 6, WIDTH);             // Java (:191)
	static constexpr int WEP_TIER1 = detail::xy(1, 7, WIDTH);         // Java (:220)
	static constexpr int WEP_TIER2 = detail::xy(9, 7, WIDTH);         // Java (:236)
	static constexpr int WEP_TIER3 = detail::xy(1, 8, WIDTH);         // Java (:252)
	static constexpr int WEP_TIER4 = detail::xy(9, 8, WIDTH);         // Java (:268)
	static constexpr int WEP_TIER5 = detail::xy(1, 9, WIDTH);         // Java (:286)
	static constexpr int MISSILE_WEP = detail::xy(1, 10, WIDTH);      // Java (:306)
	static constexpr int ARMOR = detail::xy(1, 12, WIDTH);            // Java (:372)
	static constexpr int WANDS = detail::xy(1, 14, WIDTH);            // Java (:400)
	static constexpr int RINGS = detail::xy(1, 15, WIDTH);            // Java (:419)
	static constexpr int ARTIFACTS = detail::xy(1, 16, WIDTH);        // Java (:437)
	static constexpr int TRINKETS = detail::xy(1, 18, WIDTH);         // Java (:491)
	static constexpr int SCROLLS = detail::xy(1, 20, WIDTH);          // Java (:529)
	static constexpr int EXOTIC_SCROLLS = detail::xy(1, 21, WIDTH);   // Java (:550)
	static constexpr int STONES = detail::xy(1, 22, WIDTH);           // Java (:568)
	static constexpr int POTIONS = detail::xy(1, 23, WIDTH);          // Java (:586)
	static constexpr int EXOTIC_POTIONS = detail::xy(1, 24, WIDTH);   // Java (:607)
	static constexpr int SEEDS = detail::xy(1, 25, WIDTH);            // Java (:625)
	static constexpr int BREWS = detail::xy(1, 26, WIDTH);            // Java (:643)
	static constexpr int ELIXIRS = detail::xy(9, 26, WIDTH);          // Java (:651)
	static constexpr int SPELLS = detail::xy(1, 27, WIDTH);           // Java (:670)
	static constexpr int FOOD = detail::xy(1, 28, WIDTH);             // Java (:707)
	static constexpr int HOLIDAY_FOOD = detail::xy(1, 29, WIDTH);     // Java (:737)
	static constexpr int QUEST = detail::xy(1, 30, WIDTH);            // Java (:761)
	static constexpr int BAGS = detail::xy(1, 31, WIDTH);             // Java (:785)
	static constexpr int DOCUMENTS = detail::xy(1, 32, WIDTH);        // Java (:803)

	// Fills every film rect below. Defined in the .cpp so it can see all the
	// constants regardless of their declaration order in this header.
	static watabou::noosa::TextureFilm buildFilm();

public:
	// Java (:36): public static TextureFilm film =
	//                 new TextureFilm( TX_WIDTH, TX_HEIGHT, SIZE, SIZE );
	inline static watabou::noosa::TextureFilm film = buildFilm();

	// Installs the two textures Assets would provide: `items` is the sheet
	// ItemSprite draws with, `icons` sizes the Icons film. Both must be alive
	// for the rest of the run (they are only borrowed, not copied).
	static void init(const spd::Ref<watabou::noosa::Texture>& items,
	                 const spd::Ref<watabou::noosa::Texture>& icons);

	// Port-only: init() with the Java asset names, resolved through
	// Texture::get (Assets.Sprites.ITEMS / ITEM_ICONS). Headless-safe: a
	// missing sheet leaves that part unset instead of asserting.
	// GameMain calls this at boot.
	static void initFromAssets();

	// Java: Assets.Sprites.ITEMS, as installed by init(). Null before init().
	static const spd::Ref<watabou::noosa::Texture>& itemsTexture();

	// Java: Assets.Sprites.ITEM_ICONS, as installed by Icons::init() (or the
	// retrying Icons::ensureFilm()). The catalog grid's second icon
	// (WndJournal.addGridItems) draws Icons::film frames from this sheet.
	// Null before the first successful build.
	static const spd::Ref<watabou::noosa::Texture>& iconsTexture();

	// -------------------------------------------------------------------
	// Placeholders and default sprite (Java :49-88).
	// -------------------------------------------------------------------
	// Java (:50): SOMETHING is the default item sprite at position 0. May show
	// up ingame if there are bugs.
	static constexpr int SOMETHING = PLACEHOLDERS + 0;
	static constexpr int WEAPON_HOLDER = PLACEHOLDERS + 1;
	static constexpr int ARMOR_HOLDER = PLACEHOLDERS + 2;
	static constexpr int MISSILE_HOLDER = PLACEHOLDERS + 3;
	static constexpr int WAND_HOLDER = PLACEHOLDERS + 4;
	static constexpr int RING_HOLDER = PLACEHOLDERS + 5;
	static constexpr int ARTIFACT_HOLDER = PLACEHOLDERS + 6;
	static constexpr int TRINKET_HOLDER = PLACEHOLDERS + 7;
	static constexpr int FOOD_HOLDER = PLACEHOLDERS + 8;
	static constexpr int BOMB_HOLDER = PLACEHOLDERS + 9;
	static constexpr int POTION_HOLDER = PLACEHOLDERS + 10;
	static constexpr int SEED_HOLDER = PLACEHOLDERS + 11;
	static constexpr int SCROLL_HOLDER = PLACEHOLDERS + 12;
	static constexpr int STONE_HOLDER = PLACEHOLDERS + 13;
	static constexpr int ELIXIR_HOLDER = PLACEHOLDERS + 14;
	static constexpr int SPELL_HOLDER = PLACEHOLDERS + 15;
	static constexpr int MOB_HOLDER = PLACEHOLDERS + 16;
	static constexpr int DOCUMENT_HOLDER = PLACEHOLDERS + 17;

	// -------------------------------------------------------------------
	// Uncollectible / world effects (Java :90-114).
	// -------------------------------------------------------------------
	static constexpr int GOLD = UNCOLLECTIBLE + 0;
	static constexpr int ENERGY = UNCOLLECTIBLE + 1;

	static constexpr int DEWDROP = UNCOLLECTIBLE + 3;
	static constexpr int PETAL = UNCOLLECTIBLE + 4;
	static constexpr int SANDBAG = UNCOLLECTIBLE + 5;
	static constexpr int SPIRIT_ARROW = UNCOLLECTIBLE + 6;

	static constexpr int TENGU_BOMB = UNCOLLECTIBLE + 8;
	static constexpr int TENGU_SHOCKER = UNCOLLECTIBLE + 9;
	static constexpr int GEO_BOULDER = UNCOLLECTIBLE + 10;

	// -------------------------------------------------------------------
	// Containers (Java :116-134).
	// -------------------------------------------------------------------
	static constexpr int BONES = CONTAINERS + 0;
	static constexpr int REMAINS = CONTAINERS + 1;
	static constexpr int TOMB = CONTAINERS + 2;
	static constexpr int GRAVE = CONTAINERS + 3;
	static constexpr int CHEST = CONTAINERS + 4;
	static constexpr int LOCKED_CHEST = CONTAINERS + 5;
	static constexpr int CRYSTAL_CHEST = CONTAINERS + 6;
	static constexpr int EBONY_CHEST = CONTAINERS + 7;

	// -------------------------------------------------------------------
	// Misc consumables (Java :136-189).
	// -------------------------------------------------------------------
	static constexpr int ANKH = MISC_CONSUMABLE + 0;
	static constexpr int STYLUS = MISC_CONSUMABLE + 1;
	static constexpr int SEAL = MISC_CONSUMABLE + 2;
	static constexpr int TORCH = MISC_CONSUMABLE + 3;
	static constexpr int BEACON = MISC_CONSUMABLE + 4;
	static constexpr int HONEYPOT = MISC_CONSUMABLE + 5;
	static constexpr int SHATTPOT = MISC_CONSUMABLE + 6;
	static constexpr int IRON_KEY = MISC_CONSUMABLE + 7;
	static constexpr int GOLDEN_KEY = MISC_CONSUMABLE + 8;
	static constexpr int CRYSTAL_KEY = MISC_CONSUMABLE + 9;
	static constexpr int WORN_KEY = MISC_CONSUMABLE + 10;
	static constexpr int MASK = MISC_CONSUMABLE + 11;
	static constexpr int CROWN = MISC_CONSUMABLE + 12;
	static constexpr int AMULET = MISC_CONSUMABLE + 13;
	static constexpr int MASTERY = MISC_CONSUMABLE + 14;
	static constexpr int KIT = MISC_CONSUMABLE + 15;
	static constexpr int SEAL_SHARD = MISC_CONSUMABLE + 16;
	static constexpr int BROKEN_STAFF = MISC_CONSUMABLE + 17;
	static constexpr int CLOAK_SCRAP = MISC_CONSUMABLE + 18;
	static constexpr int BOW_FRAGMENT = MISC_CONSUMABLE + 19;
	static constexpr int BROKEN_HILT = MISC_CONSUMABLE + 20;
	static constexpr int TORN_PAGE = MISC_CONSUMABLE + 21;
	static constexpr int TRINKET_CATA = MISC_CONSUMABLE + 22;

	// -------------------------------------------------------------------
	// Bombs (Java :191-218).
	// -------------------------------------------------------------------
	static constexpr int BOMB = BOMBS + 0;
	static constexpr int DBL_BOMB = BOMBS + 1;
	static constexpr int FIRE_BOMB = BOMBS + 2;
	static constexpr int FROST_BOMB = BOMBS + 3;
	static constexpr int REGROWTH_BOMB = BOMBS + 4;
	static constexpr int SMOKE_BOMB = BOMBS + 5;
	static constexpr int FLASHBANG = BOMBS + 6;
	static constexpr int HOLY_BOMB = BOMBS + 7;
	static constexpr int WOOLY_BOMB = BOMBS + 8;
	static constexpr int NOISEMAKER = BOMBS + 9;
	static constexpr int ARCANE_BOMB = BOMBS + 10;
	static constexpr int SHRAPNEL_BOMB = BOMBS + 11;

	// -------------------------------------------------------------------
	// Tier-1 weapons (Java :220-234).
	// -------------------------------------------------------------------
	static constexpr int WORN_SHORTSWORD = WEP_TIER1 + 0;
	static constexpr int CUDGEL = WEP_TIER1 + 1;
	static constexpr int GLOVES = WEP_TIER1 + 2;
	static constexpr int RAPIER = WEP_TIER1 + 3;
	static constexpr int DAGGER = WEP_TIER1 + 4;
	static constexpr int MAGES_STAFF = WEP_TIER1 + 5;

	// -------------------------------------------------------------------
	// Tier-2 weapons (Java :236-250).
	// -------------------------------------------------------------------
	static constexpr int SHORTSWORD = WEP_TIER2 + 0;
	static constexpr int HAND_AXE = WEP_TIER2 + 1;
	static constexpr int SPEAR = WEP_TIER2 + 2;
	static constexpr int QUARTERSTAFF = WEP_TIER2 + 3;
	static constexpr int DIRK = WEP_TIER2 + 4;
	static constexpr int SICKLE = WEP_TIER2 + 5;

	// -------------------------------------------------------------------
	// Tier-3 weapons (Java :252-266).
	// -------------------------------------------------------------------
	static constexpr int SWORD = WEP_TIER3 + 0;
	static constexpr int MACE = WEP_TIER3 + 1;
	static constexpr int SCIMITAR = WEP_TIER3 + 2;
	static constexpr int ROUND_SHIELD = WEP_TIER3 + 3;
	static constexpr int SAI = WEP_TIER3 + 4;
	static constexpr int WHIP = WEP_TIER3 + 5;

	// -------------------------------------------------------------------
	// Tier-4 weapons (Java :268-284).
	// -------------------------------------------------------------------
	static constexpr int LONGSWORD = WEP_TIER4 + 0;
	static constexpr int BATTLE_AXE = WEP_TIER4 + 1;
	static constexpr int FLAIL = WEP_TIER4 + 2;
	static constexpr int RUNIC_BLADE = WEP_TIER4 + 3;
	static constexpr int ASSASSINS_BLADE = WEP_TIER4 + 4;
	static constexpr int CROSSBOW = WEP_TIER4 + 5;
	static constexpr int KATANA = WEP_TIER4 + 6;

	// -------------------------------------------------------------------
	// Tier-5 weapons (Java :286-302).
	// -------------------------------------------------------------------
	static constexpr int GREATSWORD = WEP_TIER5 + 0;
	static constexpr int WAR_HAMMER = WEP_TIER5 + 1;
	static constexpr int GLAIVE = WEP_TIER5 + 2;
	static constexpr int GREATAXE = WEP_TIER5 + 3;
	static constexpr int GREATSHIELD = WEP_TIER5 + 4;
	static constexpr int GAUNTLETS = WEP_TIER5 + 5;
	static constexpr int WAR_SCYTHE = WEP_TIER5 + 6;

	// Java (:304): 8 free slots.

	// -------------------------------------------------------------------
	// Missile weapons (Java :306-351).
	// -------------------------------------------------------------------
	static constexpr int SPIRIT_BOW = MISSILE_WEP + 0;

	static constexpr int THROWING_SPIKE = MISSILE_WEP + 1;
	static constexpr int THROWING_KNIFE = MISSILE_WEP + 2;
	static constexpr int THROWING_STONE = MISSILE_WEP + 3;

	static constexpr int FISHING_SPEAR = MISSILE_WEP + 4;
	static constexpr int SHURIKEN = MISSILE_WEP + 5;
	static constexpr int THROWING_CLUB = MISSILE_WEP + 6;

	static constexpr int THROWING_SPEAR = MISSILE_WEP + 7;
	static constexpr int BOLAS = MISSILE_WEP + 8;
	static constexpr int KUNAI = MISSILE_WEP + 9;

	static constexpr int JAVELIN = MISSILE_WEP + 10;
	static constexpr int TOMAHAWK = MISSILE_WEP + 11;
	static constexpr int BOOMERANG = MISSILE_WEP + 12;

	static constexpr int TRIDENT = MISSILE_WEP + 13;
	static constexpr int THROWING_HAMMER = MISSILE_WEP + 14;
	static constexpr int FORCE_CUBE = MISSILE_WEP + 15;

	// -------------------------------------------------------------------
	// Darts (Java :353-370).
	// -------------------------------------------------------------------
	// Java (:353): public static final int DARTS = detail::xy(1, 11, WIDTH); //16 slots
	static constexpr int DARTS = detail::xy(1, 11, WIDTH);
	static constexpr int DART = DARTS + 0;
	static constexpr int ROT_DART = DARTS + 1;
	static constexpr int INCENDIARY_DART = DARTS + 2;
	static constexpr int ADRENALINE_DART = DARTS + 3;
	static constexpr int HEALING_DART = DARTS + 4;
	static constexpr int CHILLING_DART = DARTS + 5;
	static constexpr int SHOCKING_DART = DARTS + 6;
	static constexpr int POISON_DART = DARTS + 7;
	static constexpr int CLEANSING_DART = DARTS + 8;
	static constexpr int PARALYTIC_DART = DARTS + 9;
	static constexpr int HOLY_DART = DARTS + 10;
	static constexpr int DISPLACING_DART = DARTS + 11;
	static constexpr int BLINDING_DART = DARTS + 12;

	// -------------------------------------------------------------------
	// Armor (Java :372-396).
	// -------------------------------------------------------------------
	static constexpr int ARMOR_CLOTH = ARMOR + 0;
	static constexpr int ARMOR_LEATHER = ARMOR + 1;
	static constexpr int ARMOR_MAIL = ARMOR + 2;
	static constexpr int ARMOR_SCALE = ARMOR + 3;
	static constexpr int ARMOR_PLATE = ARMOR + 4;
	static constexpr int ARMOR_WARRIOR = ARMOR + 5;
	static constexpr int ARMOR_MAGE = ARMOR + 6;
	static constexpr int ARMOR_ROGUE = ARMOR + 7;
	static constexpr int ARMOR_HUNTRESS = ARMOR + 8;
	static constexpr int ARMOR_DUELIST = ARMOR + 9;
	static constexpr int ARMOR_CLERIC = ARMOR + 10;

	// Java (:398): 16 free slots.

	// -------------------------------------------------------------------
	// Wands (Java :400-417).
	// -------------------------------------------------------------------
	static constexpr int WAND_MAGIC_MISSILE = WANDS + 0;
	static constexpr int WAND_FIREBOLT = WANDS + 1;
	static constexpr int WAND_FROST = WANDS + 2;
	static constexpr int WAND_LIGHTNING = WANDS + 3;
	static constexpr int WAND_DISINTEGRATION = WANDS + 4;
	static constexpr int WAND_PRISMATIC_LIGHT = WANDS + 5;
	static constexpr int WAND_CORROSION = WANDS + 6;
	static constexpr int WAND_LIVING_EARTH = WANDS + 7;
	static constexpr int WAND_BLAST_WAVE = WANDS + 8;
	static constexpr int WAND_CORRUPTION = WANDS + 9;
	static constexpr int WAND_WARDING = WANDS + 10;
	static constexpr int WAND_REGROWTH = WANDS + 11;
	static constexpr int WAND_TRANSFUSION = WANDS + 12;

	// -------------------------------------------------------------------
	// Rings (Java :419-435).
	// -------------------------------------------------------------------
	static constexpr int RING_GARNET = RINGS + 0;
	static constexpr int RING_RUBY = RINGS + 1;
	static constexpr int RING_TOPAZ = RINGS + 2;
	static constexpr int RING_EMERALD = RINGS + 3;
	static constexpr int RING_ONYX = RINGS + 4;
	static constexpr int RING_OPAL = RINGS + 5;
	static constexpr int RING_TOURMALINE = RINGS + 6;
	static constexpr int RING_SAPPHIRE = RINGS + 7;
	static constexpr int RING_AMETHYST = RINGS + 8;
	static constexpr int RING_QUARTZ = RINGS + 9;
	static constexpr int RING_AGATE = RINGS + 10;
	static constexpr int RING_DIAMOND = RINGS + 11;

	// -------------------------------------------------------------------
	// Artifacts (Java :437-489).
	// -------------------------------------------------------------------
	static constexpr int ARTIFACT_CLOAK = ARTIFACTS + 0;
	static constexpr int ARTIFACT_ARMBAND = ARTIFACTS + 1;
	static constexpr int ARTIFACT_CAPE = ARTIFACTS + 2;
	static constexpr int ARTIFACT_TALISMAN = ARTIFACTS + 3;
	static constexpr int ARTIFACT_HOURGLASS = ARTIFACTS + 4;
	static constexpr int ARTIFACT_TOOLKIT = ARTIFACTS + 5;
	static constexpr int ARTIFACT_SPELLBOOK = ARTIFACTS + 6;
	static constexpr int ARTIFACT_BEACON = ARTIFACTS + 7;
	static constexpr int ARTIFACT_CHAINS = ARTIFACTS + 8;
	static constexpr int ARTIFACT_HORN1 = ARTIFACTS + 9;
	static constexpr int ARTIFACT_HORN2 = ARTIFACTS + 10;
	static constexpr int ARTIFACT_HORN3 = ARTIFACTS + 11;
	static constexpr int ARTIFACT_HORN4 = ARTIFACTS + 12;
	static constexpr int ARTIFACT_CHALICE1 = ARTIFACTS + 13;
	static constexpr int ARTIFACT_CHALICE2 = ARTIFACTS + 14;
	static constexpr int ARTIFACT_CHALICE3 = ARTIFACTS + 15;
	static constexpr int ARTIFACT_SANDALS = ARTIFACTS + 16;
	static constexpr int ARTIFACT_SHOES = ARTIFACTS + 17;
	static constexpr int ARTIFACT_BOOTS = ARTIFACTS + 18;
	static constexpr int ARTIFACT_GREAVES = ARTIFACTS + 19;
	static constexpr int ARTIFACT_ROSE1 = ARTIFACTS + 20;
	static constexpr int ARTIFACT_ROSE2 = ARTIFACTS + 21;
	static constexpr int ARTIFACT_ROSE3 = ARTIFACTS + 22;
	static constexpr int ARTIFACT_TOME = ARTIFACTS + 23;
	static constexpr int ARTIFACT_KEY = ARTIFACTS + 24;

	// -------------------------------------------------------------------
	// Trinkets (Java :491-527).
	// -------------------------------------------------------------------
	static constexpr int RAT_SKULL = TRINKETS + 0;
	static constexpr int PARCHMENT_SCRAP = TRINKETS + 1;
	static constexpr int PETRIFIED_SEED = TRINKETS + 2;
	static constexpr int EXOTIC_CRYSTALS = TRINKETS + 3;
	static constexpr int MOSSY_CLUMP = TRINKETS + 4;
	static constexpr int SUNDIAL = TRINKETS + 5;
	static constexpr int CLOVER = TRINKETS + 6;
	static constexpr int TRAP_MECHANISM = TRINKETS + 7;
	static constexpr int MIMIC_TOOTH = TRINKETS + 8;
	static constexpr int WONDROUS_RESIN = TRINKETS + 9;
	static constexpr int EYE_OF_NEWT = TRINKETS + 10;
	static constexpr int SALT_CUBE = TRINKETS + 11;
	static constexpr int BLOOD_VIAL = TRINKETS + 12;
	static constexpr int OBLIVION_SHARD = TRINKETS + 13;
	static constexpr int CHAOTIC_CENSER = TRINKETS + 14;
	static constexpr int FERRET_TUFT = TRINKETS + 15;
	static constexpr int SPYGLASS = TRINKETS + 16;

	// -------------------------------------------------------------------
	// Scrolls (Java :529-548).
	// -------------------------------------------------------------------
	static constexpr int SCROLL_KAUNAN = SCROLLS + 0;
	static constexpr int SCROLL_SOWILO = SCROLLS + 1;
	static constexpr int SCROLL_LAGUZ = SCROLLS + 2;
	static constexpr int SCROLL_YNGVI = SCROLLS + 3;
	static constexpr int SCROLL_GYFU = SCROLLS + 4;
	static constexpr int SCROLL_RAIDO = SCROLLS + 5;
	static constexpr int SCROLL_ISAZ = SCROLLS + 6;
	static constexpr int SCROLL_MANNAZ = SCROLLS + 7;
	static constexpr int SCROLL_NAUDIZ = SCROLLS + 8;
	static constexpr int SCROLL_BERKANAN = SCROLLS + 9;
	static constexpr int SCROLL_ODAL = SCROLLS + 10;
	static constexpr int SCROLL_TIWAZ = SCROLLS + 11;

	static constexpr int ARCANE_RESIN = SCROLLS + 13;

	// -------------------------------------------------------------------
	// Exotic scrolls (Java :550-566).
	// -------------------------------------------------------------------
	static constexpr int EXOTIC_KAUNAN = EXOTIC_SCROLLS + 0;
	static constexpr int EXOTIC_SOWILO = EXOTIC_SCROLLS + 1;
	static constexpr int EXOTIC_LAGUZ = EXOTIC_SCROLLS + 2;
	static constexpr int EXOTIC_YNGVI = EXOTIC_SCROLLS + 3;
	static constexpr int EXOTIC_GYFU = EXOTIC_SCROLLS + 4;
	static constexpr int EXOTIC_RAIDO = EXOTIC_SCROLLS + 5;
	static constexpr int EXOTIC_ISAZ = EXOTIC_SCROLLS + 6;
	static constexpr int EXOTIC_MANNAZ = EXOTIC_SCROLLS + 7;
	static constexpr int EXOTIC_NAUDIZ = EXOTIC_SCROLLS + 8;
	static constexpr int EXOTIC_BERKANAN = EXOTIC_SCROLLS + 9;
	static constexpr int EXOTIC_ODAL = EXOTIC_SCROLLS + 10;
	static constexpr int EXOTIC_TIWAZ = EXOTIC_SCROLLS + 11;

	// -------------------------------------------------------------------
	// Stones (Java :568-584).
	// -------------------------------------------------------------------
	static constexpr int STONE_AGGRESSION = STONES + 0;
	static constexpr int STONE_AUGMENTATION = STONES + 1;
	static constexpr int STONE_FEAR = STONES + 2;
	static constexpr int STONE_BLAST = STONES + 3;
	static constexpr int STONE_BLINK = STONES + 4;
	static constexpr int STONE_CLAIRVOYANCE = STONES + 5;
	static constexpr int STONE_SLEEP = STONES + 6;
	static constexpr int STONE_DETECT = STONES + 7;
	static constexpr int STONE_ENCHANT = STONES + 8;
	static constexpr int STONE_FLOCK = STONES + 9;
	static constexpr int STONE_INTUITION = STONES + 10;
	static constexpr int STONE_SHOCK = STONES + 11;

	// -------------------------------------------------------------------
	// Potions (Java :586-605).
	// -------------------------------------------------------------------
	static constexpr int POTION_CRIMSON = POTIONS + 0;
	static constexpr int POTION_AMBER = POTIONS + 1;
	static constexpr int POTION_GOLDEN = POTIONS + 2;
	static constexpr int POTION_JADE = POTIONS + 3;
	static constexpr int POTION_TURQUOISE = POTIONS + 4;
	static constexpr int POTION_AZURE = POTIONS + 5;
	static constexpr int POTION_INDIGO = POTIONS + 6;
	static constexpr int POTION_MAGENTA = POTIONS + 7;
	static constexpr int POTION_BISTRE = POTIONS + 8;
	static constexpr int POTION_CHARCOAL = POTIONS + 9;
	static constexpr int POTION_SILVER = POTIONS + 10;
	static constexpr int POTION_IVORY = POTIONS + 11;

	static constexpr int LIQUID_METAL = POTIONS + 13;

	// -------------------------------------------------------------------
	// Exotic potions (Java :607-623).
	// -------------------------------------------------------------------
	static constexpr int EXOTIC_CRIMSON = EXOTIC_POTIONS + 0;
	static constexpr int EXOTIC_AMBER = EXOTIC_POTIONS + 1;
	static constexpr int EXOTIC_GOLDEN = EXOTIC_POTIONS + 2;
	static constexpr int EXOTIC_JADE = EXOTIC_POTIONS + 3;
	static constexpr int EXOTIC_TURQUOISE = EXOTIC_POTIONS + 4;
	static constexpr int EXOTIC_AZURE = EXOTIC_POTIONS + 5;
	static constexpr int EXOTIC_INDIGO = EXOTIC_POTIONS + 6;
	static constexpr int EXOTIC_MAGENTA = EXOTIC_POTIONS + 7;
	static constexpr int EXOTIC_BISTRE = EXOTIC_POTIONS + 8;
	static constexpr int EXOTIC_CHARCOAL = EXOTIC_POTIONS + 9;
	static constexpr int EXOTIC_SILVER = EXOTIC_POTIONS + 10;
	static constexpr int EXOTIC_IVORY = EXOTIC_POTIONS + 11;

	// -------------------------------------------------------------------
	// Seeds (Java :625-641).
	// -------------------------------------------------------------------
	static constexpr int SEED_ROTBERRY = SEEDS + 0;
	static constexpr int SEED_FIREBLOOM = SEEDS + 1;
	static constexpr int SEED_SWIFTTHISTLE = SEEDS + 2;
	static constexpr int SEED_SUNGRASS = SEEDS + 3;
	static constexpr int SEED_ICECAP = SEEDS + 4;
	static constexpr int SEED_STORMVINE = SEEDS + 5;
	static constexpr int SEED_SORROWMOSS = SEEDS + 6;
	static constexpr int SEED_MAGEROYAL = SEEDS + 7;
	static constexpr int SEED_EARTHROOT = SEEDS + 8;
	static constexpr int SEED_STARFLOWER = SEEDS + 9;
	static constexpr int SEED_FADELEAF = SEEDS + 10;
	static constexpr int SEED_BLINDWEED = SEEDS + 11;

	// -------------------------------------------------------------------
	// Brews and elixirs (Java :643-668).
	// -------------------------------------------------------------------
	static constexpr int BREW_INFERNAL = BREWS + 0;
	static constexpr int BREW_BLIZZARD = BREWS + 1;
	static constexpr int BREW_SHOCKING = BREWS + 2;
	static constexpr int BREW_CAUSTIC = BREWS + 3;
	static constexpr int BREW_AQUA = BREWS + 4;
	static constexpr int BREW_UNSTABLE = BREWS + 5;

	static constexpr int ELIXIR_HONEY = ELIXIRS + 0;
	static constexpr int ELIXIR_AQUA = ELIXIRS + 1;
	static constexpr int ELIXIR_MIGHT = ELIXIRS + 2;
	static constexpr int ELIXIR_DRAGON = ELIXIRS + 3;
	static constexpr int ELIXIR_TOXIC = ELIXIRS + 4;
	static constexpr int ELIXIR_ICY = ELIXIRS + 5;
	static constexpr int ELIXIR_ARCANE = ELIXIRS + 6;
	static constexpr int ELIXIR_FEATHER = ELIXIRS + 7;

	// -------------------------------------------------------------------
	// Spells (Java :670-705).
	// -------------------------------------------------------------------
	static constexpr int WILD_ENERGY = SPELLS + 0;
	static constexpr int PHASE_SHIFT = SPELLS + 1;
	static constexpr int TELE_GRAB = SPELLS + 2;
	static constexpr int UNSTABLE_SPELL = SPELLS + 3;
	static constexpr int CURSE_INFUSE = SPELLS + 4;
	static constexpr int MAGIC_INFUSE = SPELLS + 5;
	static constexpr int ALCHEMIZE = SPELLS + 6;
	static constexpr int RECYCLE = SPELLS + 7;
	static constexpr int RECLAIM_TRAP = SPELLS + 8;
	static constexpr int RETURN_BEACON = SPELLS + 9;
	static constexpr int SUMMON_ELE = SPELLS + 10;
	static constexpr int SUMMON_ELE_FIRE = SPELLS + 11;
	static constexpr int SUMMON_ELE_FROST = SPELLS + 12;
	static constexpr int SUMMON_ELE_SHOCK = SPELLS + 13;
	static constexpr int SUMMON_ELE_CHAOS = SPELLS + 14;

	// -------------------------------------------------------------------
	// Food (Java :707-735).
	// -------------------------------------------------------------------
	static constexpr int MEAT = FOOD + 0;
	static constexpr int STEAK = FOOD + 1;
	static constexpr int STEWED = FOOD + 2;
	static constexpr int OVERPRICED = FOOD + 3;
	static constexpr int CARPACCIO = FOOD + 4;
	static constexpr int RATION = FOOD + 5;
	static constexpr int PASTY = FOOD + 6;
	static constexpr int MEAT_PIE = FOOD + 7;
	static constexpr int BLANDFRUIT = FOOD + 8;
	static constexpr int BLAND_CHUNKS = FOOD + 9;
	static constexpr int BERRY = FOOD + 10;
	static constexpr int PHANTOM_MEAT = FOOD + 11;
	static constexpr int SUPPLY_RATION = FOOD + 12;

	// -------------------------------------------------------------------
	// Holiday food (Java :737-759).
	// -------------------------------------------------------------------
	static constexpr int STEAMED_FISH = HOLIDAY_FOOD + 0;
	static constexpr int FISH_LEFTOVER = HOLIDAY_FOOD + 1;
	static constexpr int CHOC_AMULET = HOLIDAY_FOOD + 2;
	static constexpr int EASTER_EGG = HOLIDAY_FOOD + 3;
	static constexpr int RAINBOW_POTION = HOLIDAY_FOOD + 4;
	static constexpr int SHATTERED_CAKE = HOLIDAY_FOOD + 5;
	static constexpr int PUMPKIN_PIE = HOLIDAY_FOOD + 6;
	static constexpr int VANILLA_CAKE = HOLIDAY_FOOD + 7;
	static constexpr int CANDY_CANE = HOLIDAY_FOOD + 8;
	static constexpr int SPARKLING_POTION = HOLIDAY_FOOD + 9;

	// -------------------------------------------------------------------
	// Quest items (Java :761-783).
	// -------------------------------------------------------------------
	static constexpr int DUST = QUEST + 1;
	static constexpr int CANDLE = QUEST + 2;
	static constexpr int EMBER = QUEST + 3;
	static constexpr int PICKAXE = QUEST + 4;
	static constexpr int ORE = QUEST + 5;
	static constexpr int TOKEN = QUEST + 6;
	static constexpr int BLOB = QUEST + 7;
	static constexpr int SHARD = QUEST + 8;
	static constexpr int ESCAPE = QUEST + 9;
	static constexpr int STATUE = QUEST + 10;

	// -------------------------------------------------------------------
	// Bags (Java :785-801).
	// -------------------------------------------------------------------
	static constexpr int WATERSKIN = BAGS + 0;
	static constexpr int BACKPACK = BAGS + 1;
	static constexpr int POUCH = BAGS + 2;
	static constexpr int HOLDER = BAGS + 3;
	static constexpr int BANDOLIER = BAGS + 4;
	static constexpr int HOLSTER = BAGS + 5;
	static constexpr int VIAL = BAGS + 6;

	// -------------------------------------------------------------------
	// Documents (Java :803-819).
	// -------------------------------------------------------------------
	static constexpr int GUIDE_PAGE = DOCUMENTS + 0;
	static constexpr int ALCH_PAGE = DOCUMENTS + 1;
	static constexpr int SEWER_PAGE = DOCUMENTS + 2;
	static constexpr int PRISON_PAGE = DOCUMENTS + 3;
	static constexpr int CAVES_PAGE = DOCUMENTS + 4;
	static constexpr int CITY_PAGE = DOCUMENTS + 5;
	static constexpr int HALLS_PAGE = DOCUMENTS + 6;

	// -------------------------------------------------------------------
	// Smaller 8x8 icons that often accompany an item sprite
	// (Java :821-986).
	// -------------------------------------------------------------------
	class Icons {
	public:
		// Java (:825): public static final int SIZE = 8;
		static constexpr int SIZE = 8;

		// Java (:827): public static TextureFilm film =
		//                 new TextureFilm( Assets.Sprites.ITEM_ICONS, SIZE, SIZE );
		// Built by ItemSpriteSheet::init() (see the header note); null before.
		inline static std::unique_ptr<watabou::noosa::TextureFilm> film;

		// Builds the icon film from the icon sheet, then runs every Java
		// static{} block in declaration order (Java :853-982).
		static void init(const spd::Ref<watabou::noosa::Texture>& iconTexture);

		// Port-only lazy retry accessor (see the header note): resolves
		// sprites/item_icons.png through ui::uiAtlas() and rebuilds `film` when
		// it appears late or changes identity. Returns null while headless.
		static const watabou::noosa::TextureFilm* ensureFilm();

		// Port-only bridge for Java's per-item `icon` assignments: each item
		// class sets `icon = ItemSpriteSheet.Icons.<NAME>` in its instance
		// initializer (PotionOfHealing, every ring, every scroll...). The item
		// classes still document those ids as unported asset fields, so the
		// exact Java id is resolved from the JVM class name here instead.
		// Returns -1 when Java assigns no icon. ItemSlot prefers a real
		// Item::icon once an item class carries its own assignment.
		static int iconFor(const char* javaClassName);

	private:
		// Java (:824): private static final int WIDTH = 16;
		static constexpr int WIDTH = 16;

		// Java (:834-838): private static void assignIconRect(...)
		static void assignIconRect(int item, int width, int height);

		// Java (:829-832): private static int xy(int x, int y) -- detail::xy.

		// Java's private icon block bases (see the header note).
		static constexpr int RINGS = detail::xy(1, 1, WIDTH);            // Java (:840)
		static constexpr int SCROLLS = detail::xy(1, 3, WIDTH);          // Java (:870)
		static constexpr int EXOTIC_SCROLLS = detail::xy(1, 4, WIDTH);   // Java (:898)
		static constexpr int POTIONS = detail::xy(1, 6, WIDTH);          // Java (:928)
		static constexpr int EXOTIC_POTIONS = detail::xy(1, 7, WIDTH);   // Java (:956)

	public:
		// ---------------------------------------------------------------
		// Ring icons (Java :840-866).
		// ---------------------------------------------------------------
		static constexpr int RING_ACCURACY = RINGS + 0;
		static constexpr int RING_ARCANA = RINGS + 1;
		static constexpr int RING_ELEMENTS = RINGS + 2;
		static constexpr int RING_ENERGY = RINGS + 3;
		static constexpr int RING_EVASION = RINGS + 4;
		static constexpr int RING_FORCE = RINGS + 5;
		static constexpr int RING_FUROR = RINGS + 6;
		static constexpr int RING_HASTE = RINGS + 7;
		static constexpr int RING_MIGHT = RINGS + 8;
		static constexpr int RING_SHARPSHOOT = RINGS + 9;
		static constexpr int RING_TENACITY = RINGS + 10;
		static constexpr int RING_WEALTH = RINGS + 11;

		// Java (:868): 16 free slots.

		// ---------------------------------------------------------------
		// Scroll icons (Java :870-896).
		// ---------------------------------------------------------------
		static constexpr int SCROLL_UPGRADE = SCROLLS + 0;
		static constexpr int SCROLL_IDENTIFY = SCROLLS + 1;
		static constexpr int SCROLL_REMCURSE = SCROLLS + 2;
		static constexpr int SCROLL_MIRRORIMG = SCROLLS + 3;
		static constexpr int SCROLL_RECHARGE = SCROLLS + 4;
		static constexpr int SCROLL_TELEPORT = SCROLLS + 5;
		static constexpr int SCROLL_LULLABY = SCROLLS + 6;
		static constexpr int SCROLL_MAGICMAP = SCROLLS + 7;
		static constexpr int SCROLL_RAGE = SCROLLS + 8;
		static constexpr int SCROLL_RETRIB = SCROLLS + 9;
		static constexpr int SCROLL_TERROR = SCROLLS + 10;
		static constexpr int SCROLL_TRANSMUTE = SCROLLS + 11;

		// ---------------------------------------------------------------
		// Exotic scroll icons (Java :898-924).
		// ---------------------------------------------------------------
		static constexpr int SCROLL_ENCHANT = EXOTIC_SCROLLS + 0;
		static constexpr int SCROLL_DIVINATE = EXOTIC_SCROLLS + 1;
		static constexpr int SCROLL_ANTIMAGIC = EXOTIC_SCROLLS + 2;
		static constexpr int SCROLL_PRISIMG = EXOTIC_SCROLLS + 3;
		static constexpr int SCROLL_MYSTENRG = EXOTIC_SCROLLS + 4;
		static constexpr int SCROLL_PASSAGE = EXOTIC_SCROLLS + 5;
		static constexpr int SCROLL_SIREN = EXOTIC_SCROLLS + 6;
		static constexpr int SCROLL_FORESIGHT = EXOTIC_SCROLLS + 7;
		static constexpr int SCROLL_CHALLENGE = EXOTIC_SCROLLS + 8;
		static constexpr int SCROLL_PSIBLAST = EXOTIC_SCROLLS + 9;
		static constexpr int SCROLL_DREAD = EXOTIC_SCROLLS + 10;
		static constexpr int SCROLL_METAMORPH = EXOTIC_SCROLLS + 11;

		// Java (:926): 16 free slots.

		// ---------------------------------------------------------------
		// Potion icons (Java :928-954).
		// ---------------------------------------------------------------
		static constexpr int POTION_STRENGTH = POTIONS + 0;
		static constexpr int POTION_HEALING = POTIONS + 1;
		static constexpr int POTION_MINDVIS = POTIONS + 2;
		static constexpr int POTION_FROST = POTIONS + 3;
		static constexpr int POTION_LIQFLAME = POTIONS + 4;
		static constexpr int POTION_TOXICGAS = POTIONS + 5;
		static constexpr int POTION_HASTE = POTIONS + 6;
		static constexpr int POTION_INVIS = POTIONS + 7;
		static constexpr int POTION_LEVITATE = POTIONS + 8;
		static constexpr int POTION_PARAGAS = POTIONS + 9;
		static constexpr int POTION_PURITY = POTIONS + 10;
		static constexpr int POTION_EXP = POTIONS + 11;

		// ---------------------------------------------------------------
		// Exotic potion icons (Java :956-982).
		// ---------------------------------------------------------------
		static constexpr int POTION_MASTERY = EXOTIC_POTIONS + 0;
		static constexpr int POTION_SHIELDING = EXOTIC_POTIONS + 1;
		static constexpr int POTION_MAGISIGHT = EXOTIC_POTIONS + 2;
		static constexpr int POTION_SNAPFREEZ = EXOTIC_POTIONS + 3;
		static constexpr int POTION_DRGBREATH = EXOTIC_POTIONS + 4;
		static constexpr int POTION_CORROGAS = EXOTIC_POTIONS + 5;
		static constexpr int POTION_STAMINA = EXOTIC_POTIONS + 6;
		static constexpr int POTION_SHROUDFOG = EXOTIC_POTIONS + 7;
		static constexpr int POTION_STRMCLOUD = EXOTIC_POTIONS + 8;
		static constexpr int POTION_EARTHARMR = EXOTIC_POTIONS + 9;
		static constexpr int POTION_CLEANSE = EXOTIC_POTIONS + 10;
		static constexpr int POTION_DIVINE = EXOTIC_POTIONS + 11;
	};

private:
	// Java: Assets.Sprites.ITEMS, installed by init().
	inline static spd::Ref<watabou::noosa::Texture> itemsTexture_;
	// Java: Assets.Sprites.ITEM_ICONS, installed by Icons::init().
	inline static spd::Ref<watabou::noosa::Texture> iconsTexture_;
};

}  // namespace sprites
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
