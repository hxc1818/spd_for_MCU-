// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BuffIndicator
// (SPN v4.0.3), surface: the icon-id constants.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   BuffIndicator.java
// reduced to the members the headless actor/buff code reads:
//
//   public static final int NONE = 127;   (BuffIndicator.java:49)
//
// Buff.java's icon() (:94-96) returns NONE, and every buff subclass that
// draws an icon overrides icon() with a different constant from the same
// class. The constants below land with their first ported reader (each
// value is Java's verbatim id, so a save/UI consumer can never see a
// shifted number):
//
//   PARALYSIS   4   (Paralysis)          TIME        7   (Slow)
//   ROOTS       11  (Roots)
//   TERROR      10  (Terror/Dread)      INVISIBLE   12  (Invisibility)
//   WEAKNESS    14  (Weakness)          FROST       15  (Chill)
//   BLINDNESS   16  (Blindness)
//   FURY        18  (Fury)              HEART       21  (Charm)
//   CRIPPLE     23  (Cripple)
//   MAGIC_SLEEP 30  (MagicalSleep)      FORESIGHT   32  (Foresight)
//   VERTIGO     33  (Vertigo)
//   RECHARGING  34  (Recharging)        LOCKED_FLOOR 35 (LockedFloor)
//   CORRUPT     36  (Doom)              BLESS       37  (Bless)
//   HASTE       41  (Haste/Stamina)     WEAPON      45  (Talent$ProvokedAnger
//                                                       Tracker/...LingeringMagic)
//   VULNERABLE  46  (Vulnerable)        HEX         47  (Hex)
//   DEGRADE     48  (Degrade)
//   UPGRADE     50  (Adrenaline/...)    ANKH        52  (Invulnerability)
//   TARGETED    54  (SwarmIntelTracker) INVERT_MARK 57  (SoulMark/...)
//   DAZE        70  (Daze)             WAND        72  (WandEmpower)
//   SPELL_FOOD  75  (Talent$SatiatedSpellsTracker)
//   MIND_VISION 0   (Monk$Focus)
//
// NOT PORTED (needs the noosa UI layer, which is a later batch):
//   * the BuffIndicator noosa Component itself, its layout, and the
//     per-instance icon cache;
//   * refreshHeroIcons()/refreshHero(), the static instance plumbing, and
//     every icon constant with no ported reader yet;
//   * BuffIndicator.iconColor()/tint() -- the Image/Icon layer.
//
// A class with constexpr ints inside a header is the whole port; adding the
// UI later fills this same file out without touching any caller.
#pragma once

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class BuffIndicator {
public:
	// Java: public static final int NONE = 127; (:49). An icon id meaning
	// "this buff draws nothing".
	static constexpr int32_t NONE = 127;
	// The constants with a ported reader. Values are BuffIndicator.java's.
	static constexpr int32_t PARALYSIS = 4;
	static constexpr int32_t TIME = 7;
	static constexpr int32_t TERROR = 10;
	static constexpr int32_t ROOTS = 11;
	static constexpr int32_t INVISIBLE = 12;
	static constexpr int32_t WEAKNESS = 14;
	static constexpr int32_t FROST = 15;
	static constexpr int32_t BLINDNESS = 16;
	static constexpr int32_t FURY = 18;
	static constexpr int32_t CRIPPLE = 23;
	static constexpr int32_t FORESIGHT = 32;
	static constexpr int32_t VERTIGO = 33;
	static constexpr int32_t RECHARGING = 34;
	static constexpr int32_t LOCKED_FLOOR = 35;
	static constexpr int32_t CORRUPT = 36;
	static constexpr int32_t BLESS = 37;
	static constexpr int32_t HASTE = 41;
	static constexpr int32_t WEAPON = 45;
	static constexpr int32_t VULNERABLE = 46;
	static constexpr int32_t HEX = 47;
	static constexpr int32_t DEGRADE = 48;
	static constexpr int32_t UPGRADE = 50;
	static constexpr int32_t ANKH = 52;
	static constexpr int32_t NOINV = 53;
	static constexpr int32_t TARGETED = 54;
	static constexpr int32_t INVERT_MARK = 57;
	static constexpr int32_t DAZE = 70;
	static constexpr int32_t WAND = 72;
	static constexpr int32_t SPELL_FOOD = 75;

	// Java: public static final int MIND_VISION = 0; (BuffIndicator.java:53),
	// read by Monk$Focus::icon().
	static constexpr int32_t MIND_VISION = 0;

	// The combat/DOT batch's readers.
	static constexpr int32_t FIRE = 2;       // Burning
	static constexpr int32_t POISON = 3;     // Poison, Corrosion
	static constexpr int32_t OOZE = 8;       // Ooze
	static constexpr int32_t ARMOR = 20;     // Barrier, Berserk, PrismaticGuard
	static constexpr int32_t BLEEDING = 26;  // Bleeding
	static constexpr int32_t WELL_FED = 43;  // WellFed
	static constexpr int32_t HEALING = 44;   // Healing
	static constexpr int32_t SEAL_SHIELD = 84;  // BrokenSeal$WarriorShield

	// The status/control batch's readers.
	static constexpr int32_t HEART = 21;        // Charm
	static constexpr int32_t MAGIC_SLEEP = 30;  // MagicalSleep
	// Dread draws TERROR (10), Java's own icon choice (Dread.java:104).

	// The sight/movement batch's readers.
	static constexpr int32_t LEVITATION = 1;  // Levitation
	static constexpr int32_t LIGHT = 22;      // Light

	// The stealth/amok batch's readers.
	static constexpr int32_t AMOK = 9;     // Amok
	static constexpr int32_t SHADOWS = 13;  // Shadows

	// The Wave 24A buffs' readers. Values are BuffIndicator.java's:
	// HERB_HEALING 19 (:72), IMMUNITY 25 (:78), PINCUSHION 49 (:102).
	static constexpr int32_t HERB_HEALING = 19;  // LifeLink
	static constexpr int32_t IMMUNITY = 25;      // BlobImmunity
	static constexpr int32_t PINCUSHION = 49;    // PinCushion

	// The Wave 28A buffs' readers. Values are BuffIndicator.java's:
	// HUNGER 5 (:54), STARVATION 6 (:55), COMBO 17 (:66), DROWSY 29 (:78).
	static constexpr int32_t HUNGER = 5;      // Hunger (below STARVING)
	static constexpr int32_t STARVATION = 6;  // Hunger (starving)
	static constexpr int32_t COMBO = 17;      // MagicImmune
	static constexpr int32_t DROWSY = 29;     // Drowsy
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
