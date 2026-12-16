// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.GameLog.
// See GameLog.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/GameLog.h"

#include <cstddef>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// GLog's line prefixes. GLog is not ported, so the exact Java values are
// mirrored here (GLog.java: POSITIVE = "++ ", NEGATIVE = "-- ",
// WARNING = "** ", HIGHLIGHT = "@@ ", NEW_LINE = "\n"). Delete this block and
// include GLog.h when it lands.
constexpr const char* GLOG_POSITIVE = "++ ";
constexpr const char* GLOG_NEGATIVE = "-- ";
constexpr const char* GLOG_WARNING = "** ";
constexpr const char* GLOG_HIGHLIGHT = "@@ ";
constexpr const char* GLOG_NEW_LINE = "\n";

bool startsWith(const std::string& text, const char* prefix) {
	return text.rfind(prefix, 0) == 0;
}

}  // namespace

std::vector<GameLog::Entry> GameLog::entries;
std::vector<std::string> GameLog::textsToAdd;

GameLog::Entry::Entry(std::string entryText, int entryColor)
    : text(std::move(entryText)), color(entryColor) {}

// Java: public GameLog() (:45-50)
GameLog::GameLog() {
	// TODO: GLog.update.replace(this) -- GLog is not ported.
	recreateLines();
}

// Java: @Override public synchronized void update() (:54-134)
void GameLog::update() {
	if (!textsToAdd.empty()) {
		const int maxLines = SPDSettings::interfaceSize() > 0 ? 5 : 3;
		for (const std::string& rawText : textsToAdd) {
			std::string text = rawText;

			if (length != static_cast<int>(entries.size())) {
				clear();
				recreateLines();
			}

			if (text == GLOG_NEW_LINE) {
				lastEntry = nullptr;
				continue;
			}

			int color = actors::sprites::CharSprite::DEFAULT;
			if (startsWith(text, GLOG_POSITIVE)) {
				text = text.substr(std::string(GLOG_POSITIVE).size());
				color = actors::sprites::CharSprite::POSITIVE;
			} else if (startsWith(text, GLOG_NEGATIVE)) {
				text = text.substr(std::string(GLOG_NEGATIVE).size());
				color = actors::sprites::CharSprite::NEGATIVE;
			} else if (startsWith(text, GLOG_WARNING)) {
				text = text.substr(std::string(GLOG_WARNING).size());
				color = actors::sprites::CharSprite::WARNING;
			} else if (startsWith(text, GLOG_HIGHLIGHT)) {
				text = text.substr(std::string(GLOG_HIGHLIGHT).size());
				color = actors::sprites::CharSprite::NEUTRAL;
			}

			if (lastEntry != nullptr && color == lastColor &&
			    lastEntry->nLines < maxLines) {
				const std::string lastMessage = lastEntry->text();
				lastEntry->text(lastMessage.empty()
				                    ? text
				                    : lastMessage + " " + text);

				entries.back().text = lastEntry->text();
			} else {
				// Java: PixelScene.renderTextBlock( text, 6 ).
				lastEntry = spd::makeRef<RenderedTextBlock>(text, 6);
				lastEntry->hardlight(color);
				lastColor = color;
				add(lastEntry);

				entries.push_back(Entry(text, color));
			}

			if (length > 0) {
				int nLines;
				do {
					nLines = 0;
					for (int i = 0; i < length - 1; i++) {
						nLines += static_cast<RenderedTextBlock*>(
						               members_[static_cast<std::size_t>(i)]
						                   .get())
						               ->nLines;
					}

					if (nLines > maxLines) {
						spd::Ref<RenderedTextBlock> r =
						    std::static_pointer_cast<RenderedTextBlock>(
						        members_[0]);
						remove(r);
						r->destroy();

						entries.erase(entries.begin());
					}
				} while (nLines > maxLines);
				if (entries.empty()) {
					lastEntry = nullptr;
				}
			}
		}

		layout();
		textsToAdd.clear();
	}

	watabou::noosa::ui::Component::update();
}

// Java: private synchronized void recreateLines() (:136-142)
void GameLog::recreateLines() {
	for (const Entry& entry : entries) {
		lastEntry = spd::makeRef<RenderedTextBlock>(entry.text, 6);
		lastEntry->hardlight(lastColor = entry.color);
		add(lastEntry);
	}
}

// Java: public synchronized void newLine() (:144-146)
void GameLog::newLine() { lastEntry = nullptr; }

// Java: @Override public boolean onSignal( String text ) (:148-154)
bool GameLog::onSignal(const std::string& text) {
	textsToAdd.push_back(text);
	return false;
}

// Java: @Override protected void layout() (:156-166)
void GameLog::layout() {
	float pos = y_;
	for (int i = length - 1; i >= 0; i--) {
		RenderedTextBlock* entry = static_cast<RenderedTextBlock*>(
		    members_[static_cast<std::size_t>(i)].get());
		entry->setHightlighting(false);
		entry->maxWidth(static_cast<int>(width_));
		entry->setPos(x_, pos - entry->height());
		pos -= entry->height() + 2;
	}
}

// Java: public static void wipe() (:177-182)
void GameLog::wipe() {
	entries.clear();
	textsToAdd.clear();
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
