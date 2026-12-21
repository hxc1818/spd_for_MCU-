// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Assets
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Assets.java
//
// WHAT THIS IS: the asset path table. Every string is the exact Java value,
// relative to the asset root the runtime mounts. Nested structs mirror the Java
// nested classes one-for-one (Effects, Environment, Fonts, Interfaces,
// Messages, Music, Sounds, Splashes incl. Splashes.Title, Sprites).
//
// PORT NOTES
//   * Nothing here opens a file. Assets is a constant holder in Java too; a
//     caller hands a path to the HAL file layer (hal_files_open) or to the
//     texture/audio loader. The bake pipeline under tools/ consumes these
//     logical paths and emits the packed data the MCU reads.
//   * Messages points at resource bundles, not raw files. Its order is the
//     bundle order MessagesData.h bakes (BUNDLE_ACTORS .. BUNDLE_WINDOWS).
//   * Sounds.all is the only array. It is a pointer + count rather than a
//     container so the static metadata needs no heap allocation on RP2350.
//   * The Java values are kept byte-for-byte, including the .ogg/.mp3/.jpg
//     extensions, so a future resource pack can be diffed against the Java
//     tree without a translation step.
#pragma once

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

struct Assets {
	struct Effects {
		static constexpr const char* EFFECTS = "effects/effects.png";
		// Java's combined FIREBALL sheet is retired in the port: the asset
		// pipeline stages the two split sheets Fireball.java requests by name.
		static constexpr const char* FIREBALL_TALL = "effects/fireball-tall.png";
		static constexpr const char* FIREBALL_SHORT = "effects/fireball-short.png";
		static constexpr const char* SPECKS = "effects/specks.png";
		static constexpr const char* SPELL_ICONS = "effects/spell_icons.png";
		static constexpr const char* TEXT_ICONS = "effects/text_icons.png";
	};

	struct Environment {
		static constexpr const char* TERRAIN_FEATURES = "environment/terrain_features.png";
		static constexpr const char* RAISED_TERRAIN = "environment/raised_terrain.png";

		static constexpr const char* VISUAL_GRID = "environment/visual_grid.png";
		static constexpr const char* WALL_BLOCKING = "environment/wall_blocking.png";
		static constexpr const char* OCCLUSION_SHADOWS = "environment/occlusion_shadows.png";

		static constexpr const char* TILES_SEWERS = "environment/tiles_sewers.png";
		static constexpr const char* TILES_PRISON = "environment/tiles_prison.png";
		static constexpr const char* TILES_CAVES = "environment/tiles_caves.png";
		static constexpr const char* TILES_CITY = "environment/tiles_city.png";
		static constexpr const char* TILES_HALLS = "environment/tiles_halls.png";

		static constexpr const char* TILES_CAVES_CRYSTAL = "environment/tiles_caves_crystal.png";
		static constexpr const char* TILES_CAVES_GNOLL = "environment/tiles_caves_gnoll.png";

		static constexpr const char* WATER_SEWERS = "environment/water0.png";
		static constexpr const char* WATER_PRISON = "environment/water1.png";
		static constexpr const char* WATER_CAVES = "environment/water2.png";
		static constexpr const char* WATER_CITY = "environment/water3.png";
		static constexpr const char* WATER_HALLS = "environment/water4.png";

		static constexpr const char* CARPET = "environment/custom_tiles/carpet.png";
		static constexpr const char* RAT_KING_ROOM = "environment/custom_tiles/rat_king_room.png";
		static constexpr const char* WEAK_FLOOR = "environment/custom_tiles/weak_floor.png";
		static constexpr const char* SEWER_BOSS = "environment/custom_tiles/sewer_boss.png";
		static constexpr const char* PRISON_QUEST = "environment/custom_tiles/prison_quest.png";
		static constexpr const char* PRISON_EXIT = "environment/custom_tiles/prison_exit.png";
		static constexpr const char* CAVES_QUEST = "environment/custom_tiles/caves_quest.png";
		static constexpr const char* CAVES_BOSS = "environment/custom_tiles/caves_boss.png";
		static constexpr const char* CITY_QUEST = "environment/custom_tiles/city_quest.png";
		static constexpr const char* CITY_BOSS = "environment/custom_tiles/city_boss.png";
		static constexpr const char* HALLS_SP = "environment/custom_tiles/halls_special.png";
	};

	struct Fonts {
		static constexpr const char* PIXELFONT = "fonts/pixel_font.png";
	};

	struct Interfaces {
		static constexpr const char* ARCS_BG = "interfaces/arcs1.png";
		static constexpr const char* ARCS_FG = "interfaces/arcs2.png";

		static constexpr const char* BANNERS = "interfaces/banners.png";
		static constexpr const char* BADGES = "interfaces/badges.png";
		static constexpr const char* LOCKED = "interfaces/locked_badge.png";

		static constexpr const char* CHROME = "interfaces/chrome.png";
		static constexpr const char* ICONS = "interfaces/icons.png";
		static constexpr const char* STATUS = "interfaces/status_pane.png";
		static constexpr const char* MENU = "interfaces/menu_pane.png";
		static constexpr const char* MENU_BTN = "interfaces/menu_button.png";
		static constexpr const char* TOOLBAR = "interfaces/toolbar.png";
		static constexpr const char* SHADOW = "interfaces/shadow.png";
		static constexpr const char* BOSSHP = "interfaces/boss_hp.png";

		static constexpr const char* SURFACE = "interfaces/surface.png";

		static constexpr const char* BUFFS_SMALL = "interfaces/buffs.png";
		static constexpr const char* BUFFS_LARGE = "interfaces/large_buffs.png";

		static constexpr const char* TALENT_ICONS = "interfaces/talent_icons.png";
		static constexpr const char* TALENT_BUTTON = "interfaces/talent_button.png";

		static constexpr const char* HERO_ICONS = "interfaces/hero_icons.png";

		static constexpr const char* RADIAL_MENU = "interfaces/radial_menu.png";

		static constexpr const char* CHANGE_ICONS = "interfaces/change_icons.png";
	};

	// Resource bundles, not raw files. The declaration order is the bake
	// order MessagesData.h relies on (BUNDLE_ACTORS .. BUNDLE_WINDOWS).
	struct Messages {
		static constexpr const char* ACTORS = "messages/actors/actors";
		static constexpr const char* ITEMS = "messages/items/items";
		static constexpr const char* JOURNAL = "messages/journal/journal";
		static constexpr const char* LEVELS = "messages/levels/levels";
		static constexpr const char* MISC = "messages/misc/misc";
		static constexpr const char* PLANTS = "messages/plants/plants";
		static constexpr const char* SCENES = "messages/scenes/scenes";
		static constexpr const char* UI = "messages/ui/ui";
		static constexpr const char* WINDOWS = "messages/windows/windows";
	};

	struct Music {
		static constexpr const char* THEME_1 = "music/theme_1.ogg";
		static constexpr const char* THEME_2 = "music/theme_2.ogg";
		static constexpr const char* THEME_FINALE = "music/theme_finale.ogg";

		static constexpr const char* SEWERS_1 = "music/sewers_1.ogg";
		static constexpr const char* SEWERS_2 = "music/sewers_2.ogg";
		static constexpr const char* SEWERS_3 = "music/sewers_3.ogg";
		static constexpr const char* SEWERS_TENSE = "music/sewers_tense.ogg";
		static constexpr const char* SEWERS_BOSS = "music/sewers_boss.ogg";

		static constexpr const char* PRISON_1 = "music/prison_1.ogg";
		static constexpr const char* PRISON_2 = "music/prison_2.ogg";
		static constexpr const char* PRISON_3 = "music/prison_3.ogg";
		static constexpr const char* PRISON_TENSE = "music/prison_tense.ogg";
		static constexpr const char* PRISON_BOSS = "music/prison_boss.ogg";

		static constexpr const char* CAVES_1 = "music/caves_1.ogg";
		static constexpr const char* CAVES_2 = "music/caves_2.ogg";
		static constexpr const char* CAVES_3 = "music/caves_3.ogg";
		static constexpr const char* CAVES_TENSE = "music/caves_tense.ogg";
		static constexpr const char* CAVES_BOSS = "music/caves_boss.ogg";
		static constexpr const char* CAVES_BOSS_FINALE = "music/caves_boss_finale.ogg";

		static constexpr const char* CITY_1 = "music/city_1.ogg";
		static constexpr const char* CITY_2 = "music/city_2.ogg";
		static constexpr const char* CITY_3 = "music/city_3.ogg";
		static constexpr const char* CITY_TENSE = "music/city_tense.ogg";
		static constexpr const char* CITY_BOSS = "music/city_boss.ogg";
		static constexpr const char* CITY_BOSS_FINALE = "music/city_boss_finale.ogg";

		static constexpr const char* HALLS_1 = "music/halls_1.ogg";
		static constexpr const char* HALLS_2 = "music/halls_2.ogg";
		static constexpr const char* HALLS_3 = "music/halls_3.ogg";
		static constexpr const char* HALLS_TENSE = "music/halls_tense.ogg";
		static constexpr const char* HALLS_BOSS = "music/halls_boss.ogg";
		static constexpr const char* HALLS_BOSS_FINALE = "music/halls_boss_finale.ogg";
	};

	struct Sounds {
		static constexpr const char* CLICK = "sounds/click.mp3";
		static constexpr const char* BADGE = "sounds/badge.mp3";
		static constexpr const char* GOLD = "sounds/gold.mp3";

		static constexpr const char* OPEN = "sounds/door_open.mp3";
		static constexpr const char* UNLOCK = "sounds/unlock.mp3";
		static constexpr const char* ITEM = "sounds/item.mp3";
		static constexpr const char* DEWDROP = "sounds/dewdrop.mp3";
		static constexpr const char* STEP = "sounds/step.mp3";
		static constexpr const char* WATER = "sounds/water.mp3";
		static constexpr const char* GRASS = "sounds/grass.mp3";
		static constexpr const char* TRAMPLE = "sounds/trample.mp3";
		static constexpr const char* STURDY = "sounds/sturdy.mp3";

		static constexpr const char* HIT = "sounds/hit.mp3";
		static constexpr const char* MISS = "sounds/miss.mp3";
		static constexpr const char* HIT_SLASH = "sounds/hit_slash.mp3";
		static constexpr const char* HIT_STAB = "sounds/hit_stab.mp3";
		static constexpr const char* HIT_CRUSH = "sounds/hit_crush.mp3";
		static constexpr const char* HIT_MAGIC = "sounds/hit_magic.mp3";
		static constexpr const char* HIT_STRONG = "sounds/hit_strong.mp3";
		static constexpr const char* HIT_PARRY = "sounds/hit_parry.mp3";
		static constexpr const char* HIT_ARROW = "sounds/hit_arrow.mp3";
		static constexpr const char* ATK_SPIRITBOW = "sounds/atk_spiritbow.mp3";
		static constexpr const char* ATK_CROSSBOW = "sounds/atk_crossbow.mp3";
		static constexpr const char* HEALTH_WARN = "sounds/health_warn.mp3";
		static constexpr const char* HEALTH_CRITICAL = "sounds/health_critical.mp3";

		static constexpr const char* DESCEND = "sounds/descend.mp3";
		static constexpr const char* EAT = "sounds/eat.mp3";
		static constexpr const char* READ = "sounds/read.mp3";
		static constexpr const char* LULLABY = "sounds/lullaby.mp3";
		static constexpr const char* DRINK = "sounds/drink.mp3";
		static constexpr const char* SHATTER = "sounds/shatter.mp3";
		static constexpr const char* ZAP = "sounds/zap.mp3";
		static constexpr const char* LIGHTNING = "sounds/lightning.mp3";
		static constexpr const char* LEVELUP = "sounds/levelup.mp3";
		static constexpr const char* DEATH = "sounds/death.mp3";
		static constexpr const char* CHALLENGE = "sounds/challenge.mp3";
		static constexpr const char* CURSED = "sounds/cursed.mp3";
		static constexpr const char* TRAP = "sounds/trap.mp3";
		static constexpr const char* EVOKE = "sounds/evoke.mp3";
		static constexpr const char* TOMB = "sounds/tomb.mp3";
		static constexpr const char* ALERT = "sounds/alert.mp3";
		static constexpr const char* MELD = "sounds/meld.mp3";
		static constexpr const char* BOSS = "sounds/boss.mp3";
		static constexpr const char* BLAST = "sounds/blast.mp3";
		static constexpr const char* PLANT = "sounds/plant.mp3";
		static constexpr const char* RAY = "sounds/ray.mp3";
		static constexpr const char* BEACON = "sounds/beacon.mp3";
		static constexpr const char* TELEPORT = "sounds/teleport.mp3";
		static constexpr const char* CHARMS = "sounds/charms.mp3";
		static constexpr const char* MASTERY = "sounds/mastery.mp3";
		static constexpr const char* PUFF = "sounds/puff.mp3";
		static constexpr const char* ROCKS = "sounds/rocks.mp3";
		static constexpr const char* BURNING = "sounds/burning.mp3";
		static constexpr const char* FALLING = "sounds/falling.mp3";
		static constexpr const char* GHOST = "sounds/ghost.mp3";
		static constexpr const char* SECRET = "sounds/secret.mp3";
		static constexpr const char* BONES = "sounds/bones.mp3";
		static constexpr const char* BEE = "sounds/bee.mp3";
		static constexpr const char* DEGRADE = "sounds/degrade.mp3";
		static constexpr const char* MIMIC = "sounds/mimic.mp3";
		static constexpr const char* DEBUFF = "sounds/debuff.mp3";
		static constexpr const char* CHARGEUP = "sounds/chargeup.mp3";
		static constexpr const char* GAS = "sounds/gas.mp3";
		static constexpr const char* CHAINS = "sounds/chains.mp3";
		static constexpr const char* SCAN = "sounds/scan.mp3";
		static constexpr const char* SHEEP = "sounds/sheep.mp3";
		static constexpr const char* MINE = "sounds/mine.mp3";

		// Java: public static final String[] all. Returns the same 67 paths in
		// the same order; `count` (optional, may be null) receives the length.
		static const char* const* all(int* count);
	};

	struct Splashes {
		static constexpr const char* WARRIOR = "splashes/warrior.jpg";
		static constexpr const char* MAGE = "splashes/mage.jpg";
		static constexpr const char* ROGUE = "splashes/rogue.jpg";
		static constexpr const char* HUNTRESS = "splashes/huntress.jpg";
		static constexpr const char* DUELIST = "splashes/duelist.jpg";
		static constexpr const char* CLERIC = "splashes/cleric.jpg";

		static constexpr const char* SEWERS = "splashes/sewers.jpg";
		static constexpr const char* PRISON = "splashes/prison.jpg";
		static constexpr const char* CAVES = "splashes/caves.jpg";
		static constexpr const char* CITY = "splashes/city.jpg";
		static constexpr const char* HALLS = "splashes/halls.jpg";

		struct Title {
			static constexpr const char* ARCHS = "splashes/title/archs.png";
			static constexpr const char* BACK_CLUSTERS = "splashes/title/back_clusters.png";
			static constexpr const char* MID_MIXED = "splashes/title/mid_mixed.png";
			static constexpr const char* FRONT_SMALL = "splashes/title/front_small.png";
		};
	};

	struct Sprites {
		static constexpr const char* ITEMS = "sprites/items.png";
		static constexpr const char* ITEM_ICONS = "sprites/item_icons.png";

		static constexpr const char* WARRIOR = "sprites/warrior.png";
		static constexpr const char* MAGE = "sprites/mage.png";
		static constexpr const char* ROGUE = "sprites/rogue.png";
		static constexpr const char* HUNTRESS = "sprites/huntress.png";
		static constexpr const char* DUELIST = "sprites/duelist.png";
		static constexpr const char* CLERIC = "sprites/cleric.png";
		static constexpr const char* AVATARS = "sprites/avatars.png";
		static constexpr const char* PET = "sprites/pet.png";
		static constexpr const char* AMULET = "sprites/amulet.png";

		static constexpr const char* RAT = "sprites/rat.png";
		static constexpr const char* BRUTE = "sprites/brute.png";
		static constexpr const char* SPINNER = "sprites/spinner.png";
		static constexpr const char* DM300 = "sprites/dm300.png";
		static constexpr const char* WRAITH = "sprites/wraith.png";
		static constexpr const char* UNDEAD = "sprites/undead.png";
		static constexpr const char* KING = "sprites/king.png";
		static constexpr const char* PIRANHA = "sprites/piranha.png";
		static constexpr const char* EYE = "sprites/eye.png";
		static constexpr const char* GNOLL = "sprites/gnoll.png";
		static constexpr const char* CRAB = "sprites/crab.png";
		static constexpr const char* GOO = "sprites/goo.png";
		static constexpr const char* SWARM = "sprites/swarm.png";
		static constexpr const char* SKELETON = "sprites/skeleton.png";
		static constexpr const char* SHAMAN = "sprites/shaman.png";
		static constexpr const char* THIEF = "sprites/thief.png";
		static constexpr const char* TENGU = "sprites/tengu.png";
		static constexpr const char* SHEEP = "sprites/sheep.png";
		static constexpr const char* KEEPER = "sprites/shopkeeper.png";
		static constexpr const char* BAT = "sprites/bat.png";
		static constexpr const char* ELEMENTAL = "sprites/elemental.png";
		static constexpr const char* MONK = "sprites/monk.png";
		static constexpr const char* WARLOCK = "sprites/warlock.png";
		static constexpr const char* GOLEM = "sprites/golem.png";
		static constexpr const char* STATUE = "sprites/statue.png";
		static constexpr const char* SUCCUBUS = "sprites/succubus.png";
		static constexpr const char* SCORPIO = "sprites/scorpio.png";
		static constexpr const char* FISTS = "sprites/yog_fists.png";
		static constexpr const char* YOG = "sprites/yog.png";
		static constexpr const char* LARVA = "sprites/larva.png";
		static constexpr const char* GHOST = "sprites/ghost.png";
		static constexpr const char* MAKER = "sprites/wandmaker.png";
		static constexpr const char* TROLL = "sprites/blacksmith.png";
		static constexpr const char* IMP = "sprites/imp.png";
		static constexpr const char* RATKING = "sprites/ratking.png";
		static constexpr const char* BEE = "sprites/bee.png";
		static constexpr const char* MIMIC = "sprites/mimic.png";
		static constexpr const char* ROT_LASH = "sprites/rot_lasher.png";
		static constexpr const char* ROT_HEART = "sprites/rot_heart.png";
		static constexpr const char* GUARD = "sprites/guard.png";
		static constexpr const char* WARDS = "sprites/wards.png";
		static constexpr const char* GUARDIAN = "sprites/guardian.png";
		static constexpr const char* SLIME = "sprites/slime.png";
		static constexpr const char* SNAKE = "sprites/snake.png";
		static constexpr const char* NECRO = "sprites/necromancer.png";
		static constexpr const char* GHOUL = "sprites/ghoul.png";
		static constexpr const char* RIPPER = "sprites/ripper.png";
		static constexpr const char* SPAWNER = "sprites/spawner.png";
		static constexpr const char* DM100 = "sprites/dm100.png";
		static constexpr const char* PYLON = "sprites/pylon.png";
		static constexpr const char* DM200 = "sprites/dm200.png";
		static constexpr const char* LOTUS = "sprites/lotus.png";
		static constexpr const char* NINJA_LOG = "sprites/ninja_log.png";
		static constexpr const char* SPIRIT_HAWK = "sprites/spirit_hawk.png";
		static constexpr const char* SENTRY = "sprites/sentry.png";
		static constexpr const char* CRYSTAL_WISP = "sprites/crystal_wisp.png";
		static constexpr const char* CRYSTAL_GUARDIAN = "sprites/crystal_guardian.png";
		static constexpr const char* CRYSTAL_SPIRE = "sprites/crystal_spire.png";
		static constexpr const char* GNOLL_GUARD = "sprites/gnoll_guard.png";
		static constexpr const char* GNOLL_SAPPER = "sprites/gnoll_sapper.png";
		static constexpr const char* GNOLL_GEOMANCER = "sprites/gnoll_geomancer.png";
		static constexpr const char* FUNGAL_SPINNER = "sprites/fungal_spinner.png";
		static constexpr const char* FUNGAL_SENTRY = "sprites/fungal_sentry.png";
		static constexpr const char* FUNGAL_CORE = "sprites/fungal_core.png";
		static constexpr const char* VAULT_TOKENS_DOOR = "sprites/vault_tokens_door.png";
		static constexpr const char* VAULT_MIRROR = "sprites/vault_mirror.png";
		static constexpr const char* VAULT_BOSS_ELEMENTAL = "sprites/vault_boss_elemental.png";
	};
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
