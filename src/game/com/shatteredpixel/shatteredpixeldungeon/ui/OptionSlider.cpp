// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.OptionSlider
// (SPN v4.0.3). See OptionSlider.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/OptionSlider.h"

#include <cstdint>

// java_math.h uses spd::String in its declarations but does not include
// java_string.h itself, so the declaration must come first.
#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// Java: the track and the ticks are both 0xFF222222.
constexpr uint32_t COLOR_TRACK = 0xFF222222u;

}  // namespace

// Java's anonymous PointerArea inside createChildren(). It maps the pointer
// position onto the knob and commits the nearest tick to selectedVal on
// release.
class OptionSlider::SliderArea : public watabou::noosa::PointerArea {
public:
	explicit SliderArea(OptionSlider* owner)
	    : PointerArea(0.0f, 0.0f, 0.0f, 0.0f), owner_(owner) {}

protected:
	void onPointerDown(
	    const spd::Ref<watabou::input::PointerEvent>& event) override;
	void onPointerUp(
	    const spd::Ref<watabou::input::PointerEvent>& event) override;
	void onDrag(const spd::Ref<watabou::input::PointerEvent>& event) override;

private:
	// The three Java handlers repeat the same gate() expression; one helper
	// keeps them identical.
	void moveNodeTo(const spd::Ref<watabou::input::PointerEvent>& event);

	OptionSlider* owner_ = nullptr;
	bool pressed = false;
};

void OptionSlider::SliderArea::moveNodeTo(
    const spd::Ref<watabou::input::PointerEvent>& event) {
	if (owner_ == nullptr || !event) return;
	watabou::noosa::Camera* cam = camera();
	if (cam == nullptr) return;

	const watabou::utils::PointF p = cam->screenToCamera(
	    spd::Math::toInt(event->current.x), spd::Math::toInt(event->current.y));

	// Java:
	//   sliderNode.x = GameMath.gate( sliderBG.x-2, p.x - sliderNode.width()/2,
	//                                 sliderBG.x + sliderBG.width()-2 );
	owner_->sliderNode->x = watabou::utils::GameMath::gate(
	    owner_->sliderBG->x - 2.0f,
	    p.x - owner_->sliderNode->widthScaled() / 2.0f,
	    owner_->sliderBG->x + owner_->sliderBG->widthScaled() - 2.0f);
}

void OptionSlider::SliderArea::onPointerDown(
    const spd::Ref<watabou::input::PointerEvent>& event) {
	if (owner_ == nullptr) return;
	pressed = true;
	moveNodeTo(event);
	owner_->sliderNode->brightness(1.5f);
	// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
}

void OptionSlider::SliderArea::onPointerUp(
    const spd::Ref<watabou::input::PointerEvent>& event) {
	if (owner_ == nullptr || !pressed || !owner_->sliderNode) return;

	moveNodeTo(event);
	owner_->sliderNode->resetColor();

	// Sets the selected value.
	owner_->selectedVal =
	    owner_->minVal +
	    spd::Math::round((owner_->sliderNode->x - owner_->x_) /
	                     owner_->tickDist);
	owner_->sliderNode->x =
	    owner_->x_ +
	    owner_->tickDist * static_cast<float>(owner_->selectedVal - owner_->minVal) +
	    0.5f;
	scenes::PixelScene::align(owner_->sliderNode.get());
	owner_->onChange();
	pressed = false;
}

void OptionSlider::SliderArea::onDrag(
    const spd::Ref<watabou::input::PointerEvent>& event) {
	if (owner_ == nullptr || !pressed) return;
	moveNodeTo(event);
}

OptionSlider::OptionSlider(const std::string& titleText,
                           const std::string& minText, const std::string& maxText,
                           int minValue, int maxValue)
    : minVal(minValue), maxVal(maxValue) {
	initialTitle_ = titleText;
	initialMin_ = minText;
	initialMax_ = maxText;

	// Shouldn't function if this happens.
	if (minVal > maxVal) {
		minVal = maxVal;
		active = false;
	}
}

// Java: protected void createChildren()
void OptionSlider::createChildren() {
	Component::createChildren();
	if (initialized_) return;
	initialized_ = true;

	BG = Chrome::get(Chrome::Type::RED_BUTTON);
	BG->alpha(0.5f);
	add(BG);

	title = scenes::PixelScene::renderTextBlock(initialTitle_, 9);
	add(title);

	minTxt = scenes::PixelScene::renderTextBlock(initialMin_, 6);
	add(minTxt);

	maxTxt = scenes::PixelScene::renderTextBlock(initialMax_, 6);
	add(maxTxt);

	sliderBG = spd::makeRef<watabou::noosa::ColorBlock>(
	    1.0f, 1.0f, static_cast<int>(COLOR_TRACK));
	add(sliderBG);

	sliderNode = Chrome::get(Chrome::Type::RED_BUTTON);
	sliderNode->size(4.0f, 7.0f);

	pointerArea = spd::makeRef<SliderArea>(this);
	add(pointerArea);

	// Java's constructor body adds these after createChildren() has already
	// run: the ticks first, then the knob, so the knob draws on top.
	for (int i = 0; i < maxVal - minVal + 1; ++i) {
		auto tick = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 9.0f, static_cast<int>(COLOR_TRACK));
		sliderTicks.push_back(tick);
		add(tick);
	}
	add(sliderNode);
}

// Java: protected void layout()
void OptionSlider::layout() {
	// The two-phase construction can call layout() before init(): nothing to
	// place yet.
	if (!title || !minTxt || !maxTxt || !sliderBG || !sliderNode || !BG ||
	    !pointerArea) {
		return;
	}

	if (title->widthScaled() > 0.6f * width()) {
		const std::string titleText = title->text();
		remove(title);
		title = scenes::PixelScene::renderTextBlock("", 6);
		add(title);
		title->text(titleText);
	}

	title->x = x_ + (width() - title->widthScaled()) / 2.0f;
	title->y = y_ + 2.0f;
	scenes::PixelScene::align(title.get());

	sliderBG->y = y_ + height() - 7.0f;
	sliderBG->x = x_ + 2.0f;
	sliderBG->size(width() - 5.0f, 1.0f);
	tickDist = sliderBG->widthScaled() / static_cast<float>(maxVal - minVal);
	for (int i = 0; i < static_cast<int>(sliderTicks.size()); ++i) {
		sliderTicks[static_cast<size_t>(i)]->y = sliderBG->y - 4.0f;
		sliderTicks[static_cast<size_t>(i)]->x =
		    x_ + 2.0f + tickDist * static_cast<float>(i);
		scenes::PixelScene::align(sliderTicks[static_cast<size_t>(i)].get());
	}

	minTxt->x = x_ + 1.0f;
	minTxt->y = sliderBG->y - 5.0f - minTxt->heightScaled();
	scenes::PixelScene::align(minTxt.get());

	maxTxt->x = x_ + width() - maxTxt->widthScaled() - 1.0f;
	// Java (:187) uses minTxt's height for both labels.
	maxTxt->y = sliderBG->y - 5.0f - minTxt->heightScaled();
	scenes::PixelScene::align(maxTxt.get());

	sliderNode->x =
	    x_ + tickDist * static_cast<float>(selectedVal - minVal) + 0.5f;
	sliderNode->y = sliderBG->y - 3.0f;
	scenes::PixelScene::align(sliderNode.get());

	pointerArea->x = x_;
	pointerArea->y = y_;
	pointerArea->width = width();
	pointerArea->height = height();

	BG->size(width(), height());
	BG->x = x_;
	BG->y = y_;
}

int OptionSlider::getSelectedValue() const {
	return selectedVal;
}

// Java: public void setSelectedValue( int val )
void OptionSlider::setSelectedValue(int value) {
	selectedVal = value;
	if (!sliderNode || !sliderBG) return;

	// Java: sliderNode.x = (int)(x + tickDist*(selectedVal-minVal)) + 0.5f;
	sliderNode->x = static_cast<float>(spd::Math::toInt(
	                    x_ + tickDist * static_cast<float>(selectedVal - minVal))) +
	                0.5f;
	sliderNode->y = sliderBG->y - 4.0f;
	scenes::PixelScene::align(sliderNode.get());
}

// Java: public void enable( boolean value )
void OptionSlider::enable(bool value) {
	active = value;
	const float a = value ? 1.0f : 0.3f;
	if (title) title->alpha(a);
	if (minTxt) minTxt->alpha(a);
	if (maxTxt) maxTxt->alpha(a);
	if (sliderNode) sliderNode->alpha(a);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
