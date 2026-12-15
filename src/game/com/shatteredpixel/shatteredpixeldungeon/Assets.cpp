// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Assets.
// See Assets.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace {

// Java (Assets.java:231-243): Sounds.all, in exactly the declared order.
// Keeping the initialiser spelled with the named constants (not repeated
// literals) means a renamed path can never drift out of this list.
const char* const kAllSounds[] = {
	Assets::Sounds::CLICK, Assets::Sounds::BADGE, Assets::Sounds::GOLD,

	Assets::Sounds::OPEN, Assets::Sounds::UNLOCK, Assets::Sounds::ITEM,
	Assets::Sounds::DEWDROP, Assets::Sounds::STEP, Assets::Sounds::WATER,
	Assets::Sounds::GRASS, Assets::Sounds::TRAMPLE, Assets::Sounds::STURDY,

	Assets::Sounds::HIT, Assets::Sounds::MISS, Assets::Sounds::HIT_SLASH,
	Assets::Sounds::HIT_STAB, Assets::Sounds::HIT_CRUSH,
	Assets::Sounds::HIT_MAGIC, Assets::Sounds::HIT_STRONG,
	Assets::Sounds::HIT_PARRY, Assets::Sounds::HIT_ARROW,
	Assets::Sounds::ATK_SPIRITBOW, Assets::Sounds::ATK_CROSSBOW,
	Assets::Sounds::HEALTH_WARN, Assets::Sounds::HEALTH_CRITICAL,

	Assets::Sounds::DESCEND, Assets::Sounds::EAT, Assets::Sounds::READ,
	Assets::Sounds::LULLABY, Assets::Sounds::DRINK, Assets::Sounds::SHATTER,
	Assets::Sounds::ZAP, Assets::Sounds::LIGHTNING, Assets::Sounds::LEVELUP,
	Assets::Sounds::DEATH, Assets::Sounds::CHALLENGE, Assets::Sounds::CURSED,
	Assets::Sounds::TRAP, Assets::Sounds::EVOKE, Assets::Sounds::TOMB,
	Assets::Sounds::ALERT, Assets::Sounds::MELD, Assets::Sounds::BOSS,
	Assets::Sounds::BLAST, Assets::Sounds::PLANT, Assets::Sounds::RAY,
	Assets::Sounds::BEACON, Assets::Sounds::TELEPORT, Assets::Sounds::CHARMS,
	Assets::Sounds::MASTERY, Assets::Sounds::PUFF, Assets::Sounds::ROCKS,
	Assets::Sounds::BURNING, Assets::Sounds::FALLING, Assets::Sounds::GHOST,
	Assets::Sounds::SECRET, Assets::Sounds::BONES, Assets::Sounds::BEE,
	Assets::Sounds::DEGRADE, Assets::Sounds::MIMIC, Assets::Sounds::DEBUFF,
	Assets::Sounds::CHARGEUP, Assets::Sounds::GAS, Assets::Sounds::CHAINS,
	Assets::Sounds::SCAN, Assets::Sounds::SHEEP, Assets::Sounds::MINE
};

constexpr int kAllSoundCount =
    static_cast<int>(sizeof(kAllSounds) / sizeof(kAllSounds[0]));

}  // namespace

const char* const* Assets::Sounds::all(int* count) {
	if (count != nullptr) {
		*count = kAllSoundCount;
	}
	return kAllSounds;
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
