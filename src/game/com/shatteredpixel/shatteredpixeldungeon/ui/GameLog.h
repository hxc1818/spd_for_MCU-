// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.GameLog
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   GameLog.java
//
// WHAT THIS IS: the three-to-five-line message log at the bottom of the game
// screen. GLog.update (a Signal<String>) feeds it lines; consecutive lines of
// the same colour are merged while they still fit, the oldest lines are
// dropped once the total exceeds the limit, and layout() stacks the lines
// bottom-up.
//
// PORT NOTES
//   * GLog is ported (utils/GLog.h) and its static Signal<spd::String> update
//     is the real message bus. Java's `GLog.update.replace(this)` cannot be
//     written literally: Signal stores Ref<Listener> and a C++ constructor has
//     no shared_ptr to itself. The constructor therefore installs a small
//     forwarding listener (defined in the .cpp) that holds `this`; replace()
//     keeps Java's "exactly one listener" semantics. The destructor removes it
//     so a destroyed log never dangles on the signal.
//   * GLog dispatches spd::String (the port's java.lang.String); GameLog keeps
//     std::string internally and converts in onSignal().
//   * Java calls PixelScene.renderTextBlock(text, 6), which returns
//     RenderedTextBlock. In this tree PixelScene::renderTextBlock returns
//     BitmapText, so the RenderedTextBlock is constructed directly -- the same
//     deviation Toast documents.
//   * Java's `members.get(i)` is Group's protected members_ in the port.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/Signal.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class GameLog : public watabou::noosa::ui::Component,
                public watabou::utils::Signal<spd::String>::Listener {
public:
	// Java: private static final int MAX_LINES = 3; (:36)
	static constexpr int MAX_LINES = 3;

	GameLog();

	// Java has no explicit destroy(); the port removes the forwarding listener
	// so a destroyed log can never be called through the static signal.
	~GameLog() override;

	// Java: @Override public synchronized void update() (:54-134)
	void update() override;

	// Java: public synchronized void newLine() (:144-146)
	void newLine();

	// Java: @Override public boolean onSignal( String text ) (:148-154)
	bool onSignal(const spd::String& text) override;

	// Java: public static void wipe() (:177-182)
	static void wipe();

protected:
	// Java: @Override protected void layout() (:156-166)
	void layout() override;

private:
	// Java: private static class Entry (:168-175)
	struct Entry {
		std::string text;
		int color;
		Entry(std::string text, int color);
	};

	// Java: private synchronized void recreateLines() (:136-142)
	void recreateLines();

	// Java: private RenderedTextBlock lastEntry; (:40)
	spd::Ref<RenderedTextBlock> lastEntry;
	// Java: private int lastColor; (:41)
	int lastColor = 0;

	// Java: private static ArrayList<Entry> entries (:43)
	static std::vector<Entry> entries;
	// Java: private static ArrayList<String> textsToAdd (:52)
	static std::vector<std::string> textsToAdd;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
