// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// TargetedSpell (SPN v4.0.3), implementation. TargetedSpell.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/TargetedSpell.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.TargetedSpell";

TargetedSpell::SelectCellHook selectCellHook = nullptr;

}  // namespace

TargetedSpell::TargetedSpell() = default;

// Test seam (see TargetedSpell.h).
void TargetedSpell::setSelectCellHookForTest(SelectCellHook hook) {
	selectCellHook = hook;
}

// Java (:36-38).
void TargetedSpell::onCast(actors::hero::Hero& hero) {
	selectCell(hero);
}

// Java: GameScene.selectCell(targeter). The hook replaces the UI; otherwise
// the real cell selector is installed with an adapter for Java's anonymous
// CellSelector.Listener (:75-118).
void TargetedSpell::selectCell(actors::hero::Hero& hero) {
	if (selectCellHook != nullptr) {
		selectCellHook(*this, hero);
		return;
	}

	class Targeter : public scenes::CellSelector::Listener {
	public:
		explicit Targeter(TargetedSpell& spell) : spell_(spell) {}

		void onSelect(std::optional<int32_t> cell) override {
			spell_.onCellSelected(cell);
		}

		std::string prompt() override { return spell_.prompt().str(); }

	private:
		TargetedSpell& spell_;
	};

	scenes::GameScene::selectCell(spd::makeRef<Targeter>(*this));
}

// Java CellSelector.Listener.onSelect(Integer target) (:70-108).
void TargetedSpell::onCellSelected(std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}

	// Java's safety check: curItem may not be this spell.
	if (curItem == nullptr || !curItem->isInstanceOf(kName)) {
		return;
	}
	TargetedSpell* const curSpell = static_cast<TargetedSpell*>(curItem.get());

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TargetedSpell::onCellSelected: curUser is null (Java NPE'd at "
			"curUser.pos, TargetedSpell.java:77)");
	}

	const mechanics::Ballistica shot(curUser->pos, *target,
	                                 curSpell->collisionProperties);
	const int32_t cell = shot.collisionPos.value_or(curUser->pos);

	// Java: curUser.sprite.zap(cell);
	if (curUser->sprite != nullptr) {
		curUser->sprite->zap(cell);
	}

	// QuickSlotButton.target(Actor.findChar(...)) -- UI-only state, skipped.

	curUser->busy();

	// Java: curSpell.fx(shot, callback -> affectTarget(shot, curUser)).
	// Headless fx has no animation, so the callback runs right after it.
	curSpell->fx(const_cast<mechanics::Ballistica&>(shot));
	curSpell->affectTarget(const_cast<mechanics::Ballistica&>(shot), *curUser);
}

// Java CellSelector.Listener.prompt() (:110-112).
spd::String TargetedSpell::prompt() {
	return messages::Messages::get(staticMessageClass(), "prompt");
}

// Java (:42-49). MagicMissile.boltFromChar + Sample: VFX/audio only.
void TargetedSpell::fx(mechanics::Ballistica& bolt) {
	(void)bolt;
	// The callback that applies the effect is run by onCellSelected().
}

// Java (:51-60).
void TargetedSpell::onSpellused() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TargetedSpell::onSpellused: curUser is null (Java NPE'd at "
			"curUser.belongings, TargetedSpell.java:52)");
	}
	// Java: detach(curUser.belongings.backpack);
	detach(&curUser->belongings.backpack);

	actors::buffs::Invisibility::dispel();
	updateQuickslot();
	curUser->spendAndNext(timeToCast());

	// Java: Catalog.countUse(getClass());
	if (const spd::Class* const cls = spd::findClass(javaClassName())) {
		journal::Catalog::countUse(cls);
	}
	if (Random::Float() < talentChance) {
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			actors::hero::talent::onScrollUsed(*curUser, curUser->pos,
			                                   talentFactor, cls);
		}
	}
}

// Java (:62-64).
float TargetedSpell::timeToCast() {
	return actors::Actor::TICK;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TargetedSpell::javaClassName() const {
	return kName;
}

const messages::MessageClass* TargetedSpell::staticMessageClass() {
	static const messages::MessageClass kTargetedSpellClass{
		kName, Spell::staticMessageClass()};
	return &kTargetedSpellClass;
}

const messages::MessageClass* TargetedSpell::messageClass() const {
	return staticMessageClass();
}

bool TargetedSpell::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Spell::isInstanceOf(javaClassName);
}

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
