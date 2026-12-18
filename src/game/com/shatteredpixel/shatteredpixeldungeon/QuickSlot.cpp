// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.QuickSlot
// (SPN v4.0.3). See QuickSlot.h for the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

using spd::game::com::watabou::utils::Random;

namespace {

// Java's `slots[slot]` throws ArrayIndexOutOfBoundsException.
void checkSlot(int32_t slot) {
	if (slot < 0 || slot >= QuickSlot::SIZE) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "QuickSlot slot %d, size %d",
		                        static_cast<int>(slot),
		                        static_cast<int>(QuickSlot::SIZE));
	}
}

// Java: private final String PLACEHOLDERS = "placeholders"; (:121)
const char* const PLACEHOLDERS = "placeholders";
// Java: private final String PLACEMENTS = "placements"; (:122)
const char* const PLACEMENTS = "placements";

}  // namespace

// Java (:45-48). clearItem first, exactly like Java -- including the side
// effect before an out-of-range slot throws.
void QuickSlot::setSlot(int32_t slot, spd::Ref<items::Item> item) {
	clearItem(item);  // we don't want to allow the same item in multiple slots.
	checkSlot(slot);
	slots_[static_cast<size_t>(slot)] = std::move(item);
}

// Java (:50-52).
void QuickSlot::clearSlot(int32_t slot) {
	checkSlot(slot);
	slots_[static_cast<size_t>(slot)] = nullptr;
}

// Java (:54-56): slots = new Item[SIZE].
void QuickSlot::reset() {
	slots_.fill(nullptr);
}

// Java (:58-60).
spd::Ref<items::Item> QuickSlot::getItem(int32_t slot) const {
	checkSlot(slot);
	return slots_[static_cast<size_t>(slot)];
}

// Java (:63-70). Reference identity, like Java's `==`.
int32_t QuickSlot::getSlot(const spd::Ref<items::Item>& item) const {
	for (int32_t i = 0; i < SIZE; ++i) {
		if (getItem(i) == item) {
			return i;
		}
	}
	return -1;
}

// Java (:72-74).
bool QuickSlot::isPlaceholder(int32_t slot) const {
	const spd::Ref<items::Item> item = getItem(slot);
	return item != nullptr && item->quantity() == 0;
}

// Java (:76-78).
bool QuickSlot::isNonePlaceholder(int32_t slot) const {
	const spd::Ref<items::Item> item = getItem(slot);
	return item != nullptr && item->quantity() > 0;
}

// Java (:80-84).
void QuickSlot::clearItem(const spd::Ref<items::Item>& item) {
	if (contains(item)) {
		clearSlot(getSlot(item));
	}
}

// Java (:86-88).
bool QuickSlot::contains(const spd::Ref<items::Item>& item) const {
	return getSlot(item) != -1;
}

// Java (:90-96).
void QuickSlot::replacePlaceholder(const spd::Ref<items::Item>& item) {
	if (item == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "QuickSlot::replacePlaceholder(null)");
	}
	for (int32_t i = 0; i < SIZE; ++i) {
		if (isPlaceholder(i) && item->isSimilar(*getItem(i))) {
			setSlot(i, item);
		}
	}
}

// Java (:98-108). contains(null) is true while a slot is empty (getSlot(null)
// finds the first one), so a null item reaches item.virtual() and NPEs exactly
// like Java; with every slot full Java never enters the branch and neither
// does the port.
void QuickSlot::convertToPlaceholder(const spd::Ref<items::Item>& item) {
	if (contains(item)) {
		if (item == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"QuickSlot::convertToPlaceholder(null): Java NPE'd at "
				"item.virtual()");
		}
		const spd::Ref<items::Item> placeholder = item->virtualItem();
		if (placeholder == nullptr) return;

		for (int32_t i = 0; i < SIZE; ++i) {
			if (getItem(i) == item) setSlot(i, placeholder);
		}
	}
}

// Java (:110-119). Java's Random.element(list) throws on an empty list; the
// port's Random::element(vector) documents nullptr instead.
spd::Ref<items::Item> QuickSlot::randomNonePlaceholder() const {
	std::vector<spd::Ref<items::Item>> result;
	result.reserve(SIZE);
	for (int32_t i = 0; i < SIZE; ++i) {
		if (getItem(i) != nullptr && !isPlaceholder(i)) {
			result.push_back(getItem(i));
		}
	}
	const spd::Ref<items::Item>* const picked = Random::element(result);
	if (picked == nullptr) return nullptr;
	return *picked;
}

// Java (:130-142).
void QuickSlot::storePlaceholders(spd::Bundle& bundle) const {
	std::vector<spd::Bundlable*> placeholders;
	placeholders.reserve(SIZE);
	std::array<bool, SIZE> placements{};

	for (int32_t i = 0; i < SIZE; ++i) {
		if (isPlaceholder(i)) {
			placeholders.push_back(getItem(i).get());
			placements[static_cast<size_t>(i)] = true;
		}
	}
	bundle.putCollection(PLACEHOLDERS, placeholders);
	bundle.putBooleanArray(PLACEMENTS, placements.data(), placements.size());
}

// Java (:144-157). The collection restores fresh Items (the Bundle registry
// constructs them), exactly as Java's Reflection does on load, so the slot
// references are rebuilt rather than shared with the old objects.
void QuickSlot::restorePlaceholders(spd::Bundle& bundle) {
	const std::vector<spd::Bundlable*> placeholders =
		bundle.getCollection(PLACEHOLDERS);
	const std::vector<bool> placements = bundle.getBooleanArray(PLACEMENTS);

	size_t i = 0;
	for (spd::Bundlable* const item : placeholders) {
		while (i < placements.size() && !placements[i]) {
			++i;
		}
		if (i >= placements.size()) {
			// Java would run off the end of `placements`.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"QuickSlot::restorePlaceholders: placements has %u entries "
				"but a saved placeholder still needs a slot",
				static_cast<unsigned>(placements.size()));
		}
		// Java's blind `(Item) item` cast. The only writer is
		// storePlaceholders(), which only puts Items, so a mismatch means a
		// corrupt save, not a value this code can recover.
		setSlot(static_cast<int32_t>(i),
		        spd::Ref<items::Item>(static_cast<items::Item*>(item)));
		++i;
	}
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
