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
//   * The BODY click applies the BodyForm buff (Crystal also gets its
//     durability), enchants a temporary WornShortsword / inscribes a
//     ClothArmor and spends the charge. GLog, ItemSprite, the hero sprite
//     operate and the TELEPORT sample are sprite/audio seams.
//   * The MIND click installs MindForm's target selector through
//     GameScene::selectCell (the adapter below). MindForm::targetSelector's
//     own onSelect/prompt are still loud stubs, QuickSlotButton.useTargeting
//     is UI (and needs a Ref<Item> for the borrowed armor), and the
//     Enchanting/sprite/audio tail is a seam.
//   * The SPIRIT click applies the ring/Chalice buff or the artifact effect
//     and spends the charge; its sprite/enchanting/audio tail is a seam.
//   * HeroIcon(Trinity.this) is the HeroIcon(ArmorAbility&) constructor,
//     which reads Trinity::icon().
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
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

	// The Messages chain: Java's nested binary name.
	static const messages::MessageClass& wndUseTrinityMessages();
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
