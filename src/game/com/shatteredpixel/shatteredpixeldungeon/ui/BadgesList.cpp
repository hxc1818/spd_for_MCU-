// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BadgesList.
// See BadgesList.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BadgesList.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBadge.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: private class ListItem extends Component (:81-129)
class BadgesList::ListItem : public watabou::noosa::ui::Component {
public:
	// Java: private static final float HEIGHT = 18;
	// Java's outer class reads it; C++ has no enclosing-class access to a
	// nested class's private members, so it stays public here.
	static constexpr float HEIGHT = 18;

	static spd::Ref<ListItem> create(Badges::Badge badge) {
		auto item = spd::makeRef<ListItem>(badge);
		item->init();
		return item;
	}

	// Java: public ListItem( Badges.Badge badge )
	explicit ListItem(Badges::Badge badgeArg) : badge(badgeArg) {}

	// Java: public boolean onClick( float x, float y )
	bool onClick(float x, float y) {
		if (inside(x, y)) {
			// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK, 0.7f, 0.7f,
			// 1.2f ). The C++ Sample has one volume, not left/right, so the
			// shared 0.7 becomes the volume and 1.2 the pitch.
			watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK,
			                                       0.7f, 1.2f);
			// Java: Game.scene().addToFront( new WndBadge( badge, true ) ).
			scenes::GameScene::show(
			    spd::makeRef<windows::WndBadge>(badge, true));
			return true;
		}
		return false;
	}

protected:
	// Java: @Override protected void createChildren()
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();
		if (listItemInitialized_) return;
		listItemInitialized_ = true;

		icon = spd::makeRef<watabou::noosa::Image>();
		add(icon);

		label = spd::makeRef<RenderedTextBlock>(6);
		add(label);

		// Java constructor tail: icon.copy( BadgeBanner.image( badge.image ) );
		//                           label.text( badge.title() );
		icon->copy(*effects::BadgeBanner::image(Badges::badgeImage(badge)));
		label->text(Badges::badgeTitle(badge).str());
	}

	// Java: @Override protected void layout()
	void layout() override {
		watabou::noosa::ui::Component::layout();

		icon->x = x_;
		icon->y = y_ + (height_ - icon->height) / 2.0f;
		scenes::PixelScene::align(icon.get());

		label->setPos(icon->x + icon->width + 2,
		              y_ + (height_ - label->height()) / 2.0f);
		scenes::PixelScene::align(label.get());
	}

private:
	// Java: private Badges.Badge badge; private Image icon;
	//         private RenderedTextBlock label;
	Badges::Badge badge;
	spd::Ref<watabou::noosa::Image> icon;
	spd::Ref<RenderedTextBlock> label;
	bool listItemInitialized_ = false;
};

// Java: public BadgesList( boolean global )
BadgesList::BadgesList(bool global)
    : ScrollPane(spd::makeRef<watabou::noosa::ui::Component>()) {
	for (Badges::Badge badge : Badges::filterReplacedBadges(global)) {
		if (Badges::badgeType(badge) == Badges::BadgeType::HIDDEN) {
			continue;
		}

		spd::Ref<ListItem> item = ListItem::create(badge);
		content_->add(item);
		items.add(item);
	}
}

spd::Ref<BadgesList> BadgesList::create(bool global) {
	auto list = spd::makeRef<BadgesList>(global);
	list->init();
	return list;
}

// Java: @Override protected void layout()
void BadgesList::layout() {
	float pos = 0;

	const int size = items.size();
	for (int i = 0; i < size; i++) {
		items.get(i)->setRect(0, pos, width_, ListItem::HEIGHT);
		pos += ListItem::HEIGHT;
	}

	content_->setSize(width_, pos);

	ScrollPane::layout();
}

// Java: @Override public void onClick( float x, float y )
void BadgesList::onClick(float x, float y) {
	const int size = items.size();
	for (int i = 0; i < size; i++) {
		if (items.get(i)->onClick(x, y)) {
			break;
		}
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
