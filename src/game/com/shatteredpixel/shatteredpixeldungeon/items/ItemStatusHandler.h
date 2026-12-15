// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// ItemStatusHandler (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   ItemStatusHandler.java (216 lines), the generic holder that gives each
//   member of an item family its random label (a potion colour, a scroll rune)
//   and tracks which family members the hero has already identified:
//
//   * both constructors (:42-75): the random label assignment and the
//     bundle-restoring one;
//   * save()/saveSelectively()/saveClassesSelectively() (:80-110) with Java's
//     exact key format <SimpleName> + "_label" / "_known";
//   * the private restore() (:112-151), including Java's second pass over
//     items that had no saved label;
//   * contains()/image()/label()/isKnown()/know()/known()/unknown()
//     (:153-215).
//
// DIVERGENCE, -fno-rtti: Java keys everything by Class<? extends T>. C++ has
// no Class object here, so the key is the dotted JVM binary class name
// (javaClassName()). Java's Class.getSimpleName() becomes
// itemStatusSimpleName() below -- the segment after the last '.' or '$', so a
// nested class saves under its Java simple name exactly as before.
//
// REPRESENTATION: ItemStatusKey is std::string rather than spd::String
// because compat/java_map.h's HashMap/HashSet hash with std::hash<K>, and
// this tree has no std::hash<spd::String> (Buff.h and Char.h document the same
// gap; Char stores resistance names as an ArrayList for that reason). The
// public methods still speak spd::String; only the container keys are
// std::string. known()/unknown() therefore return HashSet<ItemStatusKey>
// (Java: HashSet<Class>).
//
// NOT BUNDLABLE: Java's handler is not a Bundlable either -- it only writes its
// label/known pairs INTO a parent item's bundle. Nothing is registered.
#pragma once

#include <cstdint>
#include <string>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

// The -fno-rtti stand-in for a Java Class key (see the header note).
using ItemStatusKey = std::string;

// Java's Class.getSimpleName() for a dotted JVM binary name: the segment
// after the last '.' or '$'. "...items.Torch" -> "Torch";
// "...journal.RegionLorePage$Sewers" -> "Sewers". Defined in the .cpp.
spd::String itemStatusSimpleName(const spd::String& className);

// Java: public class ItemStatusHandler<T extends Item> (:35).
template <class T>
class ItemStatusHandler {
public:
	// Java (:42-62). `items` is Class<? extends T>[] -> the dotted names.
	ItemStatusHandler(const spd::ArrayList<spd::String>& items,
	                  const spd::HashMap<ItemStatusKey, int32_t>& labelImages);

	// Java (:64-75).
	ItemStatusHandler(const spd::ArrayList<spd::String>& items,
	                  const spd::HashMap<ItemStatusKey, int32_t>& labelImages,
	                  spd::Bundle& bundle);

	// Java (:80-86).
	void save(spd::Bundle& bundle) const;
	// Java (:88-98).
	void saveSelectively(spd::Bundle& bundle,
	                     const spd::ArrayList<spd::Ref<Item>>& itemsToSave) const;
	// Java (:100-110): Class<? extends Item> -> dotted name.
	void saveClassesSelectively(
		spd::Bundle& bundle, const spd::ArrayList<spd::String>& clsToSave) const;

	// Java (:153-169).
	bool contains(const T& item) const;
	bool contains(const spd::String& itemCls) const;

	// Java (:171-177).
	int32_t image(const T& item) const;
	int32_t image(const spd::String& itemCls) const;

	// Java (:179-185).
	spd::String label(const T& item) const;
	spd::String label(const spd::String& itemCls) const;

	// Java (:187-201).
	bool isKnown(const T& item) const;
	bool isKnown(const spd::String& itemCls) const;
	void know(const T& item);
	void know(const spd::String& itemCls);

	// Java (:203-215).
	spd::HashSet<ItemStatusKey> known() const;
	spd::HashSet<ItemStatusKey> unknown() const;

private:
	// Java (:77-78): private static final String PFX_LABEL = "_label";
	// PFX_KNOWN = "_known"; file-local in the .cpp is not possible inside a
	// template, so they are class constants here.
	static constexpr const char* PFX_LABEL = "_label";
	static constexpr const char* PFX_KNOWN = "_known";

	// Java (:112-151).
	void restore(spd::Bundle& bundle,
	             spd::ArrayList<ItemStatusKey> labelsLeft);

	// Java (:80-86) body for one class, shared by the three save methods.
	void saveOne(spd::Bundle& bundle, const spd::String& itemCls) const;

	// Java fields (:37-40). `known` is renamed known_ because Java also has
	// a known() method (the Item.h underscore rule).
	spd::ArrayList<spd::String> items_;
	spd::HashMap<ItemStatusKey, spd::String> itemLabels_;
	spd::HashMap<ItemStatusKey, int32_t> labelImages_;
	spd::HashSet<ItemStatusKey> known_;
};

// ---------------------------------------------------------------------------
// Template bodies (a template has to live in the header).
// ---------------------------------------------------------------------------

// Java (:42-62).
template <class T>
ItemStatusHandler<T>::ItemStatusHandler(
	const spd::ArrayList<spd::String>& items,
	const spd::HashMap<ItemStatusKey, int32_t>& labelImages)
	: items_(items), labelImages_(labelImages) {
	spd::ArrayList<ItemStatusKey> labelsLeft = labelImages_.keySet();

	for (int i = 0; i < items_.size(); i++) {
		const int32_t index = spd::game::com::watabou::utils::Random::Int(
			static_cast<int32_t>(labelsLeft.size()));
		itemLabels_.put(items_.get(i).str(), labelsLeft.get(index));
		labelsLeft.remove(index);
	}
}

// Java (:64-75).
template <class T>
ItemStatusHandler<T>::ItemStatusHandler(
	const spd::ArrayList<spd::String>& items,
	const spd::HashMap<ItemStatusKey, int32_t>& labelImages,
	spd::Bundle& bundle)
	: items_(items), labelImages_(labelImages) {
	spd::ArrayList<ItemStatusKey> allLabels = labelImages_.keySet();
	restore(bundle, allLabels);
}

// Java (:80-86).
template <class T>
void ItemStatusHandler<T>::save(spd::Bundle& bundle) const {
	for (int i = 0; i < items_.size(); i++) {
		saveOne(bundle, items_.get(i));
	}
}

template <class T>
void ItemStatusHandler<T>::saveOne(spd::Bundle& bundle,
                                   const spd::String& itemCls) const {
	const spd::String itemName = itemStatusSimpleName(itemCls);
	const std::string labelKey = itemName.str() + PFX_LABEL;
	const std::string knownKey = itemName.str() + PFX_KNOWN;
	bundle.putString(labelKey.c_str(), itemLabels_.get(itemCls.str()).c_str());
	bundle.putBool(knownKey.c_str(), known_.contains(itemCls.str()));
}

// Java (:88-98). Java's `items.contains(item.getClass())`: exact class match.
template <class T>
void ItemStatusHandler<T>::saveSelectively(
	spd::Bundle& bundle,
	const spd::ArrayList<spd::Ref<Item>>& itemsToSave) const {
	for (const spd::Ref<Item>& item : itemsToSave) {
		const spd::String cls(item->javaClassName());
		if (items_.contains(cls)) {
			saveOne(bundle, cls);
		}
	}
}

// Java (:100-110).
template <class T>
void ItemStatusHandler<T>::saveClassesSelectively(
	spd::Bundle& bundle,
	const spd::ArrayList<spd::String>& clsToSave) const {
	for (const spd::String& cls : clsToSave) {
		if (items_.contains(cls)) {
			saveOne(bundle, cls);
		}
	}
}

// Java (:112-151).
template <class T>
void ItemStatusHandler<T>::restore(
	spd::Bundle& bundle, spd::ArrayList<ItemStatusKey> labelsLeft) {
	spd::ArrayList<spd::String> unlabelled;

	for (int i = 0; i < items_.size(); i++) {
		const spd::String& item = items_.get(i);
		const spd::String itemName = itemStatusSimpleName(item);
		const std::string labelKey = itemName.str() + PFX_LABEL;

		if (bundle.contains(labelKey.c_str())) {
			const spd::String label(bundle.getString(labelKey.c_str()));
			itemLabels_.put(item.str(), label);
			labelsLeft.remove(label.str());

			if (bundle.getBoolean((itemName.str() + PFX_KNOWN).c_str())) {
				known_.add(item.str());
			}
		} else {
			unlabelled.add(item);
		}
	}

	for (const spd::String& item : unlabelled) {
		const spd::String itemName = itemStatusSimpleName(item);

		const int32_t index = spd::game::com::watabou::utils::Random::Int(
			static_cast<int32_t>(labelsLeft.size()));

		itemLabels_.put(item.str(), labelsLeft.get(index));
		labelsLeft.remove(index);

		const std::string knownKey = itemName.str() + PFX_KNOWN;
		if (bundle.contains(knownKey.c_str()) &&
		    bundle.getBoolean(knownKey.c_str())) {
			known_.add(item.str());
		}
	}
}

// Java (:153-160).
template <class T>
bool ItemStatusHandler<T>::contains(const T& item) const {
	return contains(spd::String(item.javaClassName()));
}

// Java (:162-169).
template <class T>
bool ItemStatusHandler<T>::contains(const spd::String& itemCls) const {
	return items_.contains(itemCls);
}

// Java (:171-173).
template <class T>
int32_t ItemStatusHandler<T>::image(const T& item) const {
	return labelImages_.get(label(item).str());
}

// Java (:175-177).
template <class T>
int32_t ItemStatusHandler<T>::image(const spd::String& itemCls) const {
	return labelImages_.get(label(itemCls).str());
}

// Java (:179-181).
template <class T>
spd::String ItemStatusHandler<T>::label(const T& item) const {
	return label(spd::String(item.javaClassName()));
}

// Java (:183-185).
template <class T>
spd::String ItemStatusHandler<T>::label(const spd::String& itemCls) const {
	return itemLabels_.get(itemCls.str());
}

// Java (:187-189).
template <class T>
bool ItemStatusHandler<T>::isKnown(const T& item) const {
	return known_.contains(item.javaClassName());
}

// Java (:191-193).
template <class T>
bool ItemStatusHandler<T>::isKnown(const spd::String& itemCls) const {
	return known_.contains(itemCls.str());
}

// Java (:195-197).
template <class T>
void ItemStatusHandler<T>::know(const T& item) {
	known_.add(item.javaClassName());
}

// Java (:199-201).
template <class T>
void ItemStatusHandler<T>::know(const spd::String& itemCls) {
	known_.add(itemCls.str());
}

// Java (:203-205).
template <class T>
spd::HashSet<ItemStatusKey> ItemStatusHandler<T>::known() const {
	return known_;
}

// Java (:207-215).
template <class T>
spd::HashSet<ItemStatusKey> ItemStatusHandler<T>::unknown() const {
	spd::HashSet<ItemStatusKey> result;
	for (const spd::String& i : items_) {
		if (!known_.contains(i.str())) {
			result.add(i.str());
		}
	}
	return result;
}

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
