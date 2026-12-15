// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfDivination (SPN v4.0.3), implementation.
// ScrollOfDivination.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfDivination.h"

#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
// Ring.h declares its nested RingBuff twice (an upstream header defect); keep
// this TU warning-free without touching the unowned header.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wredeclared-class-member"
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfDivination";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";

const ScrollOfDivination::UnknownPools* testPools = nullptr;

// Java: Reflection.newInstance(cls) -- a registry lookup. A null result is
// Java's null, and the next call (identify/setKnown) NPE'd there.
spd::Ref<items::Item> newItemInstance(const char* className, const char* where) {
	spd::Bundlable* const raw = spd::newInstance(className);
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: the class registry cannot build %s (Java: "
			"Reflection.newInstance returned null, then NPE'd)",
			where, className);
	}
	return spd::Ref<items::Item>(static_cast<items::Item*>(raw));
}

}  // namespace

// Port-only seam (see the header).
void ScrollOfDivination::setUnknownPoolsForTest(const UnknownPools* pools) {
	testPools = pools;
}

ScrollOfDivination::ScrollOfDivination() {
	// icon = ItemSpriteSheet.Icons.SCROLL_DIVINATE -- unported asset id.
}

// Java (:49-122).
void ScrollOfDivination::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfDivination::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfDivination.java:51)");
	}
	// detach(curUser.belongings.backpack) -- no Backpack Bag in the port.
	// curUser.sprite.parent.add(new Identification(...)) -- VFX.
	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio.

	if (testPools == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"ScrollOfDivination::doRead() is not implemented yet: "
			"Potion::getUnknown, Scroll::getUnknown and Ring::getUnknown are "
			"unported (ScrollOfDivination.java:57-59); install the test seam "
			"ScrollOfDivination::setUnknownPoolsForTest to exercise the loop");
	}

	// Java's sets: our lists are sets by contract (see the header).
	spd::ArrayList<const char*> potions = testPools->potions;
	spd::ArrayList<const char*> scrolls = testPools->scrolls;
	spd::ArrayList<const char*> rings = testPools->rings;

	int total = potions.size() + scrolls.size() + rings.size();

	spd::ArrayList<spd::Ref<items::Item>> identified;
	int left = 4;

	const std::vector<float> baseProbs = {3.0f, 3.0f, 3.0f};
	std::vector<float> probs = baseProbs;

	while (left > 0 && total > 0) {
		const int pick = spd::game::com::watabou::utils::Random::chances(
			probs.data(), static_cast<int>(probs.size()));
		switch (pick) {
		default:
			probs = baseProbs;
			continue;
		case 0: {
			if (potions.isEmpty()) {
				probs[0] = 0.0f;
				continue;
			}
			probs[0]--;
			const std::vector<const char*> pool = potions.toArray();
			const char* const chosen =
				*spd::game::com::watabou::utils::Random::element(pool);
			const spd::Ref<items::Item> potion =
				newItemInstance(chosen, "ScrollOfDivination::doRead(potion)");
			if (!potion->isInstanceOf(kPotionName)) {
				spd::throwJavaException(
					"ClassCastException",
					"ScrollOfDivination::doRead: %s is not a Potion", chosen);
			}
			// Java's p.identify(): Item's no-arg form, then the virtual
			// Potion::identify(boolean) override.
			potion->Item::identify();
			identified.add(potion);
			potions.remove(chosen);
			break;
		}
		case 1: {
			if (scrolls.isEmpty()) {
				probs[1] = 0.0f;
				continue;
			}
			probs[1]--;
			const std::vector<const char*> pool = scrolls.toArray();
			const char* const chosen =
				*spd::game::com::watabou::utils::Random::element(pool);
			const spd::Ref<items::Item> scroll =
				newItemInstance(chosen, "ScrollOfDivination::doRead(scroll)");
			if (!scroll->isInstanceOf(kScrollName)) {
				spd::throwJavaException(
					"ClassCastException",
					"ScrollOfDivination::doRead: %s is not a Scroll", chosen);
			}
			scroll->Item::identify();
			identified.add(scroll);
			scrolls.remove(chosen);
			break;
		}
		case 2: {
			if (rings.isEmpty()) {
				probs[2] = 0.0f;
				continue;
			}
			probs[2]--;
			const std::vector<const char*> pool = rings.toArray();
			const char* const chosen =
				*spd::game::com::watabou::utils::Random::element(pool);
			const spd::Ref<items::Item> ring =
				newItemInstance(chosen, "ScrollOfDivination::doRead(ring)");
			if (!ring->isInstanceOf(kRingName)) {
				spd::throwJavaException(
					"ClassCastException",
					"ScrollOfDivination::doRead: %s is not a Ring", chosen);
			}
			// Java: Ring r = ...; r.setKnown();
			static_cast<rings::Ring*>(ring.get())->setKnown();
			identified.add(ring);
			rings.remove(chosen);
			break;
		}
		}
		left--;
		total--;
	}

	if (left == 4) {
		// GLog.n(Messages.get(this, "nothing_left")) -- message log.
	} else {
		// GameScene.show(new WndDivination(IDed)) -- UI only; the window
		// just lists the identified items.
	}
	(void)identified;

	// readAnimation() -- Scroll's loud stub; guarded like the sibling scrolls.
	if (curUser->sprite != nullptr) {
		readAnimation();
	}

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfDivination::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfDivination::staticMessageClass() {
	static const messages::MessageClass kScrollOfDivinationClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfDivinationClass;
}

const messages::MessageClass* ScrollOfDivination::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfDivination::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfDivination = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfDivination",
	ScrollOfDivination);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
