// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.WndChangesTabbed
// (SPN v4.0.3), implementation. WndChangesTabbed.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/WndChangesTabbed.h"

#include <cstddef>
#include <functional>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/PointerArea.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

namespace {

using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::PointerArea;

// Java's anonymous `new PointerArea(...) { onClick -> onBackPressed(); }`.
class ChangesBlocker : public PointerArea {
public:
	ChangesBlocker(WndChangesTabbed* owner, float w, float h)
	    : PointerArea(0, 0, w, h), owner_(owner) {}

protected:
	void onClick(const spd::Ref<PointerEvent>& event) override {
		(void)event;
		if (owner_ != nullptr) owner_->onBackPressed();
	}

private:
	WndChangesTabbed* owner_;
};

// Java's anonymous `new LabeledTab(...) { select(value) {
// super.select(value); texts.get(finalI).visible = value; } }`.
class TextTab : public windows::WndTabbed::LabeledTab {
public:
	TextTab(windows::WndTabbed* owner, const std::string& label,
	        std::function<void(bool)> onSelect)
	    : LabeledTab(owner, label), onSelect_(std::move(onSelect)) {}

	void select(bool value) override {
		LabeledTab::select(value);
		if (onSelect_) onSelect_(value);
	}

private:
	std::function<void(bool)> onSelect_;
};

}  // namespace

// Java: public WndChangesTabbed( Image icon, String title,
//                               String... messages )
WndChangesTabbed::WndChangesTabbed(spd::Ref<watabou::noosa::Image> icon,
                                   const std::string& title,
                                   const std::vector<std::string>& messages)
    : WndTabbed() {
	int width = WIDTH_MIN;

	// Java: PointerArea blocker = new PointerArea( 0, 0,
	//           PixelScene.uiCamera.width, PixelScene.uiCamera.height ) {
	//           onClick( PointerEvent event ) { onBackPressed(); } };
	//       blocker.camera = PixelScene.uiCamera; add(blocker);
	const float blockerW =
	    scenes::PixelScene::uiCamera
	        ? static_cast<float>(scenes::PixelScene::uiCamera->width)
	        : 0.0f;
	const float blockerH =
	    scenes::PixelScene::uiCamera
	        ? static_cast<float>(scenes::PixelScene::uiCamera->height)
	        : 0.0f;
	auto blocker = spd::makeRef<ChangesBlocker>(this, blockerW, blockerH);
	blocker->camera_ = scenes::PixelScene::uiCamera.get();
	add(blocker);

	// Java: IconTitle titlebar = new IconTitle( icon, title );
	//       titlebar.setRect( 0, 0, width, 0 ); add(titlebar);
	auto titlebar =
	    spd::makeRef<windows::IconTitle>(std::move(icon), title);
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	add(titlebar);

	// Java: RenderedTextBlock largest = null;
	spd::Ref<RenderedTextBlock> largest = nullptr;
	// Java: for (int i = 0; i < messages.length; i++) { ... }
	for (std::size_t i = 0; i < messages.size(); ++i) {
		// Java: RenderedTextBlock text = PixelScene.renderTextBlock( 6 );
		//       text.text( messages[i], width );
		//       text.setPos( titlebar.left(), titlebar.bottom() + 2*GAP );
		//       add( text ); texts.add(text);
		auto text = spd::makeRef<RenderedTextBlock>(6);
		text->text(messages[i], width);
		text->setPos(titlebar->left(),
		             titlebar->bottom() + 2.0f * static_cast<float>(GAP));
		add(text);
		texts.push_back(text);

		// Java: if (largest == null || text.height() > largest.height())
		//           largest = text;
		if (largest == nullptr || text->height() > largest->height()) {
			largest = text;
		}

		// Java: int finalI = i;
		//       add(new LabeledTab(numToNumeral(finalI + 1)) {
		//           select(value) { super.select(value);
		//                           texts.get(finalI).visible = value; } });
		// The local is typed Ref<Tab> so add() picks the Tab overload.
		spd::Ref<windows::WndTabbed::Tab> tab = spd::makeRef<TextTab>(
		    this, numToNumeral(static_cast<int>(i) + 1),
		    [this, i](bool value) {
			    if (i < texts.size()) texts[i]->visible = value;
		    });
		add(tab);
	}

	// Java: while (PixelScene.landscape()
	//               && largest.bottom() > (PixelScene.MIN_HEIGHT_L - 20)
	//               && width < WIDTH_MAX) { width += 20; ... }
	while (scenes::PixelScene::landscape() && largest != nullptr &&
	       largest->bottom() >
	           (scenes::PixelScene::MIN_HEIGHT_L - 20.0f) &&
	       width < WIDTH_MAX) {
		width += 20;
		titlebar->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);

		largest = nullptr;
		for (const spd::Ref<RenderedTextBlock>& text : texts) {
			text->setPos(titlebar->left(),
			             titlebar->bottom() + 2.0f * static_cast<float>(GAP));
			text->maxWidth(width);
			if (largest == nullptr || text->height() > largest->height()) {
				largest = text;
			}
		}
	}

	// Java: bringToFront(titlebar);
	bringToFront(titlebar.get());

	if (largest == nullptr) {
		// Java NPEs at largest.bottom() with no messages; the port keeps the
		// loud refusal instead of a silent empty window.
		spd::throwJavaException(
		    "NullPointerException",
		    "WndChangesTabbed: no messages (Java NPE'd at largest.bottom())");
	}

	// Java: resize( width, (int)largest.bottom() + 2 );
	resize(width, static_cast<int>(largest->bottom()) + 2);

	// Java: layoutTabs(); select(0);
	layoutTabs();
	select(0);
}

// Java: private String numToNumeral( int num )
std::string WndChangesTabbed::numToNumeral(int num) {
	switch (num) {
		case 1: return "I";
		case 2: return "II";
		case 3: return "III";
		case 4: return "IV";
		case 5: return "V";
		case 6: return "VI";
		case 7: return "VII";
		case 8: return "VIII";
		case 9: return "IX";
		case 10: return "X";
		default: return std::to_string(num);
	}
}

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
