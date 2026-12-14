// SPD-MCU -- port of ...actors.mobs.Snake. See Snake.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Snake.h"

#include "compat/Bundle.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {
const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake";
// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake", Snake);
}  // namespace

// Java's instance initializer (:35-46).
Snake::Snake() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SnakeSprite";

	HP = HT = 4;
	defenseSkill_ = 25;

	EXP = 2;
	maxLvl = 7;

	// Java: loot = Generator.Category.SEED; (:44). Generator.Category is an
	// enum and Mob.h documents that only dotted CLASS names are representable
	// for loot, so the enum form stays null (no class name is invented).
	loot = nullptr;
	lootChance_ = 0.25f;
}

const char* Snake::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 1, 4 ); (:50)
int32_t Snake::damageRoll() {
	return spd::game::com::watabou::utils::Random::NormalIntRange(1, 4);
}

// Java: return 10; (:55)
int32_t Snake::attackSkill(Char* target) {
	(void)target;
	return 10;
}

// Java: defenseVerb() (:61-71). It increments a static `dodges` counter when
// Dungeon.level.heroFOV[pos] (:62-64) and, at 2 dodges with the guide page
// unread or 4 dodges without the first boss badge, opens GUIDE_SURPRISE_ATKS
// through GameScene.flashForDocument (:65-69). Document, Badges and GameScene
// are unported, so the counter has no consumer and is dropped; the headless
// result is exactly Java's super.defenseVerb() (Char's -- Mob does not
// override it).
spd::String Snake::defenseVerb() {
	return Char::defenseVerb();
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
