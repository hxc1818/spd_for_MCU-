// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.HeroIcon
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   HeroIcon.java
//
// WHAT THIS IS: one 16x16 frame of interfaces/hero_icons.png, indexed by the
// icon id constants below (hero subclass, armor ability, action, cleric spell).
//
// PORT NOTES
//   * Java's four constructors all do the same thing -- slice the shared film
//     and take X.icon(). The port exposes that shared core as HeroIcon(int)
//     and keeps the ArmorAbility, Action, ClericSpell and HeroSubClass
//     overloads (those classes exist in the C++ tree now).
//   * interfaces/hero_icons.png resolves through UiAtlas (Texture::get with a
//     retry); without the HAL asset loader a placeholder with the real 128x256
//     dimensions keeps the TextureFilm frame rectangles Java-exact.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ActionIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/TextureFilm.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class HeroIcon : public watabou::noosa::Image {
public:
	// Java: private static final int SIZE = 16;
	static constexpr int SIZE = 16;

	// transparent icon
	static constexpr int NONE = 127;

	// subclasses
	static constexpr int BERSERKER = 0;
	static constexpr int GLADIATOR = 1;
	static constexpr int BATTLEMAGE = 2;
	static constexpr int WARLOCK = 3;
	static constexpr int ASSASSIN = 4;
	static constexpr int FREERUNNER = 5;
	static constexpr int SNIPER = 6;
	static constexpr int WARDEN = 7;
	static constexpr int CHAMPION = 8;
	static constexpr int MONK = 9;
	static constexpr int PRIEST = 10;
	static constexpr int PALADIN = 11;

	// abilities
	static constexpr int HEROIC_LEAP = 16;
	static constexpr int SHOCKWAVE = 17;
	static constexpr int ENDURE = 18;
	static constexpr int ELEMENTAL_BLAST = 19;
	static constexpr int WILD_MAGIC = 20;
	static constexpr int WARP_BEACON = 21;
	static constexpr int SMOKE_BOMB = 22;
	static constexpr int DEATH_MARK = 23;
	static constexpr int SHADOW_CLONE = 24;
	static constexpr int SPECTRAL_BLADES = 25;
	static constexpr int NATURES_POWER = 26;
	static constexpr int SPIRIT_HAWK = 27;
	static constexpr int CHALLENGE = 28;
	static constexpr int ELEMENTAL_STRIKE = 29;
	static constexpr int FEINT = 30;
	static constexpr int ASCENDED_FORM = 31;
	static constexpr int TRINITY = 32;
	static constexpr int POWER_OF_MANY = 33;
	static constexpr int RATMOGRIFY = 34;

	// cleric spells
	static constexpr int GUIDING_LIGHT = 40;
	static constexpr int HOLY_WEAPON = 41;
	static constexpr int HOLY_WARD = 42;
	static constexpr int HOLY_INTUITION = 43;
	static constexpr int SHIELD_OF_LIGHT = 44;
	static constexpr int RECALL_GLYPH = 45;
	static constexpr int SUNRAY = 46;
	static constexpr int DIVINE_SENSE = 47;
	static constexpr int BLESS = 48;
	static constexpr int CLEANSE = 49;
	static constexpr int RADIANCE = 50;
	static constexpr int HOLY_LANCE = 51;
	static constexpr int HALLOWED_GROUND = 52;
	static constexpr int MNEMONIC_PRAYER = 53;
	static constexpr int SMITE = 54;
	static constexpr int LAY_ON_HANDS = 55;
	static constexpr int AURA_OF_PROTECTION = 56;
	static constexpr int WALL_OF_LIGHT = 57;
	static constexpr int DIVINE_INTERVENTION = 58;
	static constexpr int JUDGEMENT = 59;
	static constexpr int FLASH = 60;
	static constexpr int BODY_FORM = 61;
	static constexpr int MIND_FORM = 62;
	static constexpr int SPIRIT_FORM = 63;
	static constexpr int BEAMING_RAY = 64;
	static constexpr int LIFE_LINK = 65;
	static constexpr int STASIS = 66;

	// all cleric spells have a separate icon with no background for the
	// action indicator
	static constexpr int SPELL_ACTION_OFFSET = 32;

	// action indicator visuals
	static constexpr int BERSERK = 104;
	static constexpr int COMBO = 105;
	static constexpr int PREPARATION = 106;
	static constexpr int MOMENTUM = 107;
	static constexpr int SNIPERS_MARK = 108;
	static constexpr int WEAPON_SWAP = 109;
	static constexpr int MONK_ABILITIES = 110;

	// Port-only shared core of Java's four constructors; see PORT NOTES.
	explicit HeroIcon(int icon);
	// Java: public HeroIcon( ArmorAbility abil )
	explicit HeroIcon(actors::hero::abilities::ArmorAbility& abil);
	// Java: public HeroIcon( HeroSubClass subCls )
	explicit HeroIcon(actors::hero::HeroSubClass subCls);
	// Java: public HeroIcon( ActionIndicator.Action action )
	explicit HeroIcon(ActionIndicator::Action& action);
	// Java: public HeroIcon( ClericSpell spell )
	explicit HeroIcon(actors::hero::spells::ClericSpell& spell);

private:
	static watabou::noosa::TextureFilm& film();
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
