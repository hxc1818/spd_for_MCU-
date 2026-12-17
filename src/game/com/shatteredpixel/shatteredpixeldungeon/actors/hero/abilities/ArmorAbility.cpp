// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.ArmorAbility (SPN v4.0.3), implementation. The header owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

#include <optional>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"ArmorAbility";

}  // namespace

// Java's anonymous CellSelector.Listener in use() (:44-54). A nested class
// can reach the enclosing ability's protected activate(), exactly like Java's
// anonymous inner class.
class ArmorAbility::UseListener : public scenes::CellSelector::Listener {
public:
	UseListener(ArmorAbility& ability, items::armor::ClassArmor& armor,
	            Hero& hero)
	    : ability_(&ability), armor_(&armor), hero_(&hero) {}

	// Java: public void onSelect( Integer cell ) { activate(armor, hero,
	// cell); }. Java passes the Integer through, null included; -1 is the
	// port's null sentinel.
	void onSelect(std::optional<int32_t> cell) override {
		ability_->activate(*armor_, *hero_,
		                   cell.has_value() ? *cell : -1);
	}

	// Java: public String prompt() { return targetingPrompt(); }.
	std::string prompt() override {
		return ability_->targetingPrompt().str();
	}

private:
	ArmorAbility* ability_;
	items::armor::ClassArmor* armor_;
	Hero* hero_;
};

// Java: use() (:40-56).
void ArmorAbility::use(items::armor::ClassArmor& armor, Hero& hero) {
	if (targetingPrompt().isEmpty()) {
		activate(armor, hero, hero.pos);
	} else {
		scenes::GameScene::selectCell(
			spd::makeRef<UseListener>(*this, armor, hero));
	}
}

// Java (:59-61): null for no targeting; the empty String is the port's null
// (documented in ArmorAbility.h).
spd::String ArmorAbility::targetingPrompt() {
	return spd::String();
}

// Java (:63-65): targetingPrompt() != null.
bool ArmorAbility::useTargeting() {
	return !targetingPrompt().isEmpty();
}

// Java (:67-69): new Ballistica(user.pos, dst, PROJECTILE).collisionPos.
int32_t ArmorAbility::targetedPos(Char& user, int32_t dst) {
	mechanics::Ballistica ray(user.pos, dst,
	                          mechanics::Ballistica::PROJECTILE);
	if (!ray.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"ArmorAbility::targetedPos: Ballistica.collisionPos is null "
			"(Java unboxed it, ArmorAbility.java:68)");
	}
	return *ray.collisionPos;
}

// Java (:71-91), verbatim float arithmetic.
float ArmorAbility::chargeUse(Hero& hero) {
	float chargeUse = baseChargeUse;
	if (hero.hasTalent(Talent::HEROIC_ENERGY)) {
		// reduced charge use by 12%/23%/32%/40%
		switch (hero.pointsInTalent(Talent::HEROIC_ENERGY)) {
		case 2:
			chargeUse *= 0.77f;
			break;
		case 3:
			chargeUse *= 0.68f;
			break;
		case 4:
			chargeUse *= 0.6f;
			break;
		case 1:
		default:
			chargeUse *= 0.88f;
			break;
		}
	}
	return chargeUse;
}

// Java (:95-97): Messages.get(this, "name").
spd::String ArmorAbility::name() {
	return messages::Messages::get(messageClass(), "name");
}

// Java (:99-101).
spd::String ArmorAbility::shortDesc() {
	return messages::Messages::get(messageClass(), "short_desc");
}

// Java (:103-105): desc + "\n\n" + cost, the cost formatted with the
// truncated baseChargeUse.
spd::String ArmorAbility::desc() {
	return messages::Messages::get(messageClass(), "desc") + "\n\n" +
	       messages::Messages::get(messageClass(), "cost",
	                               static_cast<int32_t>(baseChargeUse));
}

// Java (:107-109): HeroIcon.NONE. HeroIcon is ported, but the base body stays
// a loud stub: every concrete ability overrides icon(), and
// tests/hero/test_talent_fatal.cpp pins a bare ArmorAbility::icon() call as a
// refusal.
int32_t ArmorAbility::icon() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"ArmorAbility::icon is not implemented yet: the base ability has no "
		"icon, every concrete ability overrides it (ArmorAbility.java:108)");
}

// Java (:113-120): both methods are empty.
void ArmorAbility::storeInBundle(spd::Bundle& bundle) const {
	(void)bundle;
}

void ArmorAbility::restoreFromBundle(spd::Bundle& bundle) {
	(void)bundle;
}

const char* ArmorAbility::javaClassName() const {
	return kName;
}

// Java's superclass is java.lang.Object, which has no messages.
const messages::MessageClass* ArmorAbility::messageClass() const {
	static const messages::MessageClass kChain{kName, nullptr};
	return &kChain;
}

}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
