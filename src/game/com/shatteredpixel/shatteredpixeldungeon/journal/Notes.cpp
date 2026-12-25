// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Notes
// (SPN v4.0.3). See Notes.h for the scope, the representation decisions and
// the documented stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/RatKing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/Key.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

namespace {

const char* const kRecord =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Record";
const char* const kLandmarkRecord =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$LandmarkRecord";
const char* const kKeyRecord =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$KeyRecord";
const char* const kCustomRecord =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$CustomRecord";

// Java Bundle keys, verbatim.
const char* const DEPTH = "depth";                     // Record :102
const char* const LANDMARK = "landmark";                // LandmarkRecord :281
const char* const KEY = "key";                          // KeyRecord :360
const char* const TYPE = "type";                        // CustomRecord :500
const char* const ID_NUMBER = "id_number";              // CustomRecord :501
const char* const ITEM_CLASS = "item_class";            // CustomRecord :503
const char* const TITLE = "title";                      // CustomRecord :505
const char* const BODY = "body";                        // CustomRecord :506
const char* const RECORDS = "records";                  // Notes :539
const char* const NEXT_CUSTOM_ID = "next_custom_id";    // Notes :540

const char* customTypeName(Notes::CustomType t) {
	return Notes::CUSTOM_TYPE_NAMES[static_cast<int32_t>(t)];
}

// Messages.get(class, key) only needs the binary name: these are the classes
// LandmarkRecord::title()/desc() name in Java, spelled exactly. Every key used
// resolves at the named class, so the superclass links of Java's lookup chain
// are never followed and a null superclass is exact here (MessageClass
// convention, Messages.h).
const messages::MessageClass kLandmarkClass{
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark", nullptr};
const messages::MessageClass kFeelingClass{
	"com.shatteredpixel.shatteredpixeldungeon.levels.Level$Feeling", nullptr};
const messages::MessageClass kLevelClass{
	"com.shatteredpixel.shatteredpixeldungeon.levels.Level", nullptr};
const messages::MessageClass kLostBackpackClass{
	"com.shatteredpixel.shatteredpixeldungeon.items.LostBackpack", nullptr};
const messages::MessageClass kBeaconOfReturningClass{
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.BeaconOfReturning",
	nullptr};
const messages::MessageClass kImpShopkeeperClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.ImpShopkeeper",
	nullptr};
const messages::MessageClass kShopkeeperClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper",
	nullptr};
const messages::MessageClass kFoliageClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Foliage", nullptr};
const messages::MessageClass kHiddenWellClass{
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom$HiddenWell",
	nullptr};
const messages::MessageClass kWaterOfHealthClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfHealth",
	nullptr};
const messages::MessageClass kWaterOfAwarenessClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfAwareness",
	nullptr};
const messages::MessageClass kSacrificialFireClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SacrificialFire",
	nullptr};
const messages::MessageClass kStatueClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue", nullptr};
const messages::MessageClass kGhostClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Ghost", nullptr};
const messages::MessageClass kWandmakerClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Wandmaker",
	nullptr};
const messages::MessageClass kBlacksmithClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Blacksmith",
	nullptr};
const messages::MessageClass kImpClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp", nullptr};
const messages::MessageClass kDemonSpawnerClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DemonSpawner",
	nullptr};

}  // namespace

// ---------------------------------------------------------------------------
// Record (:73-113)
// ---------------------------------------------------------------------------

int Notes::Record::depth() const {
	return depth_;
}

int Notes::Record::compareTo(const Record& another) const {
	return another.depth() - depth();
}

bool Notes::Record::isInstanceOf(const char* javaClassName) const {
	// Record is the common superclass of every record; each concrete class
	// adds its own name before chaining here.
	return javaClassName != nullptr &&
	       std::strcmp(javaClassName, kRecord) == 0;
}

void Notes::Record::restoreFromBundle(spd::Bundle& bundle) {
	depth_ = bundle.getInt(DEPTH);
}

void Notes::Record::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(DEPTH, depth_);
}

// ---------------------------------------------------------------------------
// Landmark (:115-143) -- declaration order is the save format.
// ---------------------------------------------------------------------------

const char* const Notes::LANDMARK_NAMES[LANDMARK_COUNT] = {
	"CHASM_FLOOR", "WATER_FLOOR", "GRASS_FLOOR", "DARK_FLOOR",
	"LARGE_FLOOR", "TRAPS_FLOOR", "SECRETS_FLOOR",

	"SHOP", "ALCHEMY", "GARDEN", "DISTANT_WELL", "WELL_OF_HEALTH",
	"WELL_OF_AWARENESS", "SACRIFICIAL_FIRE", "STATUE",

	"LOST_PACK", "BEACON_LOCATION",

	"GHOST", "RAT_KING", "WANDMAKER", "TROLL", "IMP",

	"DEMON_SPAWNER",
};

const char* Notes::landmarkName(Landmark l) {
	return LANDMARK_NAMES[static_cast<int32_t>(l)];
}

Notes::Landmark Notes::landmarkValueOf(const char* name) {
	if (name != nullptr) {
		static constexpr const char* kPrefix =
		    "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark.";
		const size_t prefixLen = std::strlen(kPrefix);
		const char* lookup =
		    std::strncmp(name, kPrefix, prefixLen) == 0 ? name + prefixLen
		                                                : name;
		for (int32_t i = 0; i < LANDMARK_COUNT; i++) {
			if (std::strcmp(LANDMARK_NAMES[i], lookup) == 0) {
				return static_cast<Landmark>(i);
			}
		}
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "Notes::Landmark.valueOf(%s): no such constant",
	                        name != nullptr ? name : "null");
}

// ---------------------------------------------------------------------------
// LandmarkRecord (:145-294)
// ---------------------------------------------------------------------------

Notes::LandmarkRecord::LandmarkRecord(Landmark landmark, int depth) {
	this->landmark = landmark;
	depth_ = depth;
}

int Notes::LandmarkRecord::order() const {
	return static_cast<int32_t>(landmark);
}

// Java: @Override public String title() (:216-230)
spd::String Notes::LandmarkRecord::title() const {
	using messages::Messages;
	switch (landmark) {
		case Landmark::CHASM_FLOOR:
			return Messages::get(&kFeelingClass, "chasm_title");
		case Landmark::WATER_FLOOR:
			return Messages::get(&kFeelingClass, "water_title");
		case Landmark::GRASS_FLOOR:
			return Messages::get(&kFeelingClass, "grass_title");
		case Landmark::DARK_FLOOR:
			return Messages::get(&kFeelingClass, "dark_title");
		case Landmark::LARGE_FLOOR:
			return Messages::get(&kFeelingClass, "large_title");
		case Landmark::TRAPS_FLOOR:
			return Messages::get(&kFeelingClass, "traps_title");
		case Landmark::SECRETS_FLOOR:
			return Messages::get(&kFeelingClass, "secrets_title");
		case Landmark::LOST_PACK:
			return Messages::get(&kLostBackpackClass, "name");
		case Landmark::BEACON_LOCATION:
			return Messages::get(&kBeaconOfReturningClass, "name");
		default:
			// Java: Messages.get(Landmark.class, landmark.name())
			return Messages::get(&kLandmarkClass,
			                     spd::String(landmarkName(landmark)));
	}
}

// Java: @Override public String desc() (:233-267)
spd::String Notes::LandmarkRecord::desc() const {
	using messages::Messages;
	switch (landmark) {
		case Landmark::CHASM_FLOOR:
			return Messages::get(&kFeelingClass, "chasm_desc");
		case Landmark::WATER_FLOOR:
			return Messages::get(&kFeelingClass, "water_desc");
		case Landmark::GRASS_FLOOR:
			return Messages::get(&kFeelingClass, "grass_desc");
		case Landmark::DARK_FLOOR:
			return Messages::get(&kFeelingClass, "dark_desc");
		case Landmark::LARGE_FLOOR:
			return Messages::get(&kFeelingClass, "large_desc");
		case Landmark::TRAPS_FLOOR:
			return Messages::get(&kFeelingClass, "traps_desc");
		case Landmark::SECRETS_FLOOR:
			return Messages::get(&kFeelingClass, "secrets_desc");
		case Landmark::SHOP:
			if (depth_ == 20) {
				return Messages::get(&kImpShopkeeperClass, "desc");
			}
			return Messages::get(&kShopkeeperClass, "desc");
		case Landmark::ALCHEMY:
			return Messages::get(&kLevelClass, "alchemy_desc");
		case Landmark::GARDEN:
			return Messages::get(&kFoliageClass, "desc");
		case Landmark::DISTANT_WELL:
			return Messages::get(&kHiddenWellClass, "desc");
		case Landmark::WELL_OF_HEALTH:
			return Messages::get(&kWaterOfHealthClass, "desc");
		case Landmark::WELL_OF_AWARENESS:
			return Messages::get(&kWaterOfAwarenessClass, "desc");
		case Landmark::SACRIFICIAL_FIRE:
			return Messages::get(&kSacrificialFireClass, "desc");
		case Landmark::STATUE:
			return Messages::get(&kStatueClass, "desc");
		case Landmark::LOST_PACK:
			return Messages::get(&kLostBackpackClass, "desc");
		case Landmark::BEACON_LOCATION:
			return Messages::get(&kBeaconOfReturningClass, "desc");
		case Landmark::GHOST:
			return Messages::get(&kGhostClass, "desc");
		case Landmark::RAT_KING: {
			// Java: new RatKing().description() -- variable description based
			// on holiday/run state.
			const spd::Ref<actors::mobs::npcs::RatKing> ratKing =
				spd::makeRef<actors::mobs::npcs::RatKing>();
			return ratKing->description();
		}
		case Landmark::WANDMAKER:
			return Messages::get(&kWandmakerClass, "desc");
		case Landmark::TROLL:
			return Messages::get(&kBlacksmithClass, "desc");
		case Landmark::IMP:
			return Messages::get(&kImpClass, "desc");
		case Landmark::DEMON_SPAWNER:
			return Messages::get(&kDemonSpawnerClass, "desc");
		default:
			return "";
	}
}

bool Notes::LandmarkRecord::equals(const Record& obj) const {
	if (!obj.isInstanceOf(kLandmarkRecord)) return false;
	const LandmarkRecord& other = static_cast<const LandmarkRecord&>(obj);
	return landmark == other.landmark && depth() == other.depth();
}

bool Notes::LandmarkRecord::isInstanceOf(const char* javaClassName) const {
	return javaClassName != nullptr &&
	       (std::strcmp(javaClassName, kLandmarkRecord) == 0 ||
	        Record::isInstanceOf(javaClassName));
}

void Notes::LandmarkRecord::restoreFromBundle(spd::Bundle& bundle) {
	Record::restoreFromBundle(bundle);
	landmark = landmarkValueOf(bundle.getString(LANDMARK).c_str());
}

void Notes::LandmarkRecord::storeInBundle(spd::Bundle& bundle) const {
	Record::storeInBundle(bundle);
	bundle.putString(LANDMARK, landmarkName(landmark));
}

const char* Notes::LandmarkRecord::javaClassName() const {
	return kLandmarkRecord;
}

// ---------------------------------------------------------------------------
// KeyRecord (:296-373)
// ---------------------------------------------------------------------------

Notes::KeyRecord::KeyRecord(spd::Ref<items::keys::Key> k) : key(std::move(k)) {
}

int Notes::KeyRecord::depth() const {
	if (key == nullptr) {
		spd::throwJavaException("NullPointerException", "KeyRecord::depth: key");
	}
	return key->depth;
}

int Notes::KeyRecord::order() const {
	if (key == nullptr) {
		spd::throwJavaException("NullPointerException", "KeyRecord::order: key");
	}
	return 1000 + items::Generator::order(*key);
}

spd::String Notes::KeyRecord::title() const {
	if (key == nullptr) {
		spd::throwJavaException("NullPointerException", "KeyRecord::title: key");
	}
	return key->title();
}

spd::String Notes::KeyRecord::desc() const {
	if (key == nullptr) {
		spd::throwJavaException("NullPointerException", "KeyRecord::desc: key");
	}
	return key->desc();
}

bool Notes::KeyRecord::equals(const Record& obj) const {
	if (!obj.isInstanceOf(kKeyRecord)) return false;
	const KeyRecord& other = static_cast<const KeyRecord&>(obj);
	if (key == nullptr || other.key == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "KeyRecord::equals: key");
	}
	return key->isSimilar(*other.key);
}

bool Notes::KeyRecord::isInstanceOf(const char* javaClassName) const {
	return javaClassName != nullptr &&
	       (std::strcmp(javaClassName, kKeyRecord) == 0 ||
	        Record::isInstanceOf(javaClassName));
}

const spd::Class* Notes::KeyRecord::type() const {
	if (key == nullptr) {
		spd::throwJavaException("NullPointerException", "KeyRecord::type: key");
	}
	const spd::Class* cls = spd::findClass(key->javaClassName());
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KeyRecord::type: %s is not in the class registry",
			key->javaClassName());
	}
	return cls;
}

int Notes::KeyRecord::quantity() const {
	if (key == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "KeyRecord::quantity: key");
	}
	return key->quantity();
}

void Notes::KeyRecord::quantity(int num) {
	if (key == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "KeyRecord::quantity: key");
	}
	key->quantity(num);
}

void Notes::KeyRecord::restoreFromBundle(spd::Bundle& bundle) {
	Record::restoreFromBundle(bundle);
	key = spd::Ref<items::keys::Key>(
		static_cast<items::keys::Key*>(bundle.get(KEY)));
}

void Notes::KeyRecord::storeInBundle(spd::Bundle& bundle) const {
	Record::storeInBundle(bundle);
	bundle.putBundlable(KEY, key.get());
}

const char* Notes::KeyRecord::javaClassName() const {
	return kKeyRecord;
}

// ---------------------------------------------------------------------------
// CustomType (:375-380)
// ---------------------------------------------------------------------------

const char* const Notes::CUSTOM_TYPE_NAMES[CUSTOM_TYPE_COUNT] = {
	"TEXT", "DEPTH", "ITEM_TYPE", "SPECIFIC_ITEM",
};

// ---------------------------------------------------------------------------
// CustomRecord (:382-531)
// ---------------------------------------------------------------------------

Notes::CustomRecord::CustomRecord(const spd::String& title,
                                  const spd::String& desc)
	: title_(title), body(desc) {
	type = CustomType::TEXT;
}

Notes::CustomRecord::CustomRecord(int depth, const spd::String& title,
                                  const spd::String& desc)
	: title_(title), body(desc) {
	type = CustomType::DEPTH;
	depth_ = depth;
}

Notes::CustomRecord::CustomRecord(const spd::Class* itemCls,
                                  const spd::String& title,
                                  const spd::String& desc)
	: itemClass(itemCls), title_(title), body(desc) {
	type = CustomType::ITEM_TYPE;
}

Notes::CustomRecord::CustomRecord(items::Item& item, const spd::String& title,
                                  const spd::String& desc)
	: title_(title), body(desc) {
	type = CustomType::SPECIFIC_ITEM;
	itemClass = spd::findClass(item.javaClassName());
	if (itemClass == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CustomRecord(Item): %s is not in the class registry",
			item.javaClassName());
	}
}

void Notes::CustomRecord::assignID() {
	if (ID == -1) {
		ID = Notes::nextCustomID++;
	}
}

int32_t Notes::CustomRecord::id() const {
	return ID;
}

int Notes::CustomRecord::depth() const {
	if (type == CustomType::DEPTH) {
		return depth_;
	}
	return 0;
}

int Notes::CustomRecord::order() const {
	return 2000 + ID;
}

spd::String Notes::CustomRecord::title() const {
	return title_;
}

spd::String Notes::CustomRecord::desc() const {
	return body;
}

bool Notes::CustomRecord::equals(const Record& obj) const {
	if (!obj.isInstanceOf(kCustomRecord)) return false;
	return static_cast<const CustomRecord&>(obj).ID == ID;
}

bool Notes::CustomRecord::isInstanceOf(const char* javaClassName) const {
	return javaClassName != nullptr &&
	       (std::strcmp(javaClassName, kCustomRecord) == 0 ||
	        Record::isInstanceOf(javaClassName));
}

void Notes::CustomRecord::editText(const spd::String& title,
                                   const spd::String& desc) {
	title_ = title;
	body = desc;
}

void Notes::CustomRecord::restoreFromBundle(spd::Bundle& bundle) {
	Record::restoreFromBundle(bundle);
	type = static_cast<CustomType>(bundle.getEnum(TYPE, CUSTOM_TYPE_NAMES,
	                                             CUSTOM_TYPE_COUNT));
	ID = bundle.getInt(ID_NUMBER);
	if (bundle.contains(ITEM_CLASS)) {
		itemClass = bundle.getClass(ITEM_CLASS);
	}
	title_ = bundle.getString(TITLE);
	body = bundle.getString(BODY);
}

void Notes::CustomRecord::storeInBundle(spd::Bundle& bundle) const {
	Record::storeInBundle(bundle);
	bundle.putEnum(TYPE, customTypeName(type));
	bundle.putInt(ID_NUMBER, ID);
	if (itemClass != nullptr) bundle.putClass(ITEM_CLASS, itemClass);
	bundle.putString(TITLE, title_.str());
	bundle.putString(BODY, body.str());
}

const char* Notes::CustomRecord::javaClassName() const {
	return kCustomRecord;
}

// ---------------------------------------------------------------------------
// The record list (:533-694)
// ---------------------------------------------------------------------------

bool Notes::recordsLoaded = false;
spd::ArrayList<spd::Ref<Notes::Record>> Notes::records;
int Notes::nextCustomID = 0;

spd::ArrayList<spd::Ref<Notes::Record>>& Notes::loadedRecords() {
	if (!recordsLoaded) {
		spd::throwJavaException(
			"NullPointerException",
			"Notes.records is null: Notes.reset()/restoreFromBundle() has not "
			"run");
	}
	return records;
}

int Notes::indexOf(const Record& rec) {
	const spd::ArrayList<spd::Ref<Record>>& list = loadedRecords();
	for (int i = 0; i < list.size(); i++) {
		if (list.get(i)->equals(rec)) return i;
	}
	return -1;
}

void Notes::sortRecords(spd::ArrayList<spd::Ref<Record>>& list) {
	list.sort([](const spd::Ref<Record>& a, const spd::Ref<Record>& b) {
		return a->order() - b->order();
	});
}

void Notes::reset() {
	records.clear();
	recordsLoaded = true;
}

void Notes::storeInBundle(spd::Bundle& bundle) {
	if (recordsLoaded) {
		std::vector<spd::Bundlable*> collection;
		collection.reserve(static_cast<size_t>(records.size()));
		for (const spd::Ref<Record>& rec : records) {
			collection.push_back(rec.get());
		}
		bundle.putCollection(RECORDS, collection);
	} else {
		// Java: bundle.put(RECORDS, null) removes the key.
		bundle.remove(RECORDS);
	}
	bundle.putInt(NEXT_CUSTOM_ID, nextCustomID);
}

void Notes::restoreFromBundle(spd::Bundle& bundle) {
	records.clear();
	recordsLoaded = true;
	nextCustomID = bundle.getInt(NEXT_CUSTOM_ID);
	for (spd::Bundlable* rec : bundle.getCollection(RECORDS)) {
		records.add(spd::Ref<Record>(static_cast<Record*>(rec)));
	}
}

bool Notes::add(Landmark landmark) {
	return add(landmark, Dungeon::depth);
}

bool Notes::add(Landmark landmark, int depth) {
	spd::Ref<LandmarkRecord> l = spd::makeRef<LandmarkRecord>(landmark, depth);
	if (indexOf(*l) < 0) {
		records.add(l);
		sortRecords(records);
		return true;
	}
	return false;
}

bool Notes::contains(Landmark landmark) {
	return contains(landmark, Dungeon::depth);
}

bool Notes::contains(Landmark landmark, int depth) {
	LandmarkRecord l(landmark, depth);
	return indexOf(l) >= 0;
}

bool Notes::remove(Landmark landmark) {
	return remove(landmark, Dungeon::depth);
}

bool Notes::remove(Landmark landmark, int depth) {
	LandmarkRecord l(landmark, depth);
	const int idx = indexOf(l);
	if (idx < 0) return false;
	records.remove(idx);
	return true;
}

bool Notes::add(spd::Ref<items::keys::Key> key) {
	spd::Ref<KeyRecord> k = spd::makeRef<KeyRecord>(key);
	const int idx = indexOf(*k);
	if (idx < 0) {
		records.add(k);
		sortRecords(records);
		return true;
	}
	k = std::static_pointer_cast<KeyRecord>(records.get(idx));
	k->quantity(k->quantity() + key->quantity());
	return true;
}

bool Notes::remove(spd::Ref<items::keys::Key> key) {
	spd::Ref<KeyRecord> k = spd::makeRef<KeyRecord>(key);
	const int idx = indexOf(*k);
	if (idx >= 0) {
		Catalog::countUses(k->type(), key->quantity());
		k = std::static_pointer_cast<KeyRecord>(records.get(idx));
		k->quantity(k->quantity() - key->quantity());
		if (k->quantity() <= 0) {
			records.remove(idx);
		}
		return true;
	}
	return false;
}

int Notes::keyCount(const items::keys::Key& key) {
	// PORT ADAPTATION: the read-only accessors treat an unloaded record list
	// as empty (see findCustomRecord); only indexOf and the mutators stay
	// loud through loadedRecords().
	if (!recordsLoaded) {
		return 0;
	}
	for (const spd::Ref<Record>& rec : records) {
		if (rec->isInstanceOf(kKeyRecord)) {
			const KeyRecord& k = static_cast<const KeyRecord&>(*rec);
			if (k.key != nullptr && k.key->isSimilar(key)) {
				return k.quantity();
			}
		}
	}
	return 0;
}

bool Notes::add(spd::Ref<CustomRecord> rec) {
	rec->assignID();
	if (indexOf(*rec) < 0) {
		records.add(rec);
		sortRecords(records);
		return true;
	}
	return false;
}

bool Notes::remove(const CustomRecord& rec) {
	const int idx = indexOf(rec);
	if (idx < 0) return false;
	records.remove(idx);
	return true;
}

spd::ArrayList<spd::Ref<Notes::Record>> Notes::getRecords(
	const spd::Class* recordType) {
	if (recordType == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Notes::getRecords(null Class)");
	}
	spd::ArrayList<spd::Ref<Record>> filtered;
	// PORT ADAPTATION: an unloaded record list is empty for readers (see
	// findCustomRecord); indexOf and the mutators stay loud.
	if (!recordsLoaded) {
		return filtered;
	}
	for (const spd::Ref<Record>& rec : records) {
		if (rec->isInstanceOf(recordType->name)) {
			filtered.add(rec);
		}
	}
	return filtered;
}

spd::ArrayList<spd::Ref<Notes::Record>> Notes::getRecords(int depth) {
	spd::ArrayList<spd::Ref<Record>> filtered;
	// PORT ADAPTATION: an unloaded record list is empty for readers (see
	// findCustomRecord); indexOf and the mutators stay loud.
	if (!recordsLoaded) {
		return filtered;
	}
	for (const spd::Ref<Record>& rec : records) {
		if (rec->depth() == depth && !rec->isInstanceOf(kCustomRecord)) {
			filtered.add(rec);
		}
	}
	sortRecords(filtered);
	return filtered;
}

spd::Ref<Notes::CustomRecord> Notes::findCustomRecord(int id) {
	// PORT ADAPTATION: Java's `records` is null until Notes.reset() has run in
	// Dungeon.init, and this lookup is called from Item.info() on paths
	// (menus, tests) where that init has not happened; Java would NPE. The
	// caller only asks whether a custom note exists, so an unloaded list
	// answers "none". Mutating/iterating callers still go through
	// loadedRecords() and keep its loud refusal.
	if (!recordsLoaded) {
		return nullptr;
	}
	for (const spd::Ref<Record>& rec : records) {
		if (rec->isInstanceOf(kCustomRecord) &&
		    static_cast<const CustomRecord&>(*rec).ID == id) {
			return std::static_pointer_cast<CustomRecord>(rec);
		}
	}
	return nullptr;
}

spd::Ref<Notes::CustomRecord> Notes::findCustomRecord(
	const spd::Class* itemClass) {
	// PORT ADAPTATION: see the int overload above -- an unloaded record list
	// means "no custom notes", not a crash, because Item.info() is the caller.
	if (!recordsLoaded) {
		return nullptr;
	}
	for (const spd::Ref<Record>& rec : records) {
		if (rec->isInstanceOf(kCustomRecord)) {
			const CustomRecord& cr = static_cast<const CustomRecord&>(*rec);
			if (cr.type == CustomType::ITEM_TYPE && cr.itemClass == itemClass) {
				return std::static_pointer_cast<CustomRecord>(rec);
			}
		}
	}
	return nullptr;
}

int Notes::customRecordLimit() {
	return 5;
}

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

const bool kRegisteredLandmarkRecord = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$LandmarkRecord",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::Notes::
		LandmarkRecord);

const bool kRegisteredKeyRecord = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$KeyRecord",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::Notes::
		KeyRecord);

const bool kRegisteredCustomRecord = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.journal.Notes$CustomRecord",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::Notes::
		CustomRecord);

}  // namespace
