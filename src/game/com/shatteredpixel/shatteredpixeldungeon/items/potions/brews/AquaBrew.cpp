// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.AquaBrew (SPN v4.0.3), implementation. AquaBrew.h owns the port's
// scope and the reduction notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/AquaBrew.h"

#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GeyserTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace brews {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.AquaBrew";

// Java: AquaBrew.Recipe.OUT_QUANTITY = 8 (:65). The Recipe subtree itself is
// unported (see the header note); this is the one constant of it that the
// initializer and the prices read.
constexpr int32_t kOutQuantity = 8;

}  // namespace

// Java (:31-35): image = ItemSpriteSheet.BREW_AQUA (unported asset id) and
// talentChance = 1/(float)Recipe.OUT_QUANTITY.
AquaBrew::AquaBrew() {
	image_ = sprites::ItemSpriteSheet::BREW_AQUA;
	talentChance = 1.0f / static_cast<float>(kOutQuantity);
}

// Java (:37-51).
void AquaBrew::shatter(int32_t cell) {
	levels::traps::GeyserTrap geyser;
	geyser.pos = cell;
	geyser.source = this;

	// Java: int userPos = curUser == null ? cell : curUser.pos; (:43)
	const int32_t userPos = curUser == nullptr ? cell : curUser->pos;
	if (userPos != cell) {
		// Java: Ballistica aim = new Ballistica( userPos, cell,
		//                                       Ballistica.STOP_TARGET );
		//       if (aim.path.size() > aim.dist+1)
		//           geyser.centerKnockBackDirection =
		//               aim.path.get( aim.dist + 1 ); (:44-49)
		const mechanics::Ballistica aim(userPos, cell,
		                                mechanics::Ballistica::STOP_TARGET);
		if (static_cast<int32_t>(aim.path.size()) > aim.dist + 1) {
			geyser.centerKnockBackDirection = aim.path.get(aim.dist + 1);
		}
	}

	// Java: geyser.activate(); (:50)
	geyser.activate();
}

// Java (:53-56): (int)(60 * (quantity/(float)Recipe.OUT_QUANTITY)).
int AquaBrew::value() {
	return static_cast<int>(
		60 * (static_cast<float>(quantity()) /
		      static_cast<float>(kOutQuantity)));
}

// Java (:58-61): (int)(12 * (quantity/(float)Recipe.OUT_QUANTITY)).
int AquaBrew::energyVal() {
	return static_cast<int>(
		12 * (static_cast<float>(quantity()) /
		      static_cast<float>(kOutQuantity)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* AquaBrew::javaClassName() const {
	return kName;
}

const messages::MessageClass* AquaBrew::staticMessageClass() {
	static const messages::MessageClass kAquaBrewClass{
		kName, Brew::staticMessageClass()};
	return &kAquaBrewClass;
}

const messages::MessageClass* AquaBrew::messageClass() const {
	return staticMessageClass();
}

bool AquaBrew::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Brew::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredAquaBrew = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.AquaBrew",
	AquaBrew);

}  // namespace

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
