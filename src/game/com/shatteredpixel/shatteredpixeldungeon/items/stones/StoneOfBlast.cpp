// SPD-MCU -- port of ...items.stones.StoneOfBlast. See StoneOfBlast.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfBlast.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfBlast";

}  // namespace

// Java (:34-36): new Bomb.ConjuredBomb().explode(cell);
StoneOfBlast::StoneOfBlast() {
	image_ = sprites::ItemSpriteSheet::STONE_BLAST;
}

void StoneOfBlast::activate(int32_t cell) {
	spd::makeRef<bombs::Bomb::ConjuredBomb>()->explode(cell);
}

// -fno-rtti / Messages seams.

const char* StoneOfBlast::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfBlast::staticMessageClass() {
	static const messages::MessageClass kStoneOfBlastClass{
		kName, Runestone::staticMessageClass()};
	return &kStoneOfBlastClass;
}

const messages::MessageClass* StoneOfBlast::messageClass() const {
	return staticMessageClass();
}

bool StoneOfBlast::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfBlast = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfBlast",
	StoneOfBlast);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
