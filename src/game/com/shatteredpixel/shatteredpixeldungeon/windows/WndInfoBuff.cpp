// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoBuff.
// See WndInfoBuff.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoBuff.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: private static final float GAP = 2; private static final int WIDTH = 120;
namespace {
constexpr float GAP = 2.0f;
constexpr int WIDTH = 120;
}  // namespace

// Java: public WndInfoBuff(Buff buff)
WndInfoBuff::WndInfoBuff(actors::buffs::Buff& buff) : Window() {
	// Java: IconTitle titlebar = new IconTitle();
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();

	// Java: Image buffIcon = new BuffIcon( buff, true );
	spd::Ref<watabou::noosa::Image> buffIcon =
	    spd::makeRef<ui::BuffIcon>(buff, true);

	// Java: titlebar.icon( buffIcon );
	titlebar->icon(buffIcon);
	// Java: titlebar.label( Messages.titleCase(buff.name()),
	//                       Window.TITLE_COLOR );
	titlebar->label(messages::Messages::titleCase(buff.name()).str(),
	                TITLE_COLOR);
	// Java: titlebar.setRect( 0, 0, WIDTH, 0 );
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	// Java: RenderedTextBlock txtInfo =
	//           PixelScene.renderTextBlock(buff.desc(), 6);
	spd::Ref<ui::RenderedTextBlock> txtInfo =
	    spd::makeRef<ui::RenderedTextBlock>(buff.desc().str(), 6);
	// Java: txtInfo.maxWidth(WIDTH);
	txtInfo->maxWidth(WIDTH);
	// Java: txtInfo.setPos(titlebar.left(), titlebar.bottom() + 2*GAP);
	txtInfo->setPos(titlebar->left(), titlebar->bottom() + 2.0f * GAP);
	add(txtInfo);

	// Java: resize( WIDTH, (int)txtInfo.bottom() + 2 );
	resize(WIDTH, static_cast<int>(txtInfo->bottom()) + 2);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
