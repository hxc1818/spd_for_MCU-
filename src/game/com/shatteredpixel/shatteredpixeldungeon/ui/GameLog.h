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
//   * GLog is not ported, so the constructor cannot run GLog.update.replace(
//     this). GameLog still implements Signal<String>::Listener (onSignal) so
//     the registration is a one-line TODO when GLog lands.
//   * Java calls PixelScene.renderTextBlock(text, 6), which returns
//     RenderedTextBlock. In this tree PixelScene::renderTextBlock returns
//     BitmapText, so the RenderedTextBlock is constructed directly -- the same
//     deviation Toast documents.
//   * Java's `members.get(i)` is Group's protected members_ in the port.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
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
                public watabou::utils::Signal<std::string>::Listener {
public:
	// Java: private static final int MAX_LINES = 3; (:36)
	static constexpr int MAX_LINES = 3;

	GameLog();

	// Java: @Override public synchronized void update() (:54-134)
	void update() override;

	// Java: public synchronized void newLine() (:144-146)
	void newLine();

	// Java: @Override public boolean onSignal( String text ) (:148-154)
	bool onSignal(const std::string& text) override;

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
