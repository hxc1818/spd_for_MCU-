// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndChooseAbility.
// See WndChooseAbility.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChooseAbility.h"

#include <cmath>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndChooseAbility -> Window -> Object.
constexpr float kPi = 3.14159265358979323846f;

const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndChooseAbilityClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndChooseAbility",
    &kWindowClass};

// Java's anonymous WndOptions opened by the shuffle button.
class RandomConfirmOptions : public WndOptions {
public:
	explicit RandomConfirmOptions(WndChooseAbility* parent)
	    : WndOptions(ui::get(ui::Icons::SHUFFLE),
	                 messages::Messages::get(&kWndChooseAbilityClass,
	                                         "random_title")
	                     .str(),
	                 messages::Messages::get(&kWndChooseAbilityClass,
	                                         "random_sure")
	                     .str(),
	                 std::vector<std::string>{
	                     messages::Messages::get(&kWndChooseAbilityClass, "yes")
	                         .str(),
	                     messages::Messages::get(&kWndChooseAbilityClass, "no")
	                         .str()}),
	      parent_(parent) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (index == 0 && parent_ != nullptr) {
			parent_->hide();
			// TODO(HeroClass::armorAbilities): Java picks
			//   ArmorAbility abil = Random.oneOf(
			//       hero.heroClass.armorAbilities());
			//   crown.upgradeArmor(hero, armor, abil);
			//   GameScene.show(new WndInfoArmorAbility(
			//       hero.heroClass, abil));
			// The class armor-ability table is not ported.
		}
	}

private:
	WndChooseAbility* parent_;
};

// Java's anonymous IconButton around Icons.SHUFFLE.
class RandomAbilityButton : public ui::IconButton {
public:
	RandomAbilityButton(WndChooseAbility* parent)
	    : IconButton(ui::get(ui::Icons::SHUFFLE)), parent_(parent) {
		init();
	}

	// Java: @Override public void update()
	void update() override {
		// Java: if (Statistics.qualifiedForRandomVictoryBadge)
		//           icon.tint(1, 1, 1,
		//               (float)Math.abs(Math.cos(
		//                   1.5f*Math.PI* Game.timeTotal)/2f));
		if (Statistics::qualifiedForRandomVictoryBadge && icon() != nullptr) {
			const float pulse = std::fabs(
			    std::cos(1.5f * kPi *
			             watabou::noosa::Game::timeTotal) /
			    2.0f);
			icon()->tint(1.0f, 1.0f, 1.0f, pulse);
		}
		ui::IconButton::update();
	}

protected:
	void onClick() override {
		ui::IconButton::onClick();
		scenes::GameScene::show(spd::makeRef<RandomConfirmOptions>(parent_));
	}

private:
	WndChooseAbility* parent_;
};

}  // namespace

// Java: public WndChooseAbility(final KingsCrown crown,
//                               final Armor armor, final Hero hero)
WndChooseAbility::WndChooseAbility(items::KingsCrown* crown,
                                   items::armor::Armor* armor,
                                   actors::hero::Hero& hero)
    : Window() {
	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon(new ItemSprite(
	//           crown == null ? armor.image() : crown.image(), null));
	//       titlebar.label(Messages.titleCase(
	//           crown == null ? armor.name() : crown.name()));
	//       titlebar.setRect(0, 0, WIDTH, 0);
	//       add(titlebar);
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	int image = 0;
	std::string title;
	if (crown != nullptr) {
		image = crown->image();
		title = messages::Messages::titleCase(crown->name()).str();
	} else if (armor != nullptr) {
		image = armor->image();
		title = messages::Messages::titleCase(armor->name()).str();
	} else {
		spd::throwJavaException(
		    "NullPointerException",
		    "WndChooseAbility: both crown and armor are null");
	}
	titlebar->icon(spd::makeRef<sprites::ItemSprite>(image, nullptr));
	titlebar->label(title);
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	// Java: IconButton random = new IconButton(Icons.SHUFFLE.get()) {...};
	//       random.setRect(WIDTH-16, 0, 16, 16);
	//       if (crown != null) add(random);
	if (crown != nullptr) {
		spd::Ref<RandomAbilityButton> random =
		    spd::makeRef<RandomAbilityButton>(this);
		random->setRect(static_cast<float>(WIDTH - 16), 0.0f, 16.0f, 16.0f);
		add(random);
	}

	// Java: RenderedTextBlock body = PixelScene.renderTextBlock( 6 );
	//       if (crown != null) body.text(Messages.get(this, "message"), WIDTH);
	//       else body.text(Messages.get(this, "message_no_crown"), WIDTH);
	//       body.setPos( titlebar.left(), titlebar.bottom() + GAP );
	//       add( body );
	spd::Ref<ui::RenderedTextBlock> body =
	    spd::makeRef<ui::RenderedTextBlock>(6);
	if (crown != nullptr) {
		body->text(messages::Messages::get(&kWndChooseAbilityClass, "message")
		               .str(),
		           WIDTH);
	} else {
		body->text(
		    messages::Messages::get(&kWndChooseAbilityClass,
		                            "message_no_crown")
		        .str(),
		    WIDTH);
	}
	body->setPos(titlebar->left(), titlebar->bottom() + GAP);
	add(body);

	// Java: float pos = body.bottom() + 3*GAP;
	float pos = body->bottom() + 3.0f * GAP;

	// TODO(HeroClass::armorAbilities): Java loops the class's armor
	// abilities here, adding a RedButton per ability plus an info
	// IconButton, then advances pos. The table is not ported.
	(void)hero;  // only read by the unported loop

	// Java: RedButton cancelButton =
	//           new RedButton(Messages.get(this, "cancel")) {
	//               onClick() { hide(); } };
	//       cancelButton.setRect(0, pos, WIDTH, 18);
	//       add(cancelButton);
	//       pos = cancelButton.bottom() + GAP;
	spd::Ref<ui::RedButton> cancelButton = ui::RedButton::create(
	    messages::Messages::get(&kWndChooseAbilityClass, "cancel").str());
	cancelButton->setOnClick([this]() { hide(); });
	cancelButton->setRect(0.0f, pos, static_cast<float>(WIDTH), 18.0f);
	add(cancelButton);
	pos = cancelButton->bottom() + GAP;

	// Java: resize(WIDTH, (int)pos);
	resize(WIDTH, static_cast<int>(pos));
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
