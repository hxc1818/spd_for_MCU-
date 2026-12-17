// SPD-MCU -- port of Trinity$WndUseTrinity (SPN v4.0.3), implementation.
// WndUseTrinity.h owns the port's scope and its seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseTrinity.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

namespace cleric = actors::hero::abilities::cleric;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"Trinity$WndUseTrinity";

// Java's cast targets in the button labels (:122-124, :162-163, :206-207).
const char* const kWeapon = "com.shatteredpixel.shatteredpixeldungeon.items.weapon.";
const char* const kArmor = "com.shatteredpixel.shatteredpixeldungeon.items.armor.";
const char* const kItem = "com.shatteredpixel.shatteredpixeldungeon.items.Item";

// Java's blind casts in the label expressions, made diagnosable. The stored
// form for the BODY slot is either a Weapon.Enchantment or an Armor.Glyph; the
// other slots hold Items. -fno-rtti has no hierarchy metadata on Bundlable, so
// the package prefix is the same downcast aid Trinity.cpp's asItem uses.
spd::String formName(spd::Bundlable& form, bool body) {
	const char* const name = form.javaClassName();
	if (body) {
		if (std::strncmp(name, kWeapon, std::strlen(kWeapon)) == 0) {
			return static_cast<items::weapon::Weapon::Enchantment&>(form)
				.name();
		}
		if (std::strncmp(name, kArmor, std::strlen(kArmor)) == 0) {
			return static_cast<items::armor::Armor::Glyph&>(form).name();
		}
	} else {
		items::Item* const item = static_cast<items::Item*>(&form);
		if (item->isInstanceOf(kItem)) {
			return item->name();
		}
	}
	spd::throwJavaException("ClassCastException",
	                        "WndUseTrinity: %s cannot be cast to the form "
	                        "type the label reads",
	                        name);
}

}  // namespace

const messages::MessageClass& WndUseTrinity::wndUseTrinityMessages() {
	// Java walks WndUseTrinity -> WndTitledMessage -> Window -> Object on a
	// miss; none of those declares its own message resource.
	static const messages::MessageClass kClass{kName, nullptr};
	return kClass;
}

// Java (:111-283).
WndUseTrinity::WndUseTrinity(
	actors::hero::abilities::cleric::Trinity& trinity,
	items::armor::ClassArmor& armor)
    : WndTitledMessage(
          spd::Ref<watabou::noosa::Image>(
              spd::makeRef<ui::HeroIcon>(ui::HeroIcon::TRINITY)),
          messages::Messages::titleCase(trinity.name()).str(),
          messages::Messages::get(&wndUseTrinityMessages(), "text").str()) {
	(void)armor;  // only the click bodies read it
	// Java: int top = height;
	int top = height();

	// Java (:118-279): one RedButton per non-null form. The label prefix is
	// real; the trinityItemUseText(cls) suffix and every click body still
	// need Trinity's unported helpers (see the header).
	struct SlotSpec {
		cleric::Trinity::Form form;
		const char* messageKey;
		bool body;
	};
	const SlotSpec slots[] = {
		{cleric::Trinity::Form::BODY, "body", true},
		{cleric::Trinity::Form::MIND, "mind", false},
		{cleric::Trinity::Form::SPIRIT, "spirit", false},
	};

	for (const SlotSpec& spec : slots) {
		const spd::Ref<spd::Bundlable> form = trinity.formAt(spec.form);
		if (form == nullptr) {
			continue;
		}
		const spd::String label =
			messages::Messages::get(&wndUseTrinityMessages(),
			                        spec.messageKey) +
			" " + messages::Messages::titleCase(formName(*form, spec.body));

		const spd::Ref<ui::RedButton> button =
			ui::RedButton::create(label.str(), 6);
		button->setOnClick([]() {
			// TODO(Wave 41 lane D): the click bodies need
			// trinityItemUseText()/trinityChargeUsePerEffect()
			// (Trinity.java:499-560, unported: the item class hierarchy and
			// Weapon.Enchantment.rare), plus the effect application
			// (BodyForm/MindForm/SpiritForm buffs) and the sprite/enchanting
			// tail.
			spd::throwJavaException(
				"UnsupportedOperationException",
				"WndUseTrinity: the form click needs Trinity's unported "
				"charge helpers (Trinity.java:499-560)");
		});
		button->multiline = true;
		button->setSize(static_cast<float>(width()), 100.0f);
		button->setRect(0.0f, static_cast<float>(top) + 2.0f,
		                static_cast<float>(width()), button->reqHeight());
		add(button);
		top = static_cast<int>(button->bottom());
	}

	resize(width(), top);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
