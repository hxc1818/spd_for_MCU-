// SPD-MCU -- port of Trinity$WndItemtypeSelect (SPN v4.0.3), implementation.
// WndItemtypeSelect.h owns the port's scope and its seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemtypeSelect.h"

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemConfirm.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"Trinity$WndItemtypeSelect";

const char* const kHolyTome =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome";

// Java: for (Class<?> cls : Catalog.X.items()) if (Statistics
//       .itemTypesDiscovered.contains(cls)) discoveredClasses.add(cls);
// The category also decides Java's `Weapon.Enchantment.class.isAssignableFrom`
// / `Armor.Glyph.class.isAssignableFrom` branch: Catalog.ENCHANTMENTS holds only
// weapon enchantments and curses, Catalog.GLYPHS only armor glyphs. With no
// RTTI there is no superclass metadata on spd::Class, so the category is the
// same information, carried explicitly.
enum class OptionKind { ITEM, ENCHANTMENT, GLYPH };

struct DiscoveredClass {
	const spd::Class* cls;
	OptionKind kind;
};

void addDiscovered(spd::ArrayList<DiscoveredClass>& out,
                   journal::Catalog::Type category, OptionKind kind) {
	for (const spd::Class* cls : journal::Catalog::items(category)) {
		if (Statistics::itemTypesDiscovered.contains(cls)) {
			out.add(DiscoveredClass{cls, kind});
		}
	}
}

// discoveredClasses.remove(HolyTome.class): remove the first entry named by
// the given class (Java List.remove(Object)).
void removeClass(spd::ArrayList<DiscoveredClass>& list,
                 const spd::Class* cls) {
	for (int i = 0; i < list.size(); ++i) {
		if (list.get(i).cls == cls) {
			list.remove(i);
			return;
		}
	}
}

// Java's anonymous ItemButton (:406-411): its onClick opens WndItemConfirm
// for this window, the item and the spell's tome.
class ItemtypeOptionButton : public ui::ItemButton {
public:
	ItemtypeOptionButton(WndItemtypeSelect& parent,
	                     items::artifacts::HolyTome& tome,
	                     actors::hero::spells::ClericSpell& spell)
	    : parent_(parent), tome_(tome), spell_(spell) {}

protected:
	void onClick() override {
		scenes::GameScene::show(spd::makeRef<WndItemConfirm>(
			&parent_, item(), tome_, spell_));
	}

private:
	WndItemtypeSelect& parent_;
	items::artifacts::HolyTome& tome_;
	actors::hero::spells::ClericSpell& spell_;
};

}  // namespace

// Java (:320-431).
WndItemtypeSelect::WndItemtypeSelect(items::artifacts::HolyTome& tome,
                                    actors::hero::spells::ClericSpell& spell)
    : WndTitledMessage(
          messages::Messages::titleCase(spell.name()).str(),
          messages::Messages::get(itemtypeMessageClass(), "text").str()),
      tome_(&tome),
      options_(buildOptions(spell)) {
	// Java's ItemButton grid (:402-429).
	int top = height() + 2;
	int left = 0;

	for (const spd::Ref<items::Item>& item : options_) {
		const spd::Ref<ItemtypeOptionButton> btn =
			spd::makeRef<ItemtypeOptionButton>(*this, *tome_, spell);
		btn->init();
		btn->item(item);
		btn->slot()->textVisible(false);
		btn->setRect(static_cast<float>(left), static_cast<float>(top), 19.0f,
		             19.0f);
		add(btn);

		left += 20;
		if (left >= width() - 19) {
			top += 20;
			left = 0;
		}
	}

	if (left > 0) {
		top += 20;
	}

	resize(width(), top);
}

// Java (:323-400): filter by the form, keep discovered types, then turn each
// class into a display Item.
spd::ArrayList<spd::Ref<items::Item>> WndItemtypeSelect::buildOptions(
	actors::hero::spells::ClericSpell& spell) {
	namespace spells = actors::hero::spells;

	// start by filtering and sorting
	spd::ArrayList<DiscoveredClass> discoveredClasses;
	if (&spell == &spells::BodyForm::INSTANCE) {
		addDiscovered(discoveredClasses,
		              journal::Catalog::Type::ENCHANTMENTS,
		              OptionKind::ENCHANTMENT);
		addDiscovered(discoveredClasses, journal::Catalog::Type::GLYPHS,
		              OptionKind::GLYPH);
	} else if (&spell == &spells::MindForm::INSTANCE) {
		addDiscovered(discoveredClasses, journal::Catalog::Type::WANDS,
		              OptionKind::ITEM);
		addDiscovered(discoveredClasses,
		              journal::Catalog::Type::THROWN_WEAPONS,
		              OptionKind::ITEM);
		addDiscovered(discoveredClasses,
		              journal::Catalog::Type::TIPPED_DARTS,
		              OptionKind::ITEM);
	} else if (&spell == &spells::SpiritForm::INSTANCE) {
		addDiscovered(discoveredClasses, journal::Catalog::Type::RINGS,
		              OptionKind::ITEM);
		// Java: for (Class<?> cls : Catalog.ARTIFACTS.items()) {
		//           if (discovered) discoveredClasses.add(cls);
		//           discoveredClasses.remove(HolyTome.class); }
		const spd::Class* const holyTome = spd::findClass(kHolyTome);
		for (const spd::Class* cls :
		     journal::Catalog::items(journal::Catalog::Type::ARTIFACTS)) {
			if (Statistics::itemTypesDiscovered.contains(cls)) {
				discoveredClasses.add(
					DiscoveredClass{cls, OptionKind::ITEM});
			}
			// no tome specifically
			removeClass(discoveredClasses, holyTome);
		}
	}

	spd::ArrayList<spd::Ref<items::Item>> options;
	for (const DiscoveredClass& discovered : discoveredClasses) {
		// Java: Reflection.newInstance(cls) -- the registry factory.
		spd::Ref<spd::Bundlable> raw(
			spd::newInstance(discovered.cls->name));
		if (raw == nullptr) {
			// Java's newInstance returned an object for a concrete class; a
			// registry gap is a port bug, reported and skipped exactly like
			// Bundle::get's null factory.
			spd::javaLog(
				"WndItemtypeSelect: no C++ class registered for %s",
				discovered.cls->name);
			continue;
		}
		if (discovered.kind == OptionKind::ENCHANTMENT) {
			// Java: MeleeWeapon w = new WornShortsword() { name() ... };
			// The name() override is a button tooltip (UI) and the image copy
			// comes from the equipped weapon; both are skipped.
			const spd::Ref<items::weapon::melee::WornShortsword> w =
				spd::makeRef<items::weapon::melee::WornShortsword>();
			w->enchant(
				std::static_pointer_cast<items::weapon::Weapon::Enchantment>(
					raw));
			w->cursedKnown = true;
			options.add(w);
		} else if (discovered.kind == OptionKind::GLYPH) {
			const spd::Ref<items::armor::ClothArmor> a =
				spd::makeRef<items::armor::ClothArmor>();
			a->inscribe(
				std::static_pointer_cast<items::armor::Armor::Glyph>(raw));
			a->cursedKnown = true;
			options.add(a);
		} else {
			// Java's blind `(Item) Reflection.newInstance(cls)`; every class in
			// these catalog families is an Item.
			options.add(std::static_pointer_cast<items::Item>(raw));
		}
	}
	return options;
}

const messages::MessageClass* WndItemtypeSelect::itemtypeMessageClass() {
	// Java walks to WndTitledMessage -> Window -> Object on a miss; none of
	// those declares its own message resource, so the chain ends here.
	static const messages::MessageClass kClass{kName, nullptr};
	return &kClass;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
