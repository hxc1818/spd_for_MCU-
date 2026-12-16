// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndChallenges.
// See WndChallenges.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChallenges.h"

#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndChallenges -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndChallengesClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndChallenges",
    &kWindowClass};
const messages::MessageClass kChallengesClass{
    "com.shatteredpixel.shatteredpixeldungeon.Challenges", &kObjectClass};

// Java's anonymous IconButton around Icons.INFO.
class ChallengeInfoButton : public ui::IconButton {
public:
	explicit ChallengeInfoButton(std::string message)
	    : IconButton(ui::get(ui::Icons::INFO)),
	      message_(std::move(message)) {
		// Java's Button constructor already ran createChildren() through the
		// chain; C++ needs the explicit two-phase init (see Component.h).
		init();
	}

protected:
	void onClick() override {
		ui::IconButton::onClick();
		// Java: ShatteredPixelDungeon.scene().add(new WndMessage(...));
		if (scenes::GameScene::scene != nullptr) {
			scenes::GameScene::show(
			    spd::makeRef<WndMessage>(message_));
		}
		// else: no scene host in the headless build (documented seam).
	}

private:
	std::string message_;
};

}  // namespace

// Java: public WndChallenges( int checked, boolean editable )
WndChallenges::WndChallenges(int checked, bool editableArg) : Window() {
	editable = editableArg;

	// Java: RenderedTextBlock title =
	//           PixelScene.renderTextBlock(
	//               Messages.get(this, "title"), 12 );
	//       title.hardlight( TITLE_COLOR );
	//       title.setPos( (WIDTH - title.width()) / 2,
	//                     (TTL_HEIGHT - title.height()) / 2 );
	//       PixelScene.align(title);
	//       add( title );
	spd::Ref<ui::RenderedTextBlock> title =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndChallengesClass, "title").str(), 12);
	title->hardlight(TITLE_COLOR);
	title->setPos((static_cast<float>(WIDTH) - title->width()) / 2.0f,
	              (static_cast<float>(TTL_HEIGHT) - title->height()) / 2.0f);
	scenes::PixelScene::align(title.get());
	add(title);

	// Java: float pos = TTL_HEIGHT;
	float pos = static_cast<float>(TTL_HEIGHT);

	// Java: for (int i=0; i < Challenges.NAME_IDS.length; i++)
	for (size_t i = 0; i < Challenges::NAME_IDS.size(); ++i) {
		// Java: final String challenge = Challenges.NAME_IDS[i];
		const std::string challenge = Challenges::NAME_IDS[i];

		// Java: CheckBox cb = new CheckBox(
		//           Messages.titleCase(Messages.get(Challenges.class,
		//                                            challenge)) );
		spd::Ref<ui::CheckBox> cb = ui::CheckBox::create(
		    messages::Messages::titleCase(
		        messages::Messages::get(&kChallengesClass, challenge))
		        .str());
		// Java: cb.checked( (checked & Challenges.MASKS[i]) != 0 );
		cb->checked((checked & Challenges::MASKS[i]) != 0);
		// Java: cb.active = editable;
		cb->active = editable;

		// Java: if (i > 0) pos += GAP;
		if (i > 0) pos += static_cast<float>(GAP);
		// Java: cb.setRect( 0, pos, WIDTH-16, BTN_HEIGHT );
		cb->setRect(0.0f, pos, static_cast<float>(WIDTH - 16),
		            static_cast<float>(BTN_HEIGHT));

		add(cb);
		boxes.push_back(cb);

		// Java: IconButton info = new IconButton(Icons.get(Icons.INFO)) {
		//           onClick() { super.onClick();
		//             ShatteredPixelDungeon.scene().add(
		//               new WndMessage(Messages.get(Challenges.class,
		//                                           challenge+"_desc"))); } };
		spd::Ref<ChallengeInfoButton> info =
		    spd::makeRef<ChallengeInfoButton>(
		        messages::Messages::get(&kChallengesClass,
		                                challenge + "_desc")
		            .str());
		// Java: info.setRect(cb.right(), pos, 16, BTN_HEIGHT);
		info->setRect(cb->right(), pos, 16.0f,
		              static_cast<float>(BTN_HEIGHT));
		add(info);

		// Java: pos = cb.bottom();
		pos = cb->bottom();
	}

	// Java: resize( WIDTH, (int)pos );
	resize(WIDTH, static_cast<int>(pos));
}

// Java: @Override public void onBackPressed()
void WndChallenges::onBackPressed() {
	if (editable) {
		// Java: int value = 0;
		//       for (...) if (boxes.get(i).checked()) value |= MASKS[i];
		//       SPDSettings.challenges( value );
		SPDSettings::challenges(selectedChallenges());
	}

	// Java: super.onBackPressed();
	Window::onBackPressed();
}

// Port-only extraction of the mask loop (see the header).
int WndChallenges::selectedChallenges() const {
	int value = 0;
	for (size_t i = 0; i < boxes.size(); ++i) {
		if (boxes[i]->checked()) {
			value |= Challenges::MASKS[i];
		}
	}
	return value;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
