// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.ChangeIcons
// (SPN v4.0.3), implementation. ChangeIcons.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeIcons.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;

// Java: TextureCache.get( Assets.Interfaces.CHANGE_ICONS ). The grey stand-in
// keeps the asset's geometry (8 columns of 16x16 cells) when no loader is
// installed. See ChangeIcons.h.
const spd::Ref<Texture>& changeIconsAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Interfaces::CHANGE_ICONS);
	if (atlas != nullptr) return atlas;
	static spd::Ref<Texture> fallback;
	if (fallback == nullptr) {
		const int rows = (CHANGE_ICONS_COUNT + CHANGE_ICONS_TEX_COLUMNS - 1) /
		                 CHANGE_ICONS_TEX_COLUMNS;
		fallback = spd::makeRef<Texture>(spd::makeRef<Bitmap>(
		    CHANGE_ICONS_TEX_WIDTH, rows * 16, 0xFF808080u));
	}
	return fallback;
}

}  // namespace

// Java: int w, h; -- the enum constructor sets 16x16 by default.
int iconWidth(ChangeIcons type) {
	(void)type;
	return 16;
}

int iconHeight(ChangeIcons type) {
	(void)type;
	return 16;
}

// Java: public static Image get( ChangeIcons type ) -- a 16x16 frame at
// (16 * (ordinal % texW), 16 * (ordinal / texW)).
spd::Ref<watabou::noosa::Image> get(ChangeIcons type) {
	auto icon = spd::makeRef<watabou::noosa::Image>(changeIconsAtlas());
	const int x = ordinal(type) % CHANGE_ICONS_TEX_COLUMNS;
	const int y = ordinal(type) / CHANGE_ICONS_TEX_COLUMNS;
	icon->frame(16 * x, 16 * y, iconWidth(type), iconHeight(type));
	return icon;
}


// Port-only: Java's Enum.ordinal().
int ordinal(ChangeIcons type) {
	switch (type) {
		case ChangeIcons::PD_AMULET:
			return 0;
		case ChangeIcons::PD_BADGE_ASCENT:
			return 1;
		case ChangeIcons::PD_GHOST:
			return 2;
		case ChangeIcons::PD_EYE:
			return 3;
		case ChangeIcons::PD_MONK:
			return 4;
		case ChangeIcons::PD_BAT:
			return 5;
		case ChangeIcons::PD_SKELETON:
			return 6;
		case ChangeIcons::PD_RAT:
			return 7;
		case ChangeIcons::V010_SHPX:
			return 8;
		case ChangeIcons::V010_EARTHROOT:
			return 9;
		case ChangeIcons::V010_POTION_SILVER:
			return 10;
		case ChangeIcons::V010_SCROLL_BERKANAN:
			return 11;
		case ChangeIcons::V011_BLANDFRUIT:
			return 12;
		case ChangeIcons::V011_ANKH:
			return 13;
		case ChangeIcons::V011_SCROLL_LAGUZ:
			return 14;
		case ChangeIcons::V020_HORN:
			return 15;
		case ChangeIcons::V020_RING_DIAMOND:
			return 16;
		case ChangeIcons::V020_MISC:
			return 17;
		case ChangeIcons::V021_SHPX:
			return 18;
		case ChangeIcons::V021_GOO:
			return 19;
		case ChangeIcons::V021_SIGNPOST:
			return 20;
		case ChangeIcons::V022_WEIGHTSTONE:
			return 21;
		case ChangeIcons::V022_DREAMFOIL:
			return 22;
		case ChangeIcons::V022_REMAINS:
			return 23;
		case ChangeIcons::V023_HOURGLASS:
			return 24;
		case ChangeIcons::V023_POTION_CRIMSON:
			return 25;
		case ChangeIcons::V024_HONEYPOT:
			return 26;
		case ChangeIcons::V024_BANDOLIER:
			return 27;
		case ChangeIcons::V030_MAGE_CLOTH:
			return 28;
		case ChangeIcons::V030_DISINTEGRATION:
			return 29;
		case ChangeIcons::V031_GRIM_TRAP:
			return 30;
		case ChangeIcons::V031_MENU_BUTTON:
			return 31;
		case ChangeIcons::V032_TENGU:
			return 32;
		case ChangeIcons::V032_MASTERY:
			return 33;
		case ChangeIcons::V033_PLAYGAMES:
			return 34;
		case ChangeIcons::V034_TRANSLATIONS:
			return 35;
		case ChangeIcons::V035_WARRIOR_CLOTH:
			return 36;
		case ChangeIcons::V035_WARRIOR_HEROARM:
			return 37;
		case ChangeIcons::V040_LONGSWORD:
			return 38;
		case ChangeIcons::V040_STYLUS:
			return 39;
		case ChangeIcons::V041_PLATE:
			return 40;
		case ChangeIcons::V041_RUNICBLADE:
			return 41;
		case ChangeIcons::V042_GLAIVE:
			return 42;
		case ChangeIcons::V043_FLAIL:
			return 43;
		case ChangeIcons::V050_STAIRS:
			return 44;
		case ChangeIcons::V050_QUARTERSTAFF:
			return 45;
		case ChangeIcons::V060_TORCH:
			return 46;
		case ChangeIcons::V060_RATION:
			return 47;
		case ChangeIcons::V060_GREATAXE:
			return 48;
		case ChangeIcons::V061_PAGE:
			return 49;
		case ChangeIcons::V061_BADGE:
			return 50;
		case ChangeIcons::V061_STAIRS:
			return 51;
		case ChangeIcons::V061_RING_TOPAZ:
			return 52;
		case ChangeIcons::V061_CHEST:
			return 53;
		case ChangeIcons::V061_RING_AMETHYST:
			return 54;
		case ChangeIcons::V061_DEW_VIAL:
			return 55;
		case ChangeIcons::V061_STATUE:
			return 56;
		case ChangeIcons::V061_BUGFIX:
			return 57;
		case ChangeIcons::V061_SPELLBOOK:
			return 58;
		case ChangeIcons::V061_ROSE:
			return 59;
		case ChangeIcons::V061_INVENTORY:
			return 60;
		case ChangeIcons::V061_RING_GARNET:
			return 61;
		case ChangeIcons::V061_ETHEREAL_CHAINS:
			return 62;
		case ChangeIcons::V062_ROGUE_CLOTH:
			return 63;
		case ChangeIcons::V062_ROGUE_HEROARM:
			return 64;
		case ChangeIcons::V062_FIRE_TRAP:
			return 65;
		case ChangeIcons::V062_GOLD_CHEST:
			return 66;
		case ChangeIcons::V062_IRON_KEY:
			return 67;
		case ChangeIcons::V062_CORRUPTION:
			return 68;
		case ChangeIcons::V062_CLOAK:
			return 69;
		case ChangeIcons::V062_DAGGER:
			return 70;
		case ChangeIcons::V062_POTION_GOLDEN:
			return 71;
		case ChangeIcons::V062_REMAINS:
			return 72;
		case ChangeIcons::V063_TRIDENT:
			return 73;
		case ChangeIcons::V063_HUNTRESS_CLOTH:
			return 74;
		case ChangeIcons::V063_DART_ICECAP:
			return 75;
		case ChangeIcons::V063_BUFFS_BURNING:
			return 76;
		case ChangeIcons::V063_CORROSION:
			return 77;
		case ChangeIcons::V063_RING_EMERALD:
			return 78;
		case ChangeIcons::V063_MAGE_HEROARM:
			return 79;
		case ChangeIcons::V063_MAGICMISSILE:
			return 80;
		case ChangeIcons::V063_RING_ONYX:
			return 81;
		case ChangeIcons::V064_CHALLENGES:
			return 82;
		case ChangeIcons::V064_INFO:
			return 83;
		case ChangeIcons::V064_CROSSBOW:
			return 84;
		case ChangeIcons::V064_HOLSTER:
			return 85;
		case ChangeIcons::V064_TALISMAN:
			return 86;
		case ChangeIcons::V064_PARALYSIS:
			return 87;
		case ChangeIcons::V064_CHASM:
			return 88;
		case ChangeIcons::V064_SEED_SUNGRASS:
			return 89;
		case ChangeIcons::V065_CLOTH_CURSED:
			return 90;
		case ChangeIcons::V065_BADGE_CHAMPION:
			return 91;
		case ChangeIcons::V065_SWORD_LUCKY:
			return 92;
		case ChangeIcons::V065_SHORTSWORD_CURSED:
			return 93;
		case ChangeIcons::V065_ARMOR_KIT:
			return 94;
		case ChangeIcons::V070_POTION_CRIMSON:
			return 95;
		case ChangeIcons::V070_SCROLL_GYFU:
			return 96;
		case ChangeIcons::V070_REGROWTH:
			return 97;
		case ChangeIcons::V070_SCROLL_NAUDIZ:
			return 98;
		case ChangeIcons::V070_SCROLL_ODAL:
			return 99;
		case ChangeIcons::V070_SCROLL_KAUNAN:
			return 100;
		case ChangeIcons::V070_TRANSFUSION:
			return 101;
		case ChangeIcons::V070_BEACON:
			return 102;
		case ChangeIcons::V070_ARMBAND:
			return 103;
		case ChangeIcons::V070_RETURN_BEACON:
			return 104;
		case ChangeIcons::V070_EXOTIC_ISAZ:
			return 105;
		case ChangeIcons::V070_EXOTIC_AMBER:
			return 106;
		case ChangeIcons::V070_STONE_BLINK:
			return 107;
		case ChangeIcons::V070_SWIFTTHISTLE:
			return 108;
		case ChangeIcons::V070_TOOLKIT:
			return 109;
		case ChangeIcons::V070_ALCHEMY_POT:
			return 110;
		case ChangeIcons::V071_SHURIKEN:
			return 111;
		case ChangeIcons::V071_GAUNTLET:
			return 112;
		case ChangeIcons::V071_RING_RUBY:
			return 113;
		case ChangeIcons::V071_DWARF_KING:
			return 114;
		case ChangeIcons::V071_LEATHER_STONE:
			return 115;
		case ChangeIcons::V071_BADGE_MAGE_UNLOCK:
			return 116;
		case ChangeIcons::V071_HUNTRESS_HEROARM:
			return 117;
		case ChangeIcons::V072_DIRK_BLAZING:
			return 118;
		case ChangeIcons::V072_SEED_SWIFTTHISTLE:
			return 119;
		case ChangeIcons::V072_SPEAR_CHILLING:
			return 120;
		case ChangeIcons::V072_FROSTFIRE_BREW:
			return 121;
		case ChangeIcons::V072_MAGICAL_INFUSION:
			return 122;
		case ChangeIcons::V072_LONGSWORD_BLOCKING:
			return 123;
		case ChangeIcons::V072_ALCHEMICAL_CATALYST:
			return 124;
		case ChangeIcons::V073_PLATE_BRIMSTONE:
			return 125;
		case ChangeIcons::V073_TOMAHAWK:
			return 126;
		case ChangeIcons::V073_SCALE_AFFECTION:
			return 127;
		case ChangeIcons::V073_CURSE_INFUSION:
			return 128;
		case ChangeIcons::V073_DART:
			return 129;
		case ChangeIcons::V073_ARCANE_ARMOR:
			return 130;
		case ChangeIcons::V073_KUNAI:
			return 131;
		case ChangeIcons::V073_LONGSWORD_SWIFT:
			return 132;
		case ChangeIcons::V074_ARCANE_BOMB:
			return 133;
		case ChangeIcons::V074_MAIL_ANTIMAGIC:
			return 134;
		case ChangeIcons::V074_WILD_ENERGY:
			return 135;
		case ChangeIcons::V074_LONGSWORD_BLAZING:
			return 136;
		case ChangeIcons::V074_NOISEMAKER:
			return 137;
		case ChangeIcons::V074_EXOTIC_BERKANAN:
			return 138;
		case ChangeIcons::V074_LIBGDX:
			return 139;
		case ChangeIcons::V074_LIVING_EARTH:
			return 140;
		case ChangeIcons::V074_WARDING:
			return 141;
		case ChangeIcons::V074_SHPX:
			return 142;
		case ChangeIcons::V075_LONGSWORD_CORRUPTING:
			return 143;
		case ChangeIcons::V075_BLASTWAVE:
			return 144;
		case ChangeIcons::V075_ALBINO_RAT:
			return 145;
		case ChangeIcons::V075_TENGU:
			return 146;
		case ChangeIcons::V075_SNAKE:
			return 147;
		case ChangeIcons::V080_GUARD:
			return 148;
		case ChangeIcons::V080_NECROMANCER:
			return 149;
		case ChangeIcons::V080_BUFF_BLESS:
			return 150;
		case ChangeIcons::V080_SPIRIT_BOW:
			return 151;
		case ChangeIcons::V080_SCROLL_TIWAZ:
			return 152;
		case ChangeIcons::V080_HEROARM_WARRIOR:
			return 153;
		case ChangeIcons::V080_DISTORTION_TRAP:
			return 154;
		case ChangeIcons::V080_YOG:
			return 155;
		case ChangeIcons::V080_SPAWNER:
			return 156;
		case ChangeIcons::V080_FROST_ELEMENTAL:
			return 157;
		case ChangeIcons::V080_DM300:
			return 158;
		case ChangeIcons::V080_SHAMAN:
			return 159;
		case ChangeIcons::V080_DM100:
			return 160;
		case ChangeIcons::V081_MISC:
			return 161;
		case ChangeIcons::V081_DISPLAY_VERT:
			return 162;
		case ChangeIcons::V081_POUCH:
			return 163;
		case ChangeIcons::V081_BUFF_MINDVIS:
			return 164;
		case ChangeIcons::V081_AUDIO:
			return 165;
		case ChangeIcons::V082_FROST:
			return 166;
		case ChangeIcons::V082_FIREBLAST:
			return 167;
		case ChangeIcons::V082_NETWORK:
			return 168;
		case ChangeIcons::V082_NEWS:
			return 169;
		case ChangeIcons::V090_CHALS_OFF:
			return 170;
		case ChangeIcons::V090_BADGES:
			return 171;
		case ChangeIcons::V090_TALENTS:
			return 172;
		case ChangeIcons::V091_SPINNER:
			return 173;
		case ChangeIcons::V091_HEARTY_MEAL:
			return 174;
		case ChangeIcons::V092_NATURES_AID:
			return 175;
		case ChangeIcons::V092_CHALICE:
			return 176;
		case ChangeIcons::V092_GOLEM:
			return 177;
		case ChangeIcons::V093_BURNING_FIST:
			return 178;
		case ChangeIcons::V093_TENGU_MASK:
			return 179;
		case ChangeIcons::V093_CROWN:
			return 180;
		case ChangeIcons::V10_STAFF:
			return 181;
		case ChangeIcons::V10_WOOL_BOMB:
			return 182;
		case ChangeIcons::V10_FEAR_STONE:
			return 183;
		case ChangeIcons::V10_SPECTRAL_NECRO:
			return 184;
		case ChangeIcons::V10_GEYSER_TRAP:
			return 185;
		case ChangeIcons::V10_LIQUID_METAL:
			return 186;
		case ChangeIcons::V10_AUDIO:
			return 187;
		case ChangeIcons::V11_DOUBLE_JUMP:
			return 188;
		case ChangeIcons::V11_TOOLKIT:
			return 189;
		case ChangeIcons::V11_SUMMON_ELEMENTAL:
			return 190;
		case ChangeIcons::V11_ENERGY:
			return 191;
		case ChangeIcons::V12_SHIELD_BATTERY:
			return 192;
		case ChangeIcons::V12_DREAMFOIL:
			return 193;
		case ChangeIcons::V12_LIGHT_CLOAK:
			return 194;
		case ChangeIcons::V12_ROT_DART:
			return 195;
		case ChangeIcons::V12_FIREBOMB:
			return 196;
		case ChangeIcons::V12_BADGE_MONHUNT:
			return 197;
		case ChangeIcons::V12_CRYSTAL_DOOR:
			return 198;
		case ChangeIcons::V12_DISPLAY_HORIZ:
			return 199;
		case ChangeIcons::V13_FIRE_ELEMENTAL:
			return 200;
		case ChangeIcons::V13_LEATHER_CURSED:
			return 201;
		case ChangeIcons::V13_CLEANSING_DART:
			return 202;
		case ChangeIcons::V13_CRYSTAL_KEY:
			return 203;
		case ChangeIcons::V13_WAND_PRESERVATION:
			return 204;
		case ChangeIcons::V13_BUFF_AGGRESSION:
			return 205;
		case ChangeIcons::V13_BADGE_DUNGEONEER:
			return 206;
		case ChangeIcons::V13_EXOTIC_ODAL:
			return 207;
		case ChangeIcons::V13_BADGE_DOOMSLAYER:
			return 208;
		case ChangeIcons::V13_BADGE_SCORE:
			return 209;
		case ChangeIcons::V13_CALENDAR_BLUE:
			return 210;
		case ChangeIcons::V13_SEEDED_GREEN:
			return 211;
		case ChangeIcons::V14_EXOTIC_GYFU:
			return 212;
		case ChangeIcons::V14_TELE_GRAB:
			return 213;
		case ChangeIcons::V14_EMPOWERED_STRIKE:
			return 214;
		case ChangeIcons::V14_SANDALS:
			return 215;
		case ChangeIcons::V14_RING_TOURMALINE:
			return 216;
		case ChangeIcons::V20_ROUNDSHIELD:
			return 217;
		case ChangeIcons::V20_DUELIST_HEROARM:
			return 218;
		case ChangeIcons::V20_DUELIST_SCALE:
			return 219;
		case ChangeIcons::V20_DUELIST_CLOTH:
			return 220;
		case ChangeIcons::V21_DUELIST_LEATHER:
			return 221;
		case ChangeIcons::V21_WARHAMMER:
			return 222;
		case ChangeIcons::V21_WHIP:
			return 223;
		case ChangeIcons::V21_PRECISE_ASSAULT:
			return 224;
		case ChangeIcons::V21_SHOPKEEPER:
			return 225;
		case ChangeIcons::V21_TORMENTED_SPIRIT:
			return 226;
		case ChangeIcons::V21_SCYTHE:
			return 227;
		case ChangeIcons::V22_KATANA:
			return 228;
		case ChangeIcons::V22_DIRK:
			return 229;
		case ChangeIcons::V22_WANDMAKER:
			return 230;
		case ChangeIcons::V22_PICKAXE:
			return 231;
		case ChangeIcons::V23_ARROWS:
			return 232;
		case ChangeIcons::V23_CANDY_CANE:
			return 233;
		case ChangeIcons::V23_GNOLL_GUARD:
			return 234;
		case ChangeIcons::V24_ELIXIR_MIGHT:
			return 235;
		case ChangeIcons::V24_ALCHEMIZE:
			return 236;
		case ChangeIcons::V24_RAPIER:
			return 237;
		case ChangeIcons::V24_PUMPKIN_PIE:
			return 238;
		case ChangeIcons::V24_RAT_SKULL:
			return 239;
		case ChangeIcons::V25_STONE_AGGRESSION:
			return 240;
		case ChangeIcons::V25_MOSSY_CLUMP:
			return 241;
		case ChangeIcons::V25_UNSTABLE_SPELL:
			return 242;
		case ChangeIcons::V25_CLOVER:
			return 243;
		case ChangeIcons::V25_BOMB:
			return 244;
		case ChangeIcons::V25_BACKPACK:
			return 245;
		case ChangeIcons::V25_SALT_CUBE:
			return 246;
		case ChangeIcons::V25_CATALOG:
			return 247;
		case ChangeIcons::V30_SHARED_UPGRADES:
			return 248;
		case ChangeIcons::V30_SAI:
			return 249;
		case ChangeIcons::V30_CENSER:
			return 250;
		case ChangeIcons::V30_CLERIC_HEROARM:
			return 251;
		case ChangeIcons::V30_CLERIC_SCALE:
			return 252;
		case ChangeIcons::V30_CLERIC_CLOTH:
			return 253;
		case ChangeIcons::V31_BADGE_SCORE_GOLD:
			return 254;
		case ChangeIcons::V31_GNOLL_EXILE:
			return 255;
		case ChangeIcons::V31_BADGE_MICK:
			return 256;
		case ChangeIcons::V31_LIMES:
			return 257;
		case ChangeIcons::V31_STAIRS:
			return 258;
		case ChangeIcons::V31_SEAL:
			return 259;
		case ChangeIcons::V32_THROWING_HAMMER:
			return 260;
		case ChangeIcons::V32_SURVIVE_INUITION:
			return 261;
		case ChangeIcons::V32_JAVELIN:
			return 262;
		case ChangeIcons::V33_BOLAS:
			return 263;
		case ChangeIcons::V33_PROJECTILE_MOMENTUM:
			return 264;
		case ChangeIcons::V33_CHALICE_UPGRADED:
			return 265;
		case ChangeIcons::V33_RANDOMIZE:
			return 266;
		case ChangeIcons::V33_SKELETON_KEY:
			return 267;
		case ChangeIcons::V33_IMP:
			return 268;
		case ChangeIcons::V40_CITY_CARPET:
			return 269;
		case ChangeIcons::V40_POTION_CRIMSON:
			return 270;
		case ChangeIcons::V40_GREATSWORD_CRYSTAL:
			return 271;
		case ChangeIcons::V40_VAULTSKELE_INVESTIGATING:
			return 272;
		case ChangeIcons::V40_CHANGES:
			return 273;
		case ChangeIcons::V40_COMBO_STRIKE:
			return 274;
		case ChangeIcons::V40_STONE_AGGRESSION:
			return 275;
		case ChangeIcons::V40_BARKSKIN:
			return 276;
	}
	return 0;
}

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
