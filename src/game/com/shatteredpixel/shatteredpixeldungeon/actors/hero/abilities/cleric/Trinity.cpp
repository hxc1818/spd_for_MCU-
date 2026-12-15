// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.cleric.Trinity (SPN v4.0.3), implementation. The header owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace cleric {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"Trinity";

// Java's save keys (:287-289).
const char* const BODY = "body_form";
const char* const MIND = "mind_form";
const char* const SPIRIT = "spirit_form";

// The -fno-rtti downcast Thief.cpp establishes: a package-prefix check rejects
// the common corrupt case, then Item's own class contract is asked.
const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";

// Java's blind `(Item) mindForm` cast, made diagnosable.
items::Item* asItem(spd::Bundlable& raw, const char* where) {
	if (std::strncmp(raw.javaClassName(), kItemsPrefix,
	                 std::strlen(kItemsPrefix)) != 0) {
		spd::throwJavaException("ClassCastException",
		                        "%s: %s cannot be cast to Item", where,
		                        raw.javaClassName());
	}
	items::Item* const item = static_cast<items::Item*>(&raw);
	if (!item->isInstanceOf(kItemName)) {
		spd::throwJavaException("ClassCastException",
		                        "%s: %s cannot be cast to Item", where,
		                        raw.javaClassName());
	}
	return item;
}

}  // namespace

// Java's instance initializer (:82-84).
Trinity::Trinity() {
	baseChargeUse = 25.0f;
}

// Java (:90-99). The no-imbue branch is a GLog message (GLog unported,
// skipped); the other branch is the unported window.
void Trinity::activate(items::armor::ClassArmor& armor, Hero& hero,
                       int32_t target) {
	(void)armor;
	(void)hero;
	(void)target;

	if (bodyForm == nullptr && mindForm == nullptr && spiritForm == nullptr) {
		// Java: GLog.w(Messages.get(this, "no_imbue")); -- message-only
		// branch, control flow kept (Mageroyal precedent).
	} else {
		// Java: GameScene.show(new WndUseTrinity(armor)); -- the nested
		// window class and GameScene's window stack are unported UI.
		items::unportedMethod(
			"Trinity::activate",
			"WndUseTrinity and GameScene::show (Trinity.java:96)");
	}
}

// Java (:101-107): the mind form's own targeting position, else the base's.
int32_t Trinity::targetedPos(Char& user, int32_t dst) {
	if (mindForm != nullptr) {
		Hero* const userHero = user.asHero();
		if (userHero == nullptr) {
			// Java: (Hero) user -- ClassCastException for a non-hero.
			spd::throwJavaException(
				"ClassCastException",
				"Trinity::targetedPos(): %s cannot be cast to Hero",
				user.javaClassName());
		}
		items::Item* const item = asItem(*mindForm, "Trinity::targetedPos");
		// Java: ((Item)mindForm).targetingPos((Hero)user, dst) -- a loud stub
		// in this build (Item.cpp).
		return item->targetingPos(userHero, dst);
	}
	return ArmorAbility::targetedPos(user, dst);
}

// Java (:312-315), declaration order.
std::vector<Talent> Trinity::talents() {
	return {Talent::BODY_FORM, Talent::MIND_FORM, Talent::SPIRIT_FORM,
	        Talent::HEROIC_ENERGY};
}

// Java (:291-305), Java's exact conditionals.
void Trinity::storeInBundle(spd::Bundle& bundle) const {
	ArmorAbility::storeInBundle(bundle);
	if (bodyForm != nullptr) {
		bundle.putBundlable(BODY, bodyForm.get());
	}
	if (mindForm != nullptr) {
		bundle.putBundlable(MIND, mindForm.get());
	}
	if (spiritForm != nullptr) {
		bundle.putBundlable(SPIRIT, spiritForm.get());
	}
}

void Trinity::restoreFromBundle(spd::Bundle& bundle) {
	ArmorAbility::restoreFromBundle(bundle);
	if (bundle.contains(BODY)) {
		spd::Bundlable* const raw = bundle.get(BODY);
		bodyForm = raw != nullptr ? spd::Ref<spd::Bundlable>(raw) : nullptr;
	}
	if (bundle.contains(MIND)) {
		spd::Bundlable* const raw = bundle.get(MIND);
		mindForm = raw != nullptr ? spd::Ref<spd::Bundlable>(raw) : nullptr;
	}
	if (bundle.contains(SPIRIT)) {
		spd::Bundlable* const raw = bundle.get(SPIRIT);
		spiritForm = raw != nullptr ? spd::Ref<spd::Bundlable>(raw) : nullptr;
	}
}

const messages::MessageClass* Trinity::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

// Java's getClass().getName() for this concrete ability.
const char* Trinity::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// Registry: the ability under its JVM binary name.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredTrinity = SPD_REGISTER_CLASS(kName, Trinity);

}  // namespace

}  // namespace cleric
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
