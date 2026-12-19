// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndDailies.
// See WndDailies.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndDailies.h"

#include <algorithm>
#include <ctime>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndRanking.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndDailies -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndDailiesClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndDailies",
    &kWindowClass};

// Java's anonymous IconButton for the replay entry.
class ReplayInfoButton : public ui::IconButton {
public:
	ReplayInfoButton() : IconButton(ui::get(ui::Icons::CALENDAR)) { init(); }

protected:
	void onClick() override {
		ui::IconButton::onClick();
		// Java: ShatteredPixelDungeon.scene().addToFront(
		//     new WndRanking(Rankings.INSTANCE.latestDailyReplay)).
		if (Rankings::INSTANCE.latestDailyReplay != nullptr &&
		    watabou::noosa::Game::scene() != nullptr) {
			watabou::noosa::Game::scene()->addToFront(spd::makeRef<WndRanking>(
			    *Rankings::INSTANCE.latestDailyReplay));
		}
	}

	void onPointerUp() override {
		ui::IconButton::onPointerUp();
		// Java: icon.hardlight(1f, 0.5f, 2f);
		if (icon() != nullptr) icon()->hardlight(1.0f, 0.5f, 2.0f);
	}
};

// Java's anonymous IconButton for the latest daily entry.
class LatestInfoButton : public ui::IconButton {
public:
	LatestInfoButton() : IconButton(ui::get(ui::Icons::INFO)) { init(); }

protected:
	void onClick() override {
		ui::IconButton::onClick();
		// Java: ShatteredPixelDungeon.scene().addToFront(
		//     new WndRanking(Rankings.INSTANCE.latestDaily)).
		if (Rankings::INSTANCE.latestDaily != nullptr &&
		    watabou::noosa::Game::scene() != nullptr) {
			watabou::noosa::Game::scene()->addToFront(
			    spd::makeRef<WndRanking>(*Rankings::INSTANCE.latestDaily));
		}
	}
};

}  // namespace

// Port-only: Java's SimpleDateFormat("yyyy-MM-dd", Locale.ROOT) in UTC.
std::string WndDailies::formatUtcDate(int64_t millis) {
	const std::time_t seconds = static_cast<std::time_t>(millis / 1000);
	std::tm tm{};
#if defined(_WIN32)
	gmtime_s(&tm, &seconds);
#else
	gmtime_r(&seconds, &tm);
#endif
	char buffer[16] = {};
	std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &tm);
	return buffer;
}

WndDailies::WndDailies() : Window() {
	// Java: resize(WIDTH, HEIGHT);
	resize(WIDTH, HEIGHT);

	// Java: ScrollPane pane = new ScrollPane(new Component());
	//       add(pane);
	//       pane.setRect(0, 0, WIDTH, HEIGHT);
	spd::Ref<ui::ScrollPane> pane =
	    spd::makeRef<ui::ScrollPane>(spd::makeRef<watabou::noosa::ui::Component>());
	pane->init();
	add(pane);
	pane->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
	              static_cast<float>(HEIGHT));

	// Java: Component content = pane.content();
	spd::Ref<watabou::noosa::ui::Component> content = pane->content();

	// Java: IconTitle title = new IconTitle(Icons.CALENDAR.get(),
	//                                        Messages.get(this, "title"));
	//       title.imIcon.hardlight(0.5f, 1f, 2f);
	//       title.setRect(0, 0, WIDTH, 0);
	//       title.setPos(0, 0);
	//       content.add(title);
	spd::Ref<IconTitle> title = spd::makeRef<IconTitle>(
	    ui::get(ui::Icons::CALENDAR),
	    messages::Messages::get(&kWndDailiesClass, "title").str());
	if (title->imIcon != nullptr) {
		title->imIcon->hardlight(0.5f, 1.0f, 2.0f);
	}
	title->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	title->setPos(0.0f, 0.0f);
	content->add(title);

	// Java: if (Rankings.INSTANCE.latestDailyReplay != null) { ... }
	if (Rankings::INSTANCE.latestDailyReplay != nullptr) {
		spd::Ref<ReplayInfoButton> replayInfo = spd::makeRef<ReplayInfoButton>();
		// Java: replayInfo.icon().hardlight(1f, 0.5f, 2f);
		if (replayInfo->icon() != nullptr) {
			replayInfo->icon()->hardlight(1.0f, 0.5f, 2.0f);
		}
		// Java: replayInfo.setRect(WIDTH-16, 0, 16, 16);
		replayInfo->setRect(static_cast<float>(WIDTH - 16), 0.0f, 16.0f,
		                    16.0f);
		// Java: add(replayInfo); -- on the window, not the content.
		add(replayInfo);
	}

	// Java: int top = (int)title.bottom()+3;
	int top = static_cast<int>(title->bottom()) + 3;

	// Java: RenderedTextBlock day =
	//           PixelScene.renderTextBlock(Messages.get(this, "date"), 7);
	//       day.hardlight(TITLE_COLOR);
	//       day.setPos(0, top);
	//       content.add(day);
	spd::Ref<ui::RenderedTextBlock> day =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndDailiesClass, "date").str(), 7);
	day->hardlight(TITLE_COLOR);
	day->setPos(0.0f, static_cast<float>(top));
	content->add(day);

	// Java: RenderedTextBlock score =
	//           PixelScene.renderTextBlock(Messages.get(this, "score"), 7);
	//       score.hardlight(TITLE_COLOR);
	//       score.setPos(WIDTH - score.width(), top);
	//       content.add(score);
	spd::Ref<ui::RenderedTextBlock> score =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndDailiesClass, "score").str(), 7);
	score->hardlight(TITLE_COLOR);
	score->setPos(static_cast<float>(WIDTH) - score->width(),
	              static_cast<float>(top));
	content->add(score);

	// Java: top = (int) score.bottom() + 6;
	top = static_cast<int>(score->bottom()) + 6;

	// Java: ArrayList<Long> dates =
	//           new ArrayList<>(Rankings.INSTANCE.dailyScoreHistory.keySet());
	//       Collections.reverse(dates);
	std::vector<int64_t> dates;
	for (const auto& entry : Rankings::INSTANCE.dailyScoreHistory) {
		dates.push_back(entry.key);
	}
	std::reverse(dates.begin(), dates.end());

	// Java: boolean first = Rankings.INSTANCE.latestDaily != null;
	bool first = Rankings::INSTANCE.latestDaily != nullptr;
	for (const int64_t dateMillis : dates) {
		// Java: if (first) top += 2;
		if (first) top += 2;

		// Java: ColorBlock sep = new ColorBlock(WIDTH, 1, 0xFF000000);
		//       sep.y = top - 3 - (first ? 2 : 0);
		//       content.add(sep);
		spd::Ref<watabou::noosa::ColorBlock> sep =
		    spd::makeRef<watabou::noosa::ColorBlock>(
		        static_cast<float>(WIDTH), 1.0f,
		        static_cast<int>(0xFF000000u));
		sep->y = static_cast<float>(top - 3 - (first ? 2 : 0));
		content->add(sep);

		// Java: date.setTime(l);
		//       day = PixelScene.renderTextBlock(format.format(date), 7);
		//       day.setPos(0, top);
		//       content.add(day);
		day = spd::makeRef<ui::RenderedTextBlock>(formatUtcDate(dateMillis), 7);
		day->setPos(0.0f, static_cast<float>(top));
		content->add(day);

		// Java: if (first) { IconButton latestInfo = ...;
		//       latestInfo.setRect(day.right()+2, top - 5, 16, 16);
		//       content.add(latestInfo); }
		if (first) {
			spd::Ref<LatestInfoButton> latestInfo =
			    spd::makeRef<LatestInfoButton>();
			latestInfo->setRect(day->right() + 2.0f,
			                    static_cast<float>(top - 5), 16.0f, 16.0f);
			content->add(latestInfo);
		}

		// Java: score = PixelScene.renderTextBlock(
		//           num.format(Rankings.INSTANCE.dailyScoreHistory.get(l)), 7);
		//       score.setPos(WIDTH - score.width(), top);
		//       content.add(score);
		score = spd::makeRef<ui::RenderedTextBlock>(
		    std::to_string(Rankings::INSTANCE.dailyScoreHistory.get(dateMillis)),
		    7);
		score->setPos(static_cast<float>(WIDTH) - score->width(),
		              static_cast<float>(top));
		content->add(score);

		// Java: top = (int) day.bottom() + 6;
		top = static_cast<int>(day->bottom()) + 6;
		// Java: if (first) { top += 2; first = false; }
		if (first) {
			top += 2;
			first = false;
		}
	}

	// Java: content.setRect(0, 0, WIDTH, top);
	content->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
	                 static_cast<float>(top));
	// Java: pane.setRect(0, 0, WIDTH, HEIGHT);
	pane->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
	              static_cast<float>(HEIGHT));
}

namespace {

const bool kRegisteredWndDailies =
	SPD_REGISTER_WINDOW(WndDailies::JAVA_NAME, WndDailies);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
