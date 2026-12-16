// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BuffIndicator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   BuffIndicator.java
//
// WHAT THIS IS: the row of buff icons shown over the hero (and over bosses).
// Every active buff whose icon() is not NONE gets a BuffButton; the buttons are
// laid out in rows that wrap at the component width (or a per-row limit),
// squish together when the last row overflows, and fade out with an
// AlphaTweener when the buff ends. refreshHero()/refreshBoss() are the static
// hooks the game calls when the buff set changes.
//
// PORT NOTES
//   * BuffButton's icon is a BuffIcon stored in IconButton::icon_; with no RTTI
//     a static_cast is used at the one place Java writes (BuffIcon)icon.
//   * WndInfoBuff is ported, so BuffButton::onClick() opens it through
//     GameScene::show like Java.
//   * Sample.INSTANCE.play( Assets.Sounds.CLICK ) goes through
//     Sample::play(asset), like IconButton.
//   * Java's static heroInstance/bossInstance are raw non-owning pointers here
//     (Java's references keep the instance alive; the owning Group does that
//     in the port). destroy() clears them exactly like Java.
//   * The header keeps the constants light for the ~40 files that only read an
//     icon id: the Buff and nested BuffButton types are only forward-declared.
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
namespace buffs {
class Buff;
}  // namespace buffs
}  // namespace actors

namespace ui {

class BuffIndicator : public watabou::noosa::ui::Component {
public:
	// The icon ids, Java's declaration order (:49-138). An id is a column of
	// the buffs sheets; values are kept verbatim so save/UI consumers never
	// see a shifted number.

	// transparent icon
	static constexpr int32_t NONE = 127;

	static constexpr int32_t MIND_VISION = 0;
	static constexpr int32_t LEVITATION = 1;
	static constexpr int32_t FIRE = 2;
	static constexpr int32_t POISON = 3;
	static constexpr int32_t PARALYSIS = 4;
	static constexpr int32_t HUNGER = 5;
	static constexpr int32_t STARVATION = 6;
	static constexpr int32_t TIME = 7;
	static constexpr int32_t OOZE = 8;
	static constexpr int32_t AMOK = 9;
	static constexpr int32_t TERROR = 10;
	static constexpr int32_t ROOTS = 11;
	static constexpr int32_t INVISIBLE = 12;
	static constexpr int32_t SHADOWS = 13;
	static constexpr int32_t WEAKNESS = 14;
	static constexpr int32_t FROST = 15;
	static constexpr int32_t BLINDNESS = 16;
	static constexpr int32_t COMBO = 17;
	static constexpr int32_t FURY = 18;
	static constexpr int32_t HERB_HEALING = 19;
	static constexpr int32_t ARMOR = 20;
	static constexpr int32_t HEART = 21;
	static constexpr int32_t LIGHT = 22;
	static constexpr int32_t CRIPPLE = 23;
	static constexpr int32_t BARKSKIN = 24;
	static constexpr int32_t IMMUNITY = 25;
	static constexpr int32_t BLEEDING = 26;
	static constexpr int32_t MARK = 27;
	static constexpr int32_t DEFERRED = 28;
	static constexpr int32_t DROWSY = 29;
	static constexpr int32_t MAGIC_SLEEP = 30;
	static constexpr int32_t THORNS = 31;
	static constexpr int32_t FORESIGHT = 32;
	static constexpr int32_t VERTIGO = 33;
	static constexpr int32_t RECHARGING = 34;
	static constexpr int32_t LOCKED_FLOOR = 35;
	static constexpr int32_t CORRUPT = 36;
	static constexpr int32_t BLESS = 37;
	static constexpr int32_t RAGE = 38;
	static constexpr int32_t SACRIFICE = 39;
	static constexpr int32_t BERSERK = 40;
	static constexpr int32_t HASTE = 41;
	static constexpr int32_t PREPARATION = 42;
	static constexpr int32_t WELL_FED = 43;
	static constexpr int32_t HEALING = 44;
	static constexpr int32_t WEAPON = 45;
	static constexpr int32_t VULNERABLE = 46;
	static constexpr int32_t HEX = 47;
	static constexpr int32_t DEGRADE = 48;
	static constexpr int32_t PINCUSHION = 49;
	static constexpr int32_t UPGRADE = 50;
	static constexpr int32_t MOMENTUM = 51;
	static constexpr int32_t ANKH = 52;
	static constexpr int32_t NOINV = 53;
	static constexpr int32_t TARGETED = 54;
	static constexpr int32_t IMBUE = 55;
	static constexpr int32_t ENDURE = 56;
	static constexpr int32_t INVERT_MARK = 57;
	static constexpr int32_t NATURE_POWER = 58;
	static constexpr int32_t AMULET = 59;
	static constexpr int32_t DUEL_CLEAVE = 60;
	static constexpr int32_t DUEL_GUARD = 61;
	static constexpr int32_t DUEL_SPIN = 62;
	static constexpr int32_t DUEL_EVASIVE = 63;
	static constexpr int32_t DUEL_DANCE = 64;
	static constexpr int32_t DUEL_BRAWL = 65;
	static constexpr int32_t DUEL_XBOW = 66;
	static constexpr int32_t CHALLENGE = 67;
	static constexpr int32_t MONK_ENERGY = 68;
	static constexpr int32_t DUEL_COMBO = 69;
	static constexpr int32_t DAZE = 70;
	static constexpr int32_t DISGUISE = 71;
	static constexpr int32_t WAND = 72;
	static constexpr int32_t HOLY_WEAPON = 73;
	static constexpr int32_t HOLY_ARMOR = 74;
	static constexpr int32_t SPELL_FOOD = 75;
	static constexpr int32_t LIGHT_SHIELD = 76;
	static constexpr int32_t HOLY_SIGHT = 77;
	static constexpr int32_t GLYPH_RECALL = 78;
	static constexpr int32_t ASCEND = 79;
	static constexpr int32_t PROT_AURA = 80;
	static constexpr int32_t ILLUMINATED = 81;
	static constexpr int32_t TRINITY_FORM = 82;
	static constexpr int32_t MANY_POWER = 83;
	static constexpr int32_t SEAL_SHIELD = 84;
	static constexpr int32_t THROWN_WEP = 85;

	// Java: public static final int SIZE_SMALL = 7; SIZE_LARGE = 16;
	static constexpr int SIZE_SMALL = 7;
	static constexpr int SIZE_LARGE = 16;

	// Java: public BuffIndicator( Char ch, boolean large )
	BuffIndicator(spd::Ref<actors::Char> ch, bool large);

	// Java: @Override public void destroy()
	void destroy() override;
	// Java: @Override public synchronized void update()
	void update() override;

	// Java: public boolean allBuffsVisible()
	bool allBuffsVisible() const;

	// Java: public static void refreshHero() / refreshBoss()
	static void refreshHero();
	static void refreshBoss();
	// Java: public static void setBossInstance( BuffIndicator boss )
	static void setBossInstance(BuffIndicator* boss);

	// Java: public float[] rowWidthLimits = new float[9]; (0 = no limit)
	float rowWidthLimits[9] = {};
	// Java: public float[] rowHeightAdjusts = new float[9]; (0 = default 1)
	float rowHeightAdjusts[9] = {};

	// Java: public int maxBuffs = 14;
	int maxBuffs = 14;

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	class BuffButton;

	// Java: private static BuffIndicator heroInstance; bossInstance;
	static BuffIndicator* heroInstance;
	static BuffIndicator* bossInstance;

	// Java: private LinkedHashMap<Buff, BuffButton> buffButtons
	// Insertion order is kept (Java's LinkedHashMap); lookups scan.
	std::vector<std::pair<spd::Ref<actors::buffs::Buff>,
	                       spd::Ref<BuffButton>>>
	    buffButtons;
	// Java: private boolean needsRefresh;
	bool needsRefresh = false;
	// Java: private Char ch;
	spd::Ref<actors::Char> ch;
	// Java: private boolean large = false;
	bool large = false;
	// Java: private boolean buffsHidden = false;
	bool buffsHidden = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
