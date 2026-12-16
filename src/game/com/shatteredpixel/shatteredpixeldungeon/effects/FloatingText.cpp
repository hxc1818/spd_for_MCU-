// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.FloatingText.
// See FloatingText.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/RectF.h"

#include <algorithm>
#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Char;
using scenes::PixelScene;
using tiles::DungeonTilemap;
using watabou::noosa::BitmapText;
using watabou::noosa::Camera;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::Texture;
using watabou::noosa::TextureFilm;
using watabou::utils::RectF;

const float FloatingText::DISTANCE = static_cast<float>(DungeonTilemap::SIZE);

void FloatingText::setTexture(const spd::Ref<Texture>& icons) {
	assetTexture_ = icons;
}

void FloatingText::setProvider(FloatingTextProvider provider) {
	provider_ = provider;
}

const TextureFilm* FloatingText::iconFilm() {
	if (!iconFilm_) {
		// Java: iconFilm = new TextureFilm( Assets.Effects.TEXT_ICONS, ... )
		// when no host injected a texture first.
		if (assetTexture_ == nullptr) {
			assetTexture_ = Texture::get(Assets::Effects::TEXT_ICONS);
		}
		if (assetTexture_ != nullptr) {
			iconFilm_ = spd::makeRef<TextureFilm>(assetTexture_, ICON_WIDTH,
			                                      ICON_HEIGHT);
		}
	}
	return iconFilm_.get();
}

// Java: public FloatingText() (:136-139)
FloatingText::FloatingText() {
	// Java: super( 9*PixelScene.defaultZoom ); setHightlighting( false );
	// The zoom is undone again in reset(), so the net text size is 9px.
	text_ = spd::makeRef<BitmapText>();
	text_->setPixelSize(9);
	add(text_);
}

// Java: @Override public void update() (:141-166)
void FloatingText::update() {
	Component::update();

	if (timeLeft >= 0) {
		if ((timeLeft -= Game::elapsed) <= 0) {
			kill();
		} else {
			float p = timeLeft / LIFESPAN;
			alpha(p > 0.5f ? 1 : p * 2);

			float yMove = (DISTANCE / LIFESPAN) * Game::elapsed;
			// Java moves the block and every RenderedText word; the port's
			// single BitmapText child is repositioned by layout().
			setPos(left(), top() - yMove);

			if (icon != nullptr) {
				// icon.y moves with the component through layout().
				icon->alpha(p > 0.5f ? 1 : p * 2);
			}
		}
	}
}

// Java: @Override protected synchronized void layout() (:168-180)
void FloatingText::layout() {
	Component::layout();

	// The BitmapText child measured itself when text() was called.
	width_ = text_->width;
	height_ = text_->height;

	if (icon != nullptr) {
		if (iconLeft) {
			icon->x = left();
		} else {
			// Java: left() + width() - icon.width(); width() includes the icon,
			// which cancels the icon width down to the text width.
			icon->x = left() + text_->width - 0.5f;
		}
		icon->y = top();
		if (Camera::main) {
			icon->x = PixelScene::align(Camera::main.get(), icon->x);
			icon->y = PixelScene::align(Camera::main.get(), icon->y);
		}
	}
}

// Java: @Override public float width() (:182-188)
// SHADOWS Component::width() -- see the header note.
float FloatingText::width() const {
	float result = Component::width();
	if (icon != nullptr) {
		result += icon->width - 0.5f;
	}
	return result;
}

// Java: @Override public void kill() (:190-200)
void FloatingText::kill() {
	if (key != -1) {
		auto* stack = stacks.find(key);
		if (stack != nullptr) {
			auto it = std::find(stack->begin(), stack->end(), this);
			if (it != stack->end()) {
				stack->erase(it);
			}
		}
		key = -1;
	}
	Group::kill();
}

// Java: @Override public void destroy() (:202-206)
void FloatingText::destroy() {
	kill();
	Group::destroy();
}

// Java: public void reset( float x, float y, String text, int color,
//                         int iconIdx, boolean left ) (:208-239)
void FloatingText::reset(float x, float y, const std::string& textValue,
                         int color, int iconIdx, bool left) {
	revive();

	// Java: zoom( 1 / (float)PixelScene.defaultZoom ); -- the net size stays
	// 9px, pinned in the constructor.

	text_->text(textValue);
	text_->hardlight(color);

	if (iconIdx != NO_ICON) {
		const TextureFilm* film = iconFilm();
		icon = spd::makeRef<Image>(assetTexture_);
		if (film != nullptr) {
			const RectF* iconFrame = film->get(iconIdx);
			if (iconFrame != nullptr) {
				icon->frame(*iconFrame);
			}
		}
		add(icon);
		iconLeft = left;
		// Java: if (iconLeft) align( RIGHT_ALIGN ); -- BitmapText has no
		// alignment mode; layout() places the icon on the requested side.
	} else {
		icon = nullptr;
	}

	width_ = text_->width;
	height_ = text_->height;

	float px = x - width() / 2;
	float py = y - height();
	if (Camera::main) {
		px = PixelScene::align(Camera::main.get(), px);
		py = PixelScene::align(Camera::main.get(), py);
	}
	setPos(px, py);

	timeLeft = LIFESPAN;
}

// Java: public static void show( float x, float y, String text, int color )
// (:243-245)
void FloatingText::show(float x, float y, const std::string& textValue,
                        int color) {
	show(x, y, -1, textValue, color, -1, false);
}

// Java: public static void show( float x, float y, int key, String text,
//                                int color ) (:247-249)
void FloatingText::show(float x, float y, int key,
                        const std::string& textValue, int color) {
	show(x, y, key, textValue, color, -1, false);
}

// Java: public static void show( float x, float y, int key, String text,
//                                int color, int iconIdx, boolean left )
// (:251-261)
void FloatingText::show(float x, float y, int key,
                        const std::string& textValue, int color, int iconIdx,
                        bool left) {
	// Java posts this to the render thread; the port is single-threaded, so it
	// runs inline (same decision as Actor's thread protocol).
	if (provider_ == nullptr) {
		return;
	}
	spd::Ref<FloatingText> txt = provider_();
	if (txt != nullptr) {
		txt->reset(x, y, textValue, color, iconIdx, left);
		if (key != -1) push(*txt, key);
	}
}

// Java: private static void push( FloatingText txt, int key ) (:263-305)
void FloatingText::push(FloatingText& txt, int key) {
	txt.key = key;

	std::vector<FloatingText*>* stack = stacks.find(key);
	if (stack == nullptr) {
		stacks.put(key, std::vector<FloatingText*>());
		stack = stacks.find(key);
	}

	if (!stack->empty()) {
		FloatingText* below = &txt;
		int aboveIndex = static_cast<int>(stack->size()) - 1;
		int numBelow = 0;
		while (aboveIndex >= 0) {
			numBelow++;
			FloatingText* above = (*stack)[static_cast<size_t>(aboveIndex)];
			if (above->bottom() + 4 > below->top()) {
				above->setPos(above->left(),
				              below->top() - above->height() - 4);

				// reduce remaining time on texts being nudged up, to prevent
				// spam
				above->timeLeft =
				    std::min(above->timeLeft,
				             LIFESPAN - (static_cast<float>(numBelow) / 5.0f));
				above->timeLeft = std::max(above->timeLeft, 0.0f);

				below = above;
				aboveIndex--;
			} else {
				break;
			}
		}
	}

	stack->push_back(&txt);
}

// Java: public static int getHitReasonIcon( Char attacker, float accRoll,
//     Char defender, float defRoll ) (:309-...)
int FloatingText::getHitReasonIcon(Char& attacker, float accRoll,
                                  Char& defender, float defRoll) {
	// Guaranteed-hit interactions that need only ported Char state.
	if (defRoll == 0 &&
	    defender.buff(
	        "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	        "GuidingLight$Illuminated") != nullptr) {
		return HIT_BLS;
	}
	if (accRoll == static_cast<float>(Char::INFINITE_ACCURACY) &&
	    attacker.invisible > 0) {
		return HIT_SUPR;
	}

	// The remaining checks (Mob.surprisedBy, weapon/armor/ring/talent/buff
	// modifiers) need the unported combat and gear layers; Java's no-icon
	// value is returned. See the header note.
	return -1;
}

// Java: public static int getMissReasonIcon( Char attacker, float accRoll,
//     Char defender, float defRoll )
int FloatingText::getMissReasonIcon(Char& attacker, float accRoll,
                                    Char& defender, float defRoll) {
	(void)attacker;
	(void)accRoll;

	// Guaranteed dodge that needs only ported Char state.
	if (defRoll == static_cast<float>(Char::INFINITE_EVASION) &&
	    defender.buff(
	        "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	        "LiquidAgilEVATracker") != nullptr) {
		return MISS_LIQ;
	}

	// See getHitReasonIcon: the modifier tables are unported.
	return -1;
}

// Applies Java's inherited alpha to the children of this Component.
void FloatingText::alpha(float value) {
	text_->alpha(value);
	if (icon != nullptr) {
		icon->alpha(value);
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
