// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// RegionLorePage (SPN v4.0.3), implementation. RegionLorePage.h owns the
// scope; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/RegionLorePage.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace journal {

namespace {

const char* const kSewers =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"Sewers";
const char* const kPrison =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"Prison";
const char* const kCaves =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"Caves";
const char* const kCity =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"City";
const char* const kHalls =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"Halls";

}  // namespace

// Java (:29-37).
spd::Ref<DocumentPage> RegionLorePage::pageForDoc(Document::Type doc) {
	switch (doc) {
		case Document::Type::PRISON_WARDEN:
			return spd::makeRef<Prison>();
		case Document::Type::CAVES_EXPLORER:
			return spd::makeRef<Caves>();
		case Document::Type::CITY_WARLOCK:
			return spd::makeRef<City>();
		case Document::Type::HALLS_KING:
			return spd::makeRef<Halls>();
		case Document::Type::SEWERS_GUARD:
		default:
			return spd::makeRef<Sewers>();
	}
}

// ---------------------------------------------------------------------------
// RegionLorePage$Sewers (Java :39-48).
// ---------------------------------------------------------------------------

// image = ItemSpriteSheet.SEWER_PAGE -- an unported asset id (see header).
RegionLorePage::Sewers::Sewers() {
	image_ = sprites::ItemSpriteSheet::SEWER_PAGE;
}

// Java (:44-47): return Document.SEWERS_GUARD;
DocumentPage::Document::Type RegionLorePage::Sewers::document() const {
	return Document::SEWERS_GUARD;
}

const char* RegionLorePage::Sewers::javaClassName() const {
	return kSewers;
}

const messages::MessageClass* RegionLorePage::Sewers::staticMessageClass() {
	static const messages::MessageClass kSewersClass{
		kSewers, DocumentPage::staticMessageClass()};
	return &kSewersClass;
}

const messages::MessageClass* RegionLorePage::Sewers::messageClass() const {
	return staticMessageClass();
}

bool RegionLorePage::Sewers::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSewers) == 0 ||
	       DocumentPage::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// RegionLorePage$Prison (Java :50-59).
// ---------------------------------------------------------------------------

// image = ItemSpriteSheet.PRISON_PAGE -- an unported asset id (see header).
RegionLorePage::Prison::Prison() {
	image_ = sprites::ItemSpriteSheet::PRISON_PAGE;
}

// Java (:55-58): return Document.PRISON_WARDEN;
DocumentPage::Document::Type RegionLorePage::Prison::document() const {
	return Document::PRISON_WARDEN;
}

const char* RegionLorePage::Prison::javaClassName() const {
	return kPrison;
}

const messages::MessageClass* RegionLorePage::Prison::staticMessageClass() {
	static const messages::MessageClass kPrisonClass{
		kPrison, DocumentPage::staticMessageClass()};
	return &kPrisonClass;
}

const messages::MessageClass* RegionLorePage::Prison::messageClass() const {
	return staticMessageClass();
}

bool RegionLorePage::Prison::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPrison) == 0 ||
	       DocumentPage::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// RegionLorePage$Caves (Java :61-70).
// ---------------------------------------------------------------------------

// image = ItemSpriteSheet.CAVES_PAGE -- an unported asset id (see header).
RegionLorePage::Caves::Caves() {
	image_ = sprites::ItemSpriteSheet::CAVES_PAGE;
}

// Java (:66-69): return Document.CAVES_EXPLORER;
DocumentPage::Document::Type RegionLorePage::Caves::document() const {
	return Document::CAVES_EXPLORER;
}

const char* RegionLorePage::Caves::javaClassName() const {
	return kCaves;
}

const messages::MessageClass* RegionLorePage::Caves::staticMessageClass() {
	static const messages::MessageClass kCavesClass{
		kCaves, DocumentPage::staticMessageClass()};
	return &kCavesClass;
}

const messages::MessageClass* RegionLorePage::Caves::messageClass() const {
	return staticMessageClass();
}

bool RegionLorePage::Caves::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kCaves) == 0 ||
	       DocumentPage::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// RegionLorePage$City (Java :72-81).
// ---------------------------------------------------------------------------

// image = ItemSpriteSheet.CITY_PAGE -- an unported asset id (see header).
RegionLorePage::City::City() {
	image_ = sprites::ItemSpriteSheet::CITY_PAGE;
}

// Java (:77-80): return Document.CITY_WARLOCK;
DocumentPage::Document::Type RegionLorePage::City::document() const {
	return Document::CITY_WARLOCK;
}

const char* RegionLorePage::City::javaClassName() const {
	return kCity;
}

const messages::MessageClass* RegionLorePage::City::staticMessageClass() {
	static const messages::MessageClass kCityClass{
		kCity, DocumentPage::staticMessageClass()};
	return &kCityClass;
}

const messages::MessageClass* RegionLorePage::City::messageClass() const {
	return staticMessageClass();
}

bool RegionLorePage::City::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kCity) == 0 ||
	       DocumentPage::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// RegionLorePage$Halls (Java :83-92).
// ---------------------------------------------------------------------------

// image = ItemSpriteSheet.HALLS_PAGE -- an unported asset id (see header).
RegionLorePage::Halls::Halls() {
	image_ = sprites::ItemSpriteSheet::HALLS_PAGE;
}

// Java (:88-91): return Document.HALLS_KING;
DocumentPage::Document::Type RegionLorePage::Halls::document() const {
	return Document::HALLS_KING;
}

const char* RegionLorePage::Halls::javaClassName() const {
	return kHalls;
}

const messages::MessageClass* RegionLorePage::Halls::staticMessageClass() {
	static const messages::MessageClass kHallsClass{
		kHalls, DocumentPage::staticMessageClass()};
	return &kHallsClass;
}

const messages::MessageClass* RegionLorePage::Halls::messageClass() const {
	return staticMessageClass();
}

bool RegionLorePage::Halls::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kHalls) == 0 ||
	       DocumentPage::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). RegionLorePage itself is
// not a Bundlable, so only the five nested pages register.
namespace {

const bool kRegisteredSewers = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"Sewers",
	RegionLorePage::Sewers);

const bool kRegisteredPrison = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"Prison",
	RegionLorePage::Prison);

const bool kRegisteredCaves = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"Caves",
	RegionLorePage::Caves);

const bool kRegisteredCity = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"City",
	RegionLorePage::City);

const bool kRegisteredHalls = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.RegionLorePage$"
	"Halls",
	RegionLorePage::Halls);

}  // namespace

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
