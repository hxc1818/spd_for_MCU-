// SPD-MCU -- port of the nested windows of
// com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic
// .ScrollOfEnchantment (SPN v4.0.3): WndEnchantSelect and WndConfirmCancel.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfEnchantment.java (:151-211, :275-306).
//
// WHAT THIS IS: the three-option weapon-enchantment picker behind a Scroll of
// Enchantment (each option has an INFO button showing its WndTitledMessage)
// and the cancel-confirmation dialog shared with WndGlyphSelect. The fourth
// "cancel" option opens WndConfirmCancel, which either reopens the picker
// ("no") or clears the saved selection ("yes"). The static saved selection
// mirrors Java's static fields, which PixelScene.restoreWindows reads back.
//
// PORT NOTES / SEAMS
//   * Java nests both classes inside ScrollOfEnchantment; the port keeps them
//     as windows/ classes (the Wave 58 lane B brief). WndConfirmCancel lives
//     with the enchant picker because Java declares it there; WndGlyphSelect
//     is its own file.
//   * WndEnchantSelect extends WndOptions and overrides hasInfo()/onInfo().
//     C++ cannot dispatch to a subclass from a base constructor, so the
//     constructor calls clearBody() and re-runs layoutBody() once the dynamic
//     type is complete (see WndOptions.h).
//   * The Java private static fields wep/enchantments are exposed through
//     savedWeapon()/savedEnchantments()/clearSaved() (Java's nested classes
//     assign them directly; the port's WndConfirmCancel is a separate class).
//   * The no-arg constructor is Java's window-restore path: it reads the saved
//     statics back when PixelScene::restoreWindows() rebuilds the window.
//     Both windows are created through
//     PixelScene::makeRestorableWindow<T>(args...), the argument-taking
//     factory, so a saved instance is rebuilt from exactly the static
//     selection this file keeps (Java's fields). WndEnchantSelect registers a
//     restore factory instead of SPD_REGISTER_WINDOW: when the static
//     selection is gone it returns null (Java's no-arg constructor NPEs and
//     restoreWindows catches it) and logs the eaten failure.
//   * The ItemSprite icon is built from a temporary ScrollOfEnchantment:
//     ItemSprite::view(Item*) only copies image/glowing/emitter, it does not
//     keep the item pointer.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: public static class WndEnchantSelect extends WndOptions
// (ScrollOfEnchantment.java:151).
class WndEnchantSelect : public WndOptions {
public:
	WndEnchantSelect(spd::Ref<items::weapon::Weapon> wep,
	                 spd::Ref<items::weapon::Weapon::Enchantment> ench1,
	                 spd::Ref<items::weapon::Weapon::Enchantment> ench2,
	                 spd::Ref<items::weapon::Weapon::Enchantment> ench3);
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key). The
	// class is nested in ScrollOfEnchantment in Java.
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	    "ScrollOfEnchantment$WndEnchantSelect";

	// Java's no-arg constructor for PixelScene.restoreWindows (:157-159).
	WndEnchantSelect();
	~WndEnchantSelect() override = default;

	// The Java private statics (:153-154), read by WndConfirmCancel and
	// tests. savedWeapon() may be null exactly like Java's wep.
	static const spd::Ref<items::weapon::Weapon>& savedWeapon();
	static const std::vector<spd::Ref<items::weapon::Weapon::Enchantment>>&
	savedEnchantments();
	static void clearSaved();

	// Java (:206-209): do nothing, the reader has to cancel.
	void onBackPressed() override;

protected:
	// Java (:179-204).
	void onSelect(int index) override;
	bool hasInfo(int index) override;
	void onInfo(int index) override;

private:
	// Java (:153-154): private static Weapon wep; Enchantment[] enchantments.
	static spd::Ref<items::weapon::Weapon> wep_;
	static std::vector<spd::Ref<items::weapon::Weapon::Enchantment>> enchantments_;
};

// Java: public static class WndConfirmCancel extends WndOptions (:275).
class WndConfirmCancel : public WndOptions {
public:
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key). The
	// class is nested in ScrollOfEnchantment in Java.
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	    "ScrollOfEnchantment$WndConfirmCancel";

	// Java's no-arg constructor (:277-283) - the window-restore path.
	WndConfirmCancel();
	~WndConfirmCancel() override = default;

	// Java (:302-305): do nothing.
	void onBackPressed() override;

protected:
	// Java (:285-300).
	void onSelect(int index) override;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
