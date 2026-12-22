// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndMonkAbilities.
// See WndMonkAbilities.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMonkAbilities.h"

#include <cmath>
#include <optional>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/watabou/noosa/BitmapText.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

constexpr int WIDTH_P = 120;
constexpr int WIDTH_L = 180;
constexpr int MARGIN = 2;

const messages::MessageClass WND_MONK_ABILITIES = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndMonkAbilities",
    nullptr};

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

// Java's anonymous CellSelector.Listener (:85-96). The window is hidden before
// the selection completes, so the listener owns the ability pointer instead of
// reading the window's abilityBeingUsed field.
class MonkAbilityListener : public scenes::CellSelector::Listener {
public:
	explicit MonkAbilityListener(
	    actors::buffs::MonkEnergy::MonkAbility* ability)
	    : ability_(ability) {}

	void onSelect(std::optional<int32_t> cell) override {
		if (ability_ == nullptr || Dungeon::hero == nullptr) return;
		std::optional<int> target;
		if (cell.has_value()) target = static_cast<int>(*cell);
		ability_->doAbility(*Dungeon::hero, target);
	}

	std::string prompt() override {
		return ability_ != nullptr ? ability_->targetingPrompt().str()
		                           : std::string();
	}

private:
	actors::buffs::MonkEnergy::MonkAbility* ability_;
};

}  // namespace

WndMonkAbilities::WndMonkAbilities(actors::buffs::MonkEnergy& energyBuff)
    : Window() {
	const int width =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	float pos = static_cast<float>(MARGIN);
	spd::Ref<watabou::noosa::BitmapText> title =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::titleCase(
	            messages::Messages::get(&WND_MONK_ABILITIES, "title"))
	            .str(),
	        9);
	title->hardlight(TITLE_COLOR);
	title->maxWidth(wrapWidth(*title, width - MARGIN * 2));
	title->x = (static_cast<float>(width) - title->widthScaled()) / 2.0f;
	title->y = pos;
	add(title);

	pos = title->y + title->heightScaled() +
	      3.0f * static_cast<float>(MARGIN);

	for (actors::buffs::MonkEnergy::MonkAbility* abil :
	     actors::buffs::MonkEnergy::MonkAbility::abilities()) {
		if (abil == nullptr) continue;

		const std::string text =
		    "_" +
		    messages::Messages::titleCase(abil->name()).str() + " " +
		    messages::Messages::get(&WND_MONK_ABILITIES, "energycost",
		                            abil->energyCost())
		        .str() +
		    ":_ " + abil->desc().str();

		spd::Ref<ui::RedButton> moveBtn = ui::RedButton::create(text, 6);
		moveBtn->leftJustify = true;
		moveBtn->multiline = true;
		moveBtn->setSize(static_cast<float>(width), moveBtn->reqHeight());
		moveBtn->setRect(0.0f, pos, static_cast<float>(width),
		                 moveBtn->reqHeight());
		moveBtn->enable(abil->usable(energyBuff));
		moveBtn->setOnClick([this, abil]() {
			// Java: super.onClick(); hide(); then either start cell
			// selection or run the ability. The action is done before hide()
			// because hide() destroys this window (and this button) at once.
			actors::buffs::MonkEnergy::MonkAbility* ab = abil;
			spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
			if (!ab->targetingPrompt().empty()) {
				// GameScene.selectCell installs the listener and its prompt.
				scenes::GameScene::selectCell(
				    spd::makeRef<MonkAbilityListener>(ab));
			} else if (hero) {
				ab->doAbility(*hero, std::nullopt);
			}
			hide();
		});
		add(moveBtn);

		pos = moveBtn->bottom() + static_cast<float>(MARGIN);
	}

	resize(width, static_cast<int>(pos));
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
