// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc
// (SPN v4.0.3), implementation. KindofMisc.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"

#include <array>
#include <cstring>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc";
const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kArtifactName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";

// Java: miscs[i] == null ? "---" : Messages.titleCase(miscs[i].title()).
std::vector<std::string> swapOptions(
	const std::array<spd::Ref<KindofMisc>, 3>& miscs) {
	std::vector<std::string> options;
	options.reserve(3);
	for (const spd::Ref<KindofMisc>& misc : miscs) {
		options.push_back(
			misc == nullptr
				? std::string("---")
				: messages::Messages::titleCase(misc->title()).str());
	}
	return options;
}

std::string swapTitle() {
	return messages::Messages::get(KindofMisc::staticMessageClass(),
	                               "unequip_title")
		.str();
}

std::string swapMessage() {
	return messages::Messages::get(KindofMisc::staticMessageClass(),
	                               "unequip_message")
		.str();
}

}  // namespace

KindofMisc::KindofMisc() = default;

// Java (:40-170).
bool KindofMisc::doEquip(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindofMisc::doEquip: hero is null (Java NPE'd at "
			"hero.belongings, KindofMisc.java:44)");
	}

	bool equipFull = false;
	if (isInstanceOf(kArtifactName) &&
	    hero->belongings.artifact_ != nullptr &&
	    hero->belongings.misc_ != nullptr) {
		// Java (:44-54): re-arrange a ring out of the misc slot, or swap.
		if (hero->belongings.misc_->isInstanceOf(kRingName) &&
		    hero->belongings.ring_ == nullptr) {
			hero->belongings.ring_ = std::static_pointer_cast<rings::Ring>(
				hero->belongings.misc_);
			hero->belongings.misc_ = nullptr;
		} else {
			equipFull = true;
		}
	} else if (isInstanceOf(kRingName) &&
	           hero->belongings.misc_ != nullptr &&
	           hero->belongings.ring_ != nullptr) {
		// Java (:55-66): re-arrange an artifact out of misc, or swap.
		if (hero->belongings.misc_->isInstanceOf(kArtifactName) &&
		    hero->belongings.artifact_ == nullptr) {
			hero->belongings.artifact_ =
				std::static_pointer_cast<artifacts::Artifact>(
					hero->belongings.misc_);
			hero->belongings.misc_ = nullptr;
		} else {
			equipFull = true;
		}
	}

	if (equipFull) {
		// Java (:68-133): the three-slot swap window. Java builds it as an
		// anonymous WndOptions subclass; the named SwapWindow (KindofMisc.h)
		// is the port's spelling, and GameScene::show drops it when no scene
		// is active (headless), exactly like Java's GameScene.show.
		const spd::Ref<KindofMisc> self =
			std::static_pointer_cast<KindofMisc>(selfRef());
		const std::array<spd::Ref<KindofMisc>, 3> miscs = {
			hero->belongings.artifact_, hero->belongings.misc_,
			hero->belongings.ring_};
		scenes::GameScene::show(spd::makeRef<SwapWindow>(self, hero, miscs));

		// Java (:133): the window owns the rest of the flow.
		return false;
	}

	// Java (:137-144): Holy Intuition. 15/25% chance.
	if (hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    hero->hasTalent(actors::hero::Talent::HOLY_INTUITION) &&
	    cursed && !cursedKnown &&
	    com::watabou::utils::Random::Int(20) <
	        1 + 2 * hero->pointsInTalent(
	                actors::hero::Talent::HOLY_INTUITION)) {
		cursedKnown = true;
		utils::GLog::p(
			messages::Messages::get(messageClass(), "curse_detected"));
		return false;
	}

	// Java (:146-152): slot assignment.
	const spd::Ref<KindofMisc> self =
		std::static_pointer_cast<KindofMisc>(selfRef());
	if (isInstanceOf(kArtifactName)) {
		if (hero->belongings.artifact_ == nullptr) {
			hero->belongings.artifact_ =
				std::static_pointer_cast<artifacts::Artifact>(self);
		} else {
			hero->belongings.misc_ = self;
		}
	} else if (isInstanceOf(kRingName)) {
		if (hero->belongings.ring_ == nullptr) {
			hero->belongings.ring_ = std::static_pointer_cast<rings::Ring>(self);
		} else {
			hero->belongings.misc_ = self;
		}
	}

	// Java (:154-166).
	detach(&hero->belongings.backpack);
	actors::hero::talent::onItemEquipped(*hero, *this);
	activate(hero);

	cursedKnown = true;
	if (cursed) {
		equipCursed(hero);
		utils::GLog::n(
			messages::Messages::get(messageClass(), "equip_cursed"));
	}

	hero->spendAndNext(timeToEquip(hero));
	return true;
}

// Java (:172-191).
bool KindofMisc::doUnequip(actors::hero::Hero* hero, bool collect,
                          bool single) {
	if (EquipableItem::doUnequip(hero, collect, single)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"KindofMisc::doUnequip: hero is null (Java NPE'd at "
				"hero.belongings, KindofMisc.java:176)");
		}
		if (hero->belongings.artifact_.get() == this) {
			hero->belongings.artifact_ = nullptr;
		} else if (hero->belongings.misc_ != nullptr &&
		           hero->belongings.misc_.get() == this) {
			hero->belongings.misc_ = nullptr;
		} else if (hero->belongings.ring_ != nullptr &&
		           hero->belongings.ring_.get() == this) {
			hero->belongings.ring_ = nullptr;
		}
		return true;
	}
	return false;
}

// Java (:193-198): the lost-inventory filtered accessors, in Java's order.
bool KindofMisc::isEquipped(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		return false;
	}
	return hero->belongings.artifact().get() == this ||
	       hero->belongings.misc().get() == this ||
	       hero->belongings.ring().get() == this;
}

// ---------------------------------------------------------------------------
// KindofMisc::SwapWindow (Java :68-133, the anonymous WndOptions)
// ---------------------------------------------------------------------------

KindofMisc::SwapWindow::SwapWindow(
	const spd::Ref<KindofMisc>& item, actors::hero::Hero* hero,
	const std::array<spd::Ref<KindofMisc>, 3>& miscs)
	: WndOptions(spd::makeRef<sprites::ItemSprite>(item.get()), swapTitle(),
	             swapMessage(), swapOptions(miscs)),
	  item_(item),
	  hero_(hero),
	  miscs_(miscs),
	  enabled_(),
	  message_(swapMessage()),
	  options_(swapOptions(miscs)) {
	if (hero_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindofMisc$SwapWindow: hero is null (Java NPE'd at "
			"hero.belongings, KindofMisc.java:45)");
	}

	// Java (:75-85), computed here for the headless test (see KindofMisc.h):
	// enabled[i] = miscs[i] != null;
	enabled_ = {miscs_[0] != nullptr, miscs_[1] != nullptr,
	            miscs_[2] != nullptr};

	// Java: force swapping with the same type of item if 2x of that type is
	// already present.
	if (item_->isInstanceOf(kRingName) &&
	    miscs_[1] != nullptr && miscs_[1]->isInstanceOf(kRingName)) {
		enabled_[0] = false;  // disable artifact
	} else if (item_->isInstanceOf(kArtifactName) &&
	           miscs_[1] != nullptr &&
	           miscs_[1]->isInstanceOf(kArtifactName)) {
		enabled_[2] = false;  // disable ring
	}

	// Java's WndOptions constructor dispatches to this class's enabled(), but
	// C++ cannot dispatch to a subclass from a base constructor, so the base
	// laid the buttons out with WndOptions::enabled (always true). Rebuild the
	// body now that the dynamic type is complete (WndOptions.h's note).
	clearBody();
	layoutBody(bodyPos_, message_, options_);
}

// Java (:96-125).
void KindofMisc::SwapWindow::onSelect(int index) {
	if (index < 0 || index >= 3) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"KindofMisc$SwapWindow::onSelect: index %d (KindofMisc.java:98)",
			index);
	}
	// Java: KindofMisc equipped = miscs[index]; A disabled row cannot be
	// clicked in the UI; a direct call with a null entry is Java's NPE.
	const spd::Ref<KindofMisc> equipped = miscs_[static_cast<size_t>(index)];
	if (equipped == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindofMisc$SwapWindow::onSelect: miscs[%d] is null "
			"(KindofMisc.java:98)",
			index);
	}
	if (hero_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindofMisc$SwapWindow::onSelect: hero is null "
			"(KindofMisc.java:105)");
	}
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KindofMisc$SwapWindow::onSelect: Dungeon.hero is null "
			"(KindofMisc.java:104)");
	}

	// Java: int slot = Dungeon.quickslot.getSlot(KindofMisc.this);
	const spd::Ref<Item> self = item_;
	const int slot = Dungeon::quickslot.getSlot(self);
	// Java: slotOfUnequipped = -1;
	EquipableItem::slotOfUnequipped = -1;
	// Java: Dungeon.hero.belongings.backpack.items.remove(KindofMisc.this);
	// (direct removal: the item must leave the inventory to make room for the
	// unequipped one, without triggering the detach logic).
	Dungeon::hero->belongings.backpack.items.remove(self);
	if (equipped->doUnequip(hero_, true, false)) {
		// Java: swap out equip in misc slot if needed.
		if (index == 0 && item_->isInstanceOf(kRingName)) {
			// Java casts misc to Artifact: enabled[0] is only true when
			// misc is not a Ring, so it is the artifact.
			hero_->belongings.artifact_ =
				std::static_pointer_cast<artifacts::Artifact>(
					hero_->belongings.misc_);
			hero_->belongings.misc_ = nullptr;
		} else if (index == 2 && item_->isInstanceOf(kArtifactName)) {
			// Java casts misc to Ring: enabled[2] is only true when misc is
			// not an Artifact, so it is the ring.
			hero_->belongings.ring_ =
				std::static_pointer_cast<rings::Ring>(
					hero_->belongings.misc_);
			hero_->belongings.misc_ = nullptr;
		}
		Dungeon::hero->belongings.backpack.items.add(self);
		// Virtual in both languages: an Artifact re-enters Artifact::doEquip.
		item_->doEquip(hero_);
	} else {
		Dungeon::hero->belongings.backpack.items.add(self);
	}
	if (slot != -1) {
		Dungeon::quickslot.setSlot(slot, self);
	} else if (EquipableItem::slotOfUnequipped != -1 &&
	           !item_->defaultAction().empty()) {
		Dungeon::quickslot.setSlot(EquipableItem::slotOfUnequipped, self);
	}
	Item::updateQuickslot();
}

// Java (:127-131).
bool KindofMisc::SwapWindow::enabled(int index) {
	if (index < 0 || index >= 3) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"KindofMisc$SwapWindow::enabled: index %d (KindofMisc.java:129)",
			index);
	}
	return enabled_[static_cast<size_t>(index)];
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* KindofMisc::javaClassName() const {
	return kName;
}

const messages::MessageClass* KindofMisc::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindofMiscClass{
		kName, &kEquipableClass};
	return &kKindofMiscClass;
}

const messages::MessageClass* KindofMisc::messageClass() const {
	return staticMessageClass();
}

bool KindofMisc::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       EquipableItem::isInstanceOf(javaClassName);
}

// Deliberately NOT registered: Java's KindofMisc is abstract and is never
// instantiated or saved. doEquip() is implemented here (including the swap
// window) because Ring and Artifact inherit it; those are the registered
// classes.

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
