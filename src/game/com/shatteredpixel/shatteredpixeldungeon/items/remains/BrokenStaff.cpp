// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// BrokenStaff (SPN v4.0.3), implementation. BrokenStaff.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/BrokenStaff.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.BrokenStaff";
const char* const kWandCharger =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";

}  // namespace

// Java's instance initialiser (:32-34): image = ItemSpriteSheet.BROKEN_STAFF,
// an unported asset id (see the header).
BrokenStaff::BrokenStaff() {
	image_ = sprites::ItemSpriteSheet::BROKEN_STAFF;
}

// Java (:36-41).
void BrokenStaff::doEffect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BrokenStaff::doEffect: hero is null (Java NPE'd at "
			"hero.belongings, BrokenStaff.java:38)");
	}

	// Java: hero.belongings.charge(1f); -- Belongings' Java body only calls
	// gainCharge() on every attached Wand.Charger.
	for (const spd::Ref<actors::buffs::Buff>& buff :
	     hero->buffs(kWandCharger)) {
		static_cast<wands::Wand::Charger&>(*buff).gainCharge(1.0f);
	}
	// Java: ScrollOfRecharging.charge(hero);
	scrolls::ScrollOfRecharging::charge(*hero);
	// Java: Sample.INSTANCE.play(Assets.Sounds.CHARGEUP);
	watabou::noosa::Sample::instance().play(Assets::Sounds::CHARGEUP);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* BrokenStaff::javaClassName() const {
	return kName;
}

const messages::MessageClass* BrokenStaff::staticMessageClass() {
	static const messages::MessageClass kBrokenStaffClass{
		kName, RemainsItem::staticMessageClass()};
	return &kBrokenStaffClass;
}

const messages::MessageClass* BrokenStaff::messageClass() const {
	return staticMessageClass();
}

bool BrokenStaff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       RemainsItem::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredBrokenStaff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.BrokenStaff",
	BrokenStaff);

}  // namespace

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
