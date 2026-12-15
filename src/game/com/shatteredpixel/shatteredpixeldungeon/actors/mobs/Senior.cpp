// SPD-MCU -- port of ...actors.mobs.Senior. See Senior.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Senior.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Senior";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Senior", Senior);

}  // namespace

// Java's instance initializer (:30-35).
Senior::Senior() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SeniorSprite";

	loot = "com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty";
	lootChance_ = 1.0f;
}

const char* Senior::javaClassName() const {
	return kName;
}

// Java: @Override public void move( int step, boolean travelling ) (:37-43)
// on top of the existing move bonus, senior monks get a further 1.66 cooldown
// reduction for a total of 3.33, double the normal 1.67 for regular monks.
void Senior::move(int step, bool travelling) {
	if (travelling) focusCooldown -= 1.66f;
	Monk::move(step, travelling);
}

// Java: return Random.NormalIntRange( 16, 25 ); (:47)
int32_t Senior::damageRoll() {
	return Random::NormalIntRange(16, 25);
}

const messages::MessageClass* Senior::messageClass() const {
	static const messages::MessageClass kChain{kName, Monk::messageClass()};
	return &kChain;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
