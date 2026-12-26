// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndScoreBreakdown.
// See WndScoreBreakdown.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndScoreBreakdown.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/noosa/BitmapText.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

const messages::MessageClass WND_SCORE_BREAKDOWN = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndScoreBreakdown",
    nullptr};

// Java: NumberFormat.getInstance(Messages.locale()).format(value).
// NumberFormat is not ported; this groups with the English ',' separator.
std::string formatNumber(int value) {
	std::string digits = std::to_string(value < 0 ? -value : value);
	std::string out;
	int count = 0;
	for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
		if (count == 3) {
			out.push_back(',');
			count = 0;
		}
		out.push_back(*it);
		++count;
	}
	if (value < 0) out.push_back('-');
	return std::string(out.rbegin(), out.rend());
}

}  // namespace

WndScoreBreakdown::WndScoreBreakdown() : Window() {
	// Java: IconTitle title = new IconTitle( Icons.get(Icons.INFO),
	//                                       Messages.get(this, "title") );
	spd::Ref<IconTitle> title = spd::makeRef<IconTitle>(
	    ui::get(ui::Icons::INFO),
	    messages::Messages::get(&WND_SCORE_BREAKDOWN, "title").str());
	title->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 16.0f);
	add(title);

	float pos = title->bottom() + 2.0f;

	if (Dungeon::initialVersion > ShatteredPixelDungeon::v1_2_3) {
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "progress_title")
		                   .str(),
		               formatNumber(Statistics::progressScore), pos,
		               Statistics::progressScore >= 50000);
		pos = addInfo(*this,
		              messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                      "progress_desc")
		                  .str(),
		              pos);
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "treasure_title")
		                   .str(),
		               formatNumber(Statistics::treasureScore), pos,
		               Statistics::treasureScore >= 20000);
		pos = addInfo(*this,
		              messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                      "treasure_desc")
		                  .str(),
		              pos);
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "explore_title")
		                   .str(),
		               formatNumber(Statistics::exploreScore), pos,
		               Statistics::exploreScore >= 20000);
		pos = addInfo(*this,
		              messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                      "explore_desc")
		                  .str(),
		              pos);
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "bosses_title")
		                   .str(),
		               formatNumber(Statistics::totalBossScore), pos,
		               Statistics::totalBossScore >= 15000);
		pos = addInfo(*this,
		              messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                      "bosses_desc")
		                  .str(),
		              pos);
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "quests_title")
		                   .str(),
		               formatNumber(Statistics::totalQuestScore), pos,
		               Statistics::totalQuestScore >= 10000);
		pos = addInfo(*this,
		              messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                      "quests_desc")
		                  .str(),
		              pos);
	} else {
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "progress_title")
		                   .str(),
		               formatNumber(Statistics::progressScore), pos,
		               Statistics::progressScore >= 78000);
		pos = addInfo(*this,
		              messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                      "progress_desc")
		                  .str(),
		              pos);
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "treasure_title")
		                   .str(),
		               formatNumber(Statistics::treasureScore), pos,
		               Statistics::treasureScore >= 30000);
		pos = addInfo(*this,
		              messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                      "treasure_desc_old")
		                  .str(),
		              pos);
	}

	if (Statistics::winMultiplier > 1.0f) {
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "win_multiplier")
		                   .str(),
		               messages::Messages::decimalFormat(
		                   "#.##", static_cast<double>(
		                               Statistics::winMultiplier))
		                       .str() +
		                   "x",
		               pos, false);
	}
	if (Statistics::chalMultiplier > 1.0f) {
		pos = statSlot(*this,
		               messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                       "challenge_multiplier")
		                   .str(),
		               messages::Messages::decimalFormat(
		                   "#.##", static_cast<double>(
		                               Statistics::chalMultiplier))
		                       .str() +
		                   "x",
		               pos, false);
	}
	pos = statSlot(*this,
	               messages::Messages::get(&WND_SCORE_BREAKDOWN, "total")
	                   .str(),
	               formatNumber(Statistics::totalScore), pos, false);

	if (Dungeon::initialVersion <= ShatteredPixelDungeon::v1_2_3) {
		pos = addInfo(*this,
		              messages::Messages::get(&WND_SCORE_BREAKDOWN,
		                                      "old_score_desc")
		                  .str(),
		              pos);
	}

	resize(WIDTH, static_cast<int>(pos));
}

float WndScoreBreakdown::statSlot(watabou::noosa::Group& parent,
                                  const std::string& label,
                                  const std::string& value, float pos,
                                  bool highlight) {
	spd::Ref<watabou::noosa::BitmapText> txt =
	    scenes::PixelScene::renderTextBlock(label, 7);
	if (highlight) txt->hardlight(ui::Window::TITLE_COLOR);
	txt->x = 0.0f;
	txt->y = pos;
	parent.add(txt);

	txt = scenes::PixelScene::renderTextBlock(value, 7);
	if (highlight) txt->hardlight(ui::Window::TITLE_COLOR);
	txt->x = static_cast<float>(WIDTH) * 0.7f;
	txt->y = pos;
	scenes::PixelScene::align(txt.get());
	parent.add(txt);

	return pos + static_cast<float>(GAP) + txt->heightScaled();
}

float WndScoreBreakdown::addInfo(watabou::noosa::Group& parent,
                                 const std::string& info, float pos) {
	spd::Ref<watabou::noosa::BitmapText> txt =
	    scenes::PixelScene::renderTextBlock(info, 5);
	txt->maxWidth(scenes::PixelScene::wrapWidth(*txt, WIDTH));
	txt->hardlight(0x999999);
	txt->x = 0.0f;
	txt->y = pos - 2.0f;
	parent.add(txt);

	return pos - 2.0f + static_cast<float>(GAP) + txt->heightScaled();
}

namespace {

const bool kRegisteredWndScoreBreakdown =
	SPD_REGISTER_WINDOW(WndScoreBreakdown::JAVA_NAME, WndScoreBreakdown);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
