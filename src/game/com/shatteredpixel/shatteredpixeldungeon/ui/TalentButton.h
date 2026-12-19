// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.TalentButton
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   TalentButton.java
//
// WHAT THIS IS: one 20x26 talent cell: a talent icon over the talent_button
// chrome, a translucent fill bar showing points invested, and a Button hit
// area. Clicking opens the talent info window (see the seam below) and
// upgradeTalent() spends one available point.
//
// PORT NOTES / SEAMS
//   * Java's constructor relies on Button's constructor having run
//     createChildren(); C++ cannot dispatch to a virtual from a constructor, so
//     the constructor only stores its arguments and create() runs init(). The
//     Java constructor tail (hotArea.blockLevel, bg.frame, the icon) runs in
//     createChildren(), preserving Java's child order (hotArea, fill, bg, icon).
//   * Java's hoverText() override has no counterpart: the port's Button has no
//     hover/tooltip hook (Tooltip is not wired into Button), so it is not
//     represented. The same text is available from
//     Messages.titleCase(talentTitle(talent)).
//   * WndInfoTalent is ported. onClick() opens it for every branch: UPGRADE
//     (the callback runs upgradeTalent()), METAMORPH_CHOOSE (the callback
//     hides WndMetamorphChoose and shows WndMetamorphReplace) and
//     METAMORPH_REPLACE (the callback rewrites the hero's talent maps, calls
//     ScrollOfMetamorphosis::onMetamorph and hides WndMetamorphReplace).
//     The two metamorph callbacks copy the button's talent/tier before hiding
//     a window: hiding destroys the button they were reached through (Java's
//     GC kept it alive mid-call).
//   * upgradeTalent()'s Java emitter recycle has no C++ equivalent (Group's
//     recycle() has no Class filter and there is no RTTI); the port keeps a
//     per-button Emitter added to the parent instead. The Speck burst needs the
//     effects sheet injected by the host (the usual Speck asset seam).
//
// NAME NOTE: Java's `ArrayList<...>` collections become spd::ArrayList here,
// matching the rest of the port.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentIcon.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
enum class Talent : int32_t;
}  // namespace hero
}  // namespace actors

namespace ui {

class TalentButton : public Button {
public:
	// Java: public static final int WIDTH = 20; HEIGHT = 26;
	static constexpr int WIDTH = 20;
	static constexpr int HEIGHT = 26;

	// Java: public enum Mode { INFO, UPGRADE, METAMORPH_CHOOSE,
	// METAMORPH_REPLACE }
	enum class Mode { INFO, UPGRADE, METAMORPH_CHOOSE, METAMORPH_REPLACE };

	// Java: public TalentButton(int tier, Talent talent, int points, Mode mode)
	TalentButton(int tier, actors::hero::Talent talent, int points, Mode mode);

	// Makes a fully initialised button: makeRef + init().
	static spd::Ref<TalentButton> create(int tier, actors::hero::Talent talent,
	                                    int points, Mode mode);

	// Java: public void enable( boolean value )
	void enable(bool value);

	// Java: public void upgradeTalent() -- virtual: TalentsPane's
	// anonymous subclass overrides it to refresh its stars.
	virtual void upgradeTalent();

	// Java package-private fields. TalentsPane reads `talent` and
	// `pointsInTalent` from the same package; C++ keeps them public.
	int tier = 0;
	actors::hero::Talent talent;
	int pointsInTalent = 0;
	Mode mode = Mode::INFO;

protected:
	// Java: TalentIcon icon; Image bg;
	spd::Ref<TalentIcon> icon;
	spd::Ref<watabou::noosa::Image> bg;
	// Java: ColorBlock fill;
	spd::Ref<watabou::noosa::ColorBlock> fill;

	// Java: @Override protected void createChildren()
	void createChildren() override;
	// Java: @Override protected void layout()
	void layout() override;
	// Java: @Override protected void onClick()
	void onClick() override;
	// Java: @Override protected void onPointerDown()
	void onPointerDown() override;
	// Java: @Override protected void onPointerUp()
	void onPointerUp() override;

private:
	// Java's parent.recycle(Emitter.class) pool replacement (see the header
	// note); owned by the parent group once added, kept alive here too.
	spd::Ref<watabou::noosa::particles::Emitter> emitter_;
	bool talentButtonInitialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
