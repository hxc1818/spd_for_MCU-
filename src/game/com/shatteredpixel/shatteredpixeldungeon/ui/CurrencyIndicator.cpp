// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.CurrencyIndicator.
// See CurrencyIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CurrencyIndicator.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

spd::Ref<CurrencyIndicator> CurrencyIndicator::create() {
	auto indicator = spd::makeRef<CurrencyIndicator>();
	indicator->init();
	return indicator;
}

// Java: @Override protected void createChildren() (:45-60)
void CurrencyIndicator::createChildren() {
	watabou::noosa::ui::Component::createChildren();

	gold = spd::makeRef<watabou::noosa::BitmapText>();
	gold->text(std::to_string(lastGold));
	gold->measure();
	gold->hardlight(0xFFFF00);
	add(gold);

	energy = spd::makeRef<watabou::noosa::BitmapText>();
	energy->text(std::to_string(lastEnergy));
	energy->measure();
	energy->hardlight(0x44CCFF);
	add(energy);

	gold->visible = false;
	energy->visible = false;
}

// Java: @Override protected void layout() (:62-73)
void CurrencyIndicator::layout() {
	if (gold) {
		gold->x = x_ + 1;
		gold->y = top() + 1;
	}

	if (energy) {
		energy->x = x_ + 1;
		if (gold && gold->visible) {
			energy->y = top() + energy->heightScaled() - 1;
		} else {
			energy->y = top() + 1;
		}
	}
}

// Java: @Override public void update() (:75-134)
void CurrencyIndicator::update() {
	watabou::noosa::ui::Component::update();

	// The Java children always exist; guard the two-phase construction.
	if (!gold || !energy) return;

	if (gold->visible) {
		goldTime -= watabou::noosa::Game::elapsed;
		if (goldTime > 0) {
			gold->alpha(goldTime > TIME / 2 ? 1.0f : goldTime * 2 / TIME);
		} else {
			gold->visible = false;
		}
	}

	if (energy && energy->visible) {
		energyTime -= watabou::noosa::Game::elapsed;
		if (energyTime > 0) {
			energy->alpha(energyTime > TIME / 2 ? 1.0f
			                                   : energyTime * 2 / TIME);
		} else {
			energy->visible = false;
		}
	}

	if (Dungeon::gold != lastGold) {
		lastGold = Dungeon::gold;

		gold->text(std::to_string(lastGold));
		gold->measure();

		gold->visible = true;
		goldTime = TIME;

		layout();
	}

	if (Dungeon::energy != lastEnergy) {
		lastEnergy = Dungeon::energy;

		energy->text(std::to_string(lastEnergy));
		energy->measure();

		energy->visible = true;
		energyTime = TIME;

		layout();
	}

	if (showGold) {
		if (!gold->visible) {
			gold->visible = true;
			layout();
		}
		goldTime = TIME / 2;
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
