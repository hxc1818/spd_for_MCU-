// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Flash (SPN v4.0.3), implementation. Flash.h owns the port's scope
// and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Flash.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Flash";
const char* const kAscendBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";

// Java: HeroIcon.FLASH (:40). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_FLASH = 60;

Flash& flashInstance() {
	static Flash instance;
	return instance;
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java indexes boolean[] unchecked; the port refuses out of range.
bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d, length %d", where,
			i, static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

}  // namespace

Flash& Flash::INSTANCE = flashInstance();

// Java (:38-41).
int32_t Flash::icon() {
	return HERO_ICON_FLASH;
}

// Java (:43-50).
float Flash::chargeUse(Hero& hero) {
	if (hero.buff(kAscendBuff) != nullptr) {
		unportedMethod("Flash::chargeUse", "AscendedForm$AscendBuff.flashCasts");
	}
	return 2.0f;
}

// Java (:52-57).
bool Flash::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::FLASH) &&
	       hero.buff(kAscendBuff) != nullptr;
}

// Java (:59-62): targets an empty cell, not an enemy.
int32_t Flash::targetingFlags() {
	return -1;
}

// Java (:64-83).
void Flash::onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
                             std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Flash::onTargetSelected: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.solid, Flash.java:71)");
	}
	levels::Level& level = *Dungeon::level;

	if (boolAt(level.solid, cell, "Flash::onTargetSelected(solid)") ||
	    (!boolAt(level.mapped, cell, "Flash::onTargetSelected(mapped)") &&
	     !boolAt(level.visited, cell, "Flash::onTargetSelected(visited)")) ||
	    level.distance(hero.pos, cell) >
		    2 + hero.pointsInTalent(Talent::FLASH)) {
		// GLog.w(Messages.get(this, "invalid_target")) -- the message log.
		return;
	}

	if (items::scrolls::ScrollOfTeleportation::teleportToLocation(hero, cell)) {
		hero.spendAndNext(1.0f);
		onSpellCast(tome, hero);
		unportedMethod("Flash::onTargetSelected", "AscendedForm$AscendBuff");
	}
}

const messages::MessageClass* Flash::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
