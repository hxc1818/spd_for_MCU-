// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.IconTitle.
// See IconTitle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

IconTitle::IconTitle() {
	init();
}

IconTitle::IconTitle(spd::Ref<items::Item> item) : IconTitle() {
	// Java: ItemSprite icon = new ItemSprite(); icon( icon );
	spd::Ref<sprites::ItemSprite> iconSprite = spd::makeRef<sprites::ItemSprite>();
	icon(iconSprite);

	// Java: label( Messages.titleCase( item.title() ) );
	label(messages::Messages::titleCase(item->title()).str());

	// Java: icon.view( item );
	iconSprite->view(item.get());

	// Java: layout();
	layout();
}

IconTitle::IconTitle(items::Heap& heap) : IconTitle() {
	spd::Ref<sprites::ItemSprite> iconSprite = spd::makeRef<sprites::ItemSprite>();
	icon(iconSprite);

	label(messages::Messages::titleCase(heap.title()).str());

	iconSprite->view(&heap);

	layout();
}

IconTitle::IconTitle(spd::Ref<watabou::noosa::Image> iconArg,
                     const std::string& labelArg)
    : IconTitle() {
	icon(std::move(iconArg));
	label(labelArg);
	layout();
}

// Java: @Override protected void createChildren()
void IconTitle::createChildren() {
	Component::createChildren();
	if (initialized_) return;
	initialized_ = true;

	// Java: imIcon = new Image(); add( imIcon );
	imIcon = spd::makeRef<watabou::noosa::Image>();
	add(imIcon);

	// Java: tfLabel = PixelScene.renderTextBlock( (int)FONT_SIZE );
	//         tfLabel.hardlight( Window.TITLE_COLOR );
	//         tfLabel.setHightlighting(false);
	tfLabel = spd::makeRef<ui::RenderedTextBlock>(FONT_SIZE);
	tfLabel->hardlight(ui::Window::TITLE_COLOR);
	tfLabel->setHightlighting(false);
	add(tfLabel);

	// Java: health = new HealthBar(); add( health );
	healthBar_ = spd::makeRef<ui::HealthBar>();
	add(healthBar_);
}

// Java: @Override protected void layout()
void IconTitle::layout() {
	healthBar_->visible = !std::isnan(healthLvl_);

	// Java: imIcon.x = x + (Math.max(0, 8 - imIcon.width()/2));
	//         imIcon.y = y + (Math.max(0, 8 - imIcon.height()/2));
	imIcon->x = x_ + std::max(0.0f, 8.0f - imIcon->widthScaled() / 2.0f);
	imIcon->y = y_ + std::max(0.0f, 8.0f - imIcon->heightScaled() / 2.0f);
	scenes::PixelScene::align(imIcon.get());

	// Java: int imWidth = (int)Math.max(imIcon.width(), 16);
	//         int imHeight = (int)Math.max(imIcon.height(), 16);
	const int imWidth =
	    static_cast<int>(std::max(imIcon->widthScaled(), 16.0f));
	const int imHeight =
	    static_cast<int>(std::max(imIcon->heightScaled(), 16.0f));

	// Java: tfLabel.maxWidth((int)(width - (imWidth + GAP)));
	tfLabel->maxWidth(static_cast<int>(width_ -
	                                  (static_cast<float>(imWidth) + GAP)));
	// Java: tfLabel.setPos(x + imWidth + GAP,
	//         imHeight > tfLabel.height() ? y +(imHeight - tfLabel.height()) / 2
	//                                     : y);
	const float labelY =
	    static_cast<float>(imHeight) > tfLabel->height()
	        ? y_ + (static_cast<float>(imHeight) - tfLabel->height()) / 2.0f
	        : y_;
	tfLabel->setPos(x_ + static_cast<float>(imWidth) + GAP, labelY);
	scenes::PixelScene::align(tfLabel.get());

	// Java: if (health.visible) {
	//           health.setRect( tfLabel.left(), tfLabel.bottom(),
	//                           tfLabel.maxWidth(), 0 );
	//           height = Math.max( imHeight, health.bottom() );
	//       } else {
	//           height = Math.max( imHeight, tfLabel.height() );
	//       }
	if (healthBar_->visible) {
		healthBar_->setRect(tfLabel->left(), tfLabel->bottom(),
		                static_cast<float>(tfLabel->maxWidth()), 0.0f);
		height_ = std::max(static_cast<float>(imHeight), healthBar_->bottom());
	} else {
		height_ = std::max(static_cast<float>(imHeight), tfLabel->height());
	}
}

// Java: public float reqWidth()
float IconTitle::reqWidth() const {
	return imIcon->widthScaled() + tfLabel->width() + GAP;
}

// Java: public void icon( Image icon )
void IconTitle::icon(spd::Ref<watabou::noosa::Image> iconArg) {
	if (iconArg != nullptr) {
		remove(imIcon);
		imIcon = std::move(iconArg);
		add(imIcon);
	}
}

// Java: public void label( String label )
void IconTitle::label(const std::string& labelArg) {
	tfLabel->text(labelArg);
}

// Java: public void label( String label, int color )
void IconTitle::label(const std::string& labelArg, int color) {
	tfLabel->text(labelArg);
	tfLabel->hardlight(color);
}

void IconTitle::invertLabel() {
	tfLabel->invert();
}

// Java: public void color( int color )
void IconTitle::color(int color) {
	tfLabel->hardlight(color);
}

// Java: public float alpha()
float IconTitle::alpha() const {
	return imIcon->alpha();
}

// Java: public void alpha( float value )
void IconTitle::alpha(float value) {
	tfLabel->alpha(value);
	imIcon->alpha(value);
}

// Java: public void health( float value )
void IconTitle::health(float value) {
	healthLvl_ = value;
	healthBar_->level(value);
	layout();
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
