// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// VaultBeacon (SPN v4.0.3). See VaultBeacon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/VaultBeacon.h"

#include <cstring>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.VaultBeacon";

// Java's getClass() as Catalog sees it: Catalog only reads Class.getName().
const spd::Class kVaultBeaconClass{kName, nullptr};

}  // namespace

// Java (:36-40). image is an unported asset id.
VaultBeacon::VaultBeacon() {
	image_ = sprites::ItemSpriteSheet::RETURN_BEACON;
	stackable = true;
	unique = true;
}

// Java (:42-49).
void VaultBeacon::onCast(actors::hero::Hero& hero) {
	if (items::scrolls::ScrollOfTeleportation::teleportToLocation(
		    hero, Dungeon::level->entrance())) {
		hero.spendAndNext(1.0f);
		journal::Catalog::countUse(&kVaultBeaconClass);
		detach(&hero.belongings.backpack);
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* VaultBeacon::javaClassName() const {
	return kName;
}

const messages::MessageClass* VaultBeacon::staticMessageClass() {
	static const messages::MessageClass kVaultBeaconMessageClass{
		kName, spells::Spell::staticMessageClass()};
	return &kVaultBeaconMessageClass;
}

const messages::MessageClass* VaultBeacon::messageClass() const {
	return staticMessageClass();
}

bool VaultBeacon::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       spells::Spell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.VaultBeacon",
	VaultBeacon);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
