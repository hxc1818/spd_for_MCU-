// SPD-MCU -- port of the nested window
// com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic
// .ScrollOfEnchantment$WndGlyphSelect (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfEnchantment.java (:213-273).
//
// WHAT THIS IS: the three-option armor-glyph picker behind a Scroll of
// Enchantment -- WndEnchantSelect's armor twin. Each option has an INFO button
// showing the glyph's WndTitledMessage; the fourth "cancel" option opens the
// shared WndConfirmCancel (windows/WndEnchantSelect.h).
//
// PORT NOTES / SEAMS
//   * See WndEnchantSelect.h for the clearBody()/layoutBody() rebuild, the
//     saved-selection accessors and the restore path (the argument-taking
//     PixelScene::makeRestorableWindow<T>(args...) factory records the window;
//     the no-arg constructor rebuilds it from the saved statics).
//   * Java's Armor.Glyph.random*() tables are loud stubs in this tree
//     (Armor.cpp), so ScrollOfEnchantment's armor branch cannot reach this
//     window yet; the window itself is complete and testable with concrete
//     glyph instances.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: public static class WndGlyphSelect extends WndOptions (:213).
class WndGlyphSelect : public WndOptions {
public:
	WndGlyphSelect(spd::Ref<items::armor::Armor> arm,
	               spd::Ref<items::armor::Armor::Glyph> glyph1,
	               spd::Ref<items::armor::Armor::Glyph> glyph2,
	               spd::Ref<items::armor::Armor::Glyph> glyph3);
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key). The
	// class is nested in ScrollOfEnchantment in Java.
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	    "ScrollOfEnchantment$WndGlyphSelect";

	// Java's no-arg constructor for PixelScene.restoreWindows (:218-220).
	WndGlyphSelect();
	~WndGlyphSelect() override = default;

	// The Java private statics (:215-216). savedArmor() may be null.
	static const spd::Ref<items::armor::Armor>& savedArmor();
	static const std::vector<spd::Ref<items::armor::Armor::Glyph>>& savedGlyphs();
	static void clearSaved();

	// Java (:268-271): do nothing, the reader has to cancel.
	void onBackPressed() override;

protected:
	// Java (:241-266).
	void onSelect(int index) override;
	bool hasInfo(int index) override;
	void onInfo(int index) override;

private:
	// Java (:215-216): private static Armor arm; Glyph[] glyphs.
	static spd::Ref<items::armor::Armor> arm_;
	static std::vector<spd::Ref<items::armor::Armor::Glyph>> glyphs_;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
