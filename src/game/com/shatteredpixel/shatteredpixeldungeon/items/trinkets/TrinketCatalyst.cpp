// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// TrinketCatalyst (SPN v4.0.3), implementation. TrinketCatalyst.h owns the
// port's scope and its seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrinketCatalyst.h"

#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst";
const char* const kRandomTrinketName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst$"
	"RandomTrinket";

// Java (:91): private static final String ROLLED_TRINKETS.
const char* const ROLLED_TRINKETS = "rolled_trinkets";

}  // namespace

TrinketCatalyst::TrinketCatalyst() {
	image_ = sprites::ItemSpriteSheet::TRINKET_CATA;
	unique = true;
}

// Java (:63-66).
bool TrinketCatalyst::isIdentified() {
	return true;
}

// Java (:68-71).
bool TrinketCatalyst::isUpgradable() {
	return false;
}

// Java (:73-83). The Document page-read check and its flash are the seam.
bool TrinketCatalyst::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (Item::doPickUp(hero, pos)) {
		// Java:
		//   if (!Document.ADVENTURERS_GUIDE.isPageRead(
		//           Document.GUIDE_ALCHEMY)) {
		//       GameScene.flashForDocument(Document.ADVENTURERS_GUIDE,
		//                                  Document.GUIDE_ALCHEMY);
		//   }
		// SEAM: Document is not ported and GameScene has no
		// flashForDocument() yet.
		return true;
	}
	return false;
}

// Java (:87-89).
bool TrinketCatalyst::hasRolledTrinkets() {
	return !rolledTrinkets.isEmpty();
}

// Java (:93-99).
void TrinketCatalyst::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	if (!rolledTrinkets.isEmpty()) {
		std::vector<spd::Bundlable*> raw;
		raw.reserve(static_cast<size_t>(rolledTrinkets.size()));
		for (int i = 0; i < rolledTrinkets.size(); i++) {
			raw.push_back(rolledTrinkets.get(i).get());
		}
		bundle.putCollection(ROLLED_TRINKETS, raw);
	}
}

// Java (:101-108).
void TrinketCatalyst::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	rolledTrinkets.clear();
	if (bundle.contains(ROLLED_TRINKETS)) {
		for (spd::Bundlable* const entry :
		     bundle.getCollection(ROLLED_TRINKETS)) {
			rolledTrinkets.add(spd::Ref<Trinket>(
				static_cast<Trinket*>(entry)));
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TrinketCatalyst::javaClassName() const {
	return kName;
}

const messages::MessageClass* TrinketCatalyst::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Item::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* TrinketCatalyst::messageClass() const {
	return staticMessageClass();
}

bool TrinketCatalyst::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// RandomTrinket (Java :146-152).
// ---------------------------------------------------------------------------

TrinketCatalyst::RandomTrinket::RandomTrinket() {
	image_ = sprites::ItemSpriteSheet::SOMETHING;
}

const char* TrinketCatalyst::RandomTrinket::javaClassName() const {
	return kRandomTrinketName;
}

const messages::MessageClass*
TrinketCatalyst::RandomTrinket::staticMessageClass() {
	static const messages::MessageClass kChain{
		kRandomTrinketName, Item::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass*
TrinketCatalyst::RandomTrinket::messageClass() const {
	return staticMessageClass();
}

bool TrinketCatalyst::RandomTrinket::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kRandomTrinketName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"TrinketCatalyst",
	TrinketCatalyst);

const bool kRandomTrinketRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"TrinketCatalyst$RandomTrinket",
	TrinketCatalyst::RandomTrinket);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
