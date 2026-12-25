// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Notes
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/journal/
//   Notes.java (696 lines)
//
// PORTED
//   * the record model: the abstract Record (depth + compareTo + the "depth"
//     save key) and its three concrete subclasses LandmarkRecord, KeyRecord
//     and CustomRecord, all Bundlable, plus the Landmark and CustomType enum
//     tables in declaration order;
//   * every container operation: reset, storeInBundle/restoreFromBundle,
//     add/contains/remove for landmarks and keys, keyCount, add/remove for
//     custom records, both findCustomRecord overloads, getRecords(Class) and
//     getRecords(depth), customRecordLimit;
//   * the duplicate-key merge in add(Key) and the Catalog bookkeeping in
//     remove(Key), exactly where Java does them.
//
// REPRESENTATION DECISIONS
//   * Java `Class<?>` is the port's registry entry (spd::Class, see
//     compat/Bundle.h); Class identity is pointer identity.
//   * Java `ArrayList<Record>` is spd::ArrayList<spd::Ref<Record>>: records
//     have identity, so the shared_ptr alias in compat.h is the Java
//     reference.
//   * Java's `records` starts null and reset() creates it. The port keeps a
//     `recordsLoaded` flag and starts empty; touching records before
//     reset()/restore refuses with a NullPointerException, exactly what Java
//     would do, instead of silently pretending the list exists.
//   * Java's LinkedHashMap<String,Integer> page state is untouched here; the
//     record lists use insertion order, which is the project-wide HashMap
//     policy (compat/java_map.h).
//
// LOUD STUBS (UI only, named dependency in the abort message)
//   * Record::icon()/secondIcon(), LandmarkRecord::icon(),
//     CustomRecord::icon()/secondIcon(): they need Icons, ItemSprite,
//     BitmapText and PixelScene.
//
// LandmarkRecord::title()/desc() are PORTED: the text comes from the baked
// message bundles through local MessageClass chains (the exact Java class
// names), and RAT_KING's variable description constructs a RatKing like Java.
//
// SKIPPED (documented, no ported caller)
//   * KeyRecord::icon()/secondIcon() -- same UI reason.
//
// SAVE FORMAT: the JVM binary names of the three record classes are the
// registry keys, and every Bundle key is copied verbatim from the Java
// ("depth", "landmark", "key", "type", "id_number", "item_class", "title",
// "body").
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
namespace keys {
class Key;
}  // namespace keys
}  // namespace items

namespace journal {

class Notes {
public:
	// Java: public static abstract class Record
	//         implements Comparable<Record>, Bundlable (:73).
	class Record : public spd::Bundlable {
	public:
		// Java: public int depth() -- non-final, CustomRecord overrides it.
		virtual int depth() const;

		// Java: protected abstract int order();
		virtual int order() const = 0;
		// Java: public abstract String title()/desc().
		virtual spd::String title() const = 0;
		virtual spd::String desc() const = 0;
		// Java: public abstract boolean equals(Object).
		virtual bool equals(const Record& obj) const = 0;

		// Java: public int compareTo(Record another) -- depth DESCENDING.
		int compareTo(const Record& another) const;

		// -fno-rtti replacement for `instanceof`: whether this record is
		// `javaClassName` or one of its Java subclasses.
		virtual bool isInstanceOf(const char* javaClassName) const;

		void restoreFromBundle(spd::Bundle& bundle) override;
		void storeInBundle(spd::Bundle& bundle) const override;

	protected:
		// Java: protected int depth;
		int32_t depth_ = 0;
	};

	// Java: public enum Landmark (:115-143), declaration order is the save
	// format (LandmarkRecord stores landmark.name() and order() is ordinal).
	enum class Landmark : int32_t {
		CHASM_FLOOR,
		WATER_FLOOR,
		GRASS_FLOOR,
		DARK_FLOOR,
		LARGE_FLOOR,
		TRAPS_FLOOR,
		SECRETS_FLOOR,

		SHOP,
		ALCHEMY,
		GARDEN,
		DISTANT_WELL,
		WELL_OF_HEALTH,
		WELL_OF_AWARENESS,
		SACRIFICIAL_FIRE,
		STATUE,

		LOST_PACK,
		BEACON_LOCATION,

		GHOST,
		RAT_KING,
		WANDMAKER,
		TROLL,
		IMP,

		DEMON_SPAWNER,
	};

	static constexpr int32_t LANDMARK_COUNT = 23;
	static const char* const LANDMARK_NAMES[LANDMARK_COUNT];

	static const char* landmarkName(Landmark l);
	// Java: Landmark.valueOf(name). Unknown names are an
	// IllegalArgumentException in Java, so they abort here too.
	static Landmark landmarkValueOf(const char* name);

	// Java: public static class LandmarkRecord extends Record (:145).
	class LandmarkRecord : public Record {
	public:
		LandmarkRecord() = default;
		LandmarkRecord(Landmark landmark, int depth);

		// Java's `landmark` field. The no-arg constructor leaves it null in
		// Java; the registry immediately calls restoreFromBundle, and until
		// then no method observes it. The port uses CHASM_FLOOR (the first
		// constant) for that window -- see the header note.
		Landmark landmark = Landmark::CHASM_FLOOR;

		int order() const override;
		spd::String title() const override;
		spd::String desc() const override;
		bool equals(const Record& obj) const override;
		bool isInstanceOf(const char* javaClassName) const override;

		void restoreFromBundle(spd::Bundle& bundle) override;
		void storeInBundle(spd::Bundle& bundle) const override;

		const char* javaClassName() const override;
	};

	// Java: public static class KeyRecord extends Record (:296).
	class KeyRecord : public Record {
	public:
		KeyRecord() = default;
		explicit KeyRecord(spd::Ref<items::keys::Key> k);

		// Java: protected Key key;
		spd::Ref<items::keys::Key> key;

		int depth() const override;  // Java overrides depth() -> key.depth
		int order() const override;
		spd::String title() const override;
		spd::String desc() const override;
		bool equals(const Record& obj) const override;
		bool isInstanceOf(const char* javaClassName) const override;

		// Java: public Class<? extends Key> type() -- registry entry.
		const spd::Class* type() const;

		int quantity() const;
		void quantity(int num);

		void restoreFromBundle(spd::Bundle& bundle) override;
		void storeInBundle(spd::Bundle& bundle) const override;

		const char* javaClassName() const override;
	};

	// Java: public enum CustomType (:375-380).
	enum class CustomType : int32_t {
		TEXT,
		DEPTH,
		ITEM_TYPE,
		SPECIFIC_ITEM,
	};
	static constexpr int32_t CUSTOM_TYPE_COUNT = 4;
	static const char* const CUSTOM_TYPE_NAMES[CUSTOM_TYPE_COUNT];

	// Java: public static class CustomRecord extends Record (:382).
	class CustomRecord : public Record {
	public:
		CustomRecord() = default;
		CustomRecord(const spd::String& title, const spd::String& desc);
		CustomRecord(int depth, const spd::String& title,
		             const spd::String& desc);
		CustomRecord(const spd::Class* itemCls, const spd::String& title,
		             const spd::String& desc);
		CustomRecord(items::Item& item, const spd::String& title,
		             const spd::String& desc);

		// Java fields (:384-390). `type` defaults to TEXT instead of Java's
		// null -- only the registry's no-arg constructor can observe that
		// window, exactly like LandmarkRecord's landmark.
		CustomType type = CustomType::TEXT;
		int32_t ID = -1;
		const spd::Class* itemClass = nullptr;

		// Java field `title` (the method title() keeps the Java name, so the
		// field gets the underscore -- the Belongings naming rule).
		spd::String title_;
		spd::String body;

		void assignID();
		int32_t id() const;  // Java: ID() -- field ID is public, see header note

		int depth() const override;
		int order() const override;
		spd::String title() const override;
		spd::String desc() const override;
		bool equals(const Record& obj) const override;
		bool isInstanceOf(const char* javaClassName) const override;

		void editText(const spd::String& title, const spd::String& desc);

		void restoreFromBundle(spd::Bundle& bundle) override;
		void storeInBundle(spd::Bundle& bundle) const override;

		const char* javaClassName() const override;
	};

	// --------------------------------------------------------------- statics
	// Java: public static void reset() (:535-537)
	static void reset();

	// Java: public static void storeInBundle(Bundle) (:544-547)
	static void storeInBundle(spd::Bundle& bundle);
	// Java: public static void restoreFromBundle(Bundle) (:549-555)
	static void restoreFromBundle(spd::Bundle& bundle);

	// Java: add(Landmark) (:557-559) / add(Landmark, int) (:561-569)
	static bool add(Landmark landmark);
	static bool add(Landmark landmark, int depth);
	// Java: contains(Landmark) (:571-573) / contains(Landmark, int) (:575-577)
	static bool contains(Landmark landmark);
	static bool contains(Landmark landmark, int depth);
	// Java: remove(Landmark) (:579-581) / remove(Landmark, int) (:583-585)
	static bool remove(Landmark landmark);
	static bool remove(Landmark landmark, int depth);

	// Java: add(Key) (:587-598) / remove(Key) (:600-612) / keyCount(Key)
	// (:614-622). The Key is shared, not copied (Java keeps the reference).
	static bool add(spd::Ref<items::keys::Key> key);
	static bool remove(spd::Ref<items::keys::Key> key);
	static int keyCount(const items::keys::Key& key);

	// Java: add(CustomRecord) (:624-632) / remove(CustomRecord) (:634-640)
	static bool add(spd::Ref<CustomRecord> rec);
	static bool remove(const CustomRecord& rec);

	// Java: public static <T extends Record> ArrayList<T>
	// getRecords(Class<T> recordType) (:642-650). The registry entry stands in
	// for the Class object.
	static spd::ArrayList<spd::Ref<Record>> getRecords(
		const spd::Class* recordType);
	// Java: getRecords(int depth) (:652-663)
	static spd::ArrayList<spd::Ref<Record>> getRecords(int depth);

	// Java: findCustomRecord(int) (:665-672) /
	// findCustomRecord(Class) (:674-683). Null means Java's null.
	static spd::Ref<CustomRecord> findCustomRecord(int id);
	static spd::Ref<CustomRecord> findCustomRecord(
		const spd::Class* itemClass);

	// Java: public static int customRecordLimit() (:685-687)
	static int customRecordLimit();

	// True once reset() or restoreFromBundle() has initialized `records`.
	static bool isLoaded() { return recordsLoaded; }

private:
	// Java: private static ArrayList<Record> records; (:533) plus the port's
	// null-ness flag (see the header note).
	static bool recordsLoaded;
	static spd::ArrayList<spd::Ref<Record>> records;

	// Java: protected static int nextCustomID = 0; (:542)
	static int nextCustomID;

	// Java would throw a NullPointerException on a null `records`.
	static spd::ArrayList<spd::Ref<Record>>& loadedRecords();

	// Java ArrayList.indexOf/remove use equals(); spd::ArrayList compares
	// Ref pointers, so the Java-equality walk is explicit.
	static int indexOf(const Record& rec);

	// Java Collections.sort(records, comparator) -- stable, by order().
	static void sortRecords(spd::ArrayList<spd::Ref<Record>>& list);
};

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
