// SPD-MCU -- port of the nested window
// com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric
// .Trinity$WndUseTrinity (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/cleric/Trinity.java (:109-285).
//
// WHAT THIS IS: the window Trinity::activate opens when at least one form is
// imbued. Java builds one RedButton per imbued form (body/mind/spirit); each
// button applies that form's effect and spends the ability's charge.
//
// PORT NOTES / SEAMS
//   * The Java class is Trinity's inner class and reads Trinity's private
//     bodyForm/mindForm/spiritForm fields. The port reads them through
//     Trinity::formAt() (port-only accessors added for these windows), so the
//     three form buttons and their labels are real.
//   * The labels are Java's: Messages.get(WndUseTrinity, <slot>,
//     Messages.titleCase(formName)) + " " + Trinity::trinityItemUseText(form).
//   * The three RedButton click bodies are the public useBodyForm(),
//     useMindForm() and useSpiritForm() methods (port-only visibility, see
//     below). They apply the BodyForm / MindForm / SpiritForm buff or effect,
//     spend the armor charge, update the quickslot and hide the window, per
//     Java.
//   * The MIND click installs MindForm's target selector through
//     GameScene::selectCell (the MindSelectorListener adapter) and, when the
//     mind item uses targeting and the armor is quickslotted, calls
//     QuickSlotButton::useTargeting on its slot, exactly like Java (:219-221).
//     mindSelector() exposes the installed selector so a headless test can
//     drive the selection the cell selector would deliver.
//   * The TELEPORT sample, the hero sprite operate and the button icons are
//     wired. The BODY icon reads the equipped weapon/armour image through the
//     read-only Item::image() accessor and pairs it with the form's glow (the
//     class default icon when nothing is equipped); the MIND/SPIRIT icons are
//     an ItemSprite of the form item (Java :156-160/:190-194/:224/:271).
//   * The temporary display item in the BODY click bodies copies the equipped
//     item's image, exactly like Java's `w.image = equipped.image`, through
//     the Item::setImage(int) write half of Java's public image field.
//   * HeroIcon(Trinity.this) is the HeroIcon(ArmorAbility&) constructor,
//     which reads Trinity::icon().
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: public class WndUseTrinity extends WndTitledMessage (Trinity.java:109).
class WndUseTrinity : public WndTitledMessage {
public:
	// Java (:111-283). `trinity` is the enclosing instance Java's inner class
	// reads; `armor` is the ClassArmor whose charge the effects spend.
	WndUseTrinity(actors::hero::abilities::cleric::Trinity& trinity,
	              items::armor::ClassArmor& armor);
	~WndUseTrinity() override = default;

	// Port-only: Java's anonymous RedButton onClick() bodies, public so a
	// headless test can drive them without synthesising a pointer event.
	// `form` is the slot's stored form, exactly what the button captured.
	void useBodyForm(const spd::Ref<spd::Bundlable>& form);
	void useMindForm(const spd::Ref<spd::Bundlable>& form);
	void useSpiritForm(const spd::Ref<spd::Bundlable>& form);

	// Port-only: the MindForm selector the last MIND click installed (Java
	// hands the anonymous listener straight to GameScene.selectCell).
	spd::Ref<actors::hero::spells::MindForm::targetSelector> mindSelector()
		const {
		return mindEffect_;
	}

	// The Messages chain: Java's nested binary name.
	static const messages::MessageClass& wndUseTrinityMessages();

private:
	// The enclosing ability (Java's implicit outer reference) -- the click
	// bodies read its message class for the no_duplicate GLog lines.
	actors::hero::abilities::cleric::Trinity* trinity_ = nullptr;
	// The armor whose charge the click bodies spend (Java's enclosing local).
	items::armor::ClassArmor* armor_ = nullptr;
	// The selector the MIND click prepared for GameScene::selectCell.
	spd::Ref<actors::hero::spells::MindForm::targetSelector> mindEffect_;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
