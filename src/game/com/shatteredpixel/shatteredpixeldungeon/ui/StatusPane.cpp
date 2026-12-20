// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.StatusPane.
// See StatusPane.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CircleArc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHero.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// No RTTI: Messages.get only needs a Java Class's binary name and superclass.
// WndKeyBindings extends ui.Window, which is the only link the lookup needs.
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", nullptr};
const messages::MessageClass kWndKeyBindingsClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings",
    &kWindowClass};

// Java: TextureCache.get( Assets.Interfaces.STATUS ). The real 128x128 sheet
// loads through BitmapCache when the HAL asset loader is installed; the
// placeholder of exactly that size keeps every Java source rect valid
// headlessly.
const spd::Ref<watabou::noosa::Texture>& statusAtlas() {
	static spd::Ref<watabou::noosa::Texture> atlas =
	    watabou::noosa::Texture::get(Assets::Interfaces::STATUS);
	if (atlas != nullptr) return atlas;
	static spd::Ref<watabou::noosa::Texture> fallback =
	    spd::makeRef<watabou::noosa::Texture>(
	        spd::makeRef<watabou::noosa::Bitmap>(128, 128, 0xFF808080u));
	return fallback;
}

// Java: private static final int[] warningColors = new int[]{0x660000,
// 0xCC0000, 0x660000}; (:317)
const std::vector<int> warningColors = {0x660000, 0xCC0000, 0x660000};

}  // namespace

// Java's first anonymous Button (:111-141): the avatar portrait area. It also
// carries the HERO_INFO key action and the hover text.
class StatusPane::HeroInfoButton : public Button {
public:
	explicit HeroInfoButton(StatusPane* owner) : owner_(owner) {}

protected:
	void onPointerDown() override {
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
		if (owner_->bg) owner_->bg->brightness(1.2f);
		if (owner_->heroPaneCutout) owner_->heroPaneCutout->brightness(1.2f);
	}

	void onPointerUp() override {
		if (owner_->bg) owner_->bg->resetColor();
		if (owner_->heroPaneCutout) owner_->heroPaneCutout->resetColor();
	}

	void onClick() override {
		if (Dungeon::hero != nullptr && Dungeon::hero->sprite != nullptr &&
		    watabou::noosa::Camera::main) {
			watabou::noosa::Camera::main->panTo(
			    Dungeon::hero->sprite->center(), 5.0f);
		}
		// Java opens WndHero unconditionally; the port guards the hero because
		// the window's tabs read Dungeon.hero.
		if (Dungeon::hero != nullptr) {
			scenes::GameScene::show(
			    scenes::PixelScene::makeRestorableWindow<windows::WndHero>());
		}
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::HERO_INFO();
	}

	// Java: @Override protected String hoverText() (:137-139).
	std::string hoverText() override {
		return messages::Messages::titleCase(
		           messages::Messages::get(&kWndKeyBindingsClass, "hero_info"))
		    .str();
	}

private:
	StatusPane* owner_;
};

// Java's second anonymous Button (:169-189): the same portrait behaviour laid
// over the HP bar, without the key action or hover text.
class StatusPane::HeroInfoOnBarButton : public Button {
public:
	explicit HeroInfoOnBarButton(StatusPane* owner) : owner_(owner) {}

protected:
	void onPointerDown() override {
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
		if (owner_->bg) owner_->bg->brightness(1.2f);
		if (owner_->heroPaneCutout) owner_->heroPaneCutout->brightness(1.2f);
	}

	void onPointerUp() override {
		if (owner_->bg) owner_->bg->resetColor();
		if (owner_->heroPaneCutout) owner_->heroPaneCutout->resetColor();
	}

	void onClick() override {
		if (Dungeon::hero != nullptr && Dungeon::hero->sprite != nullptr &&
		    watabou::noosa::Camera::main) {
			watabou::noosa::Camera::main->panTo(
			    Dungeon::hero->sprite->center(), 5.0f);
		}
		// Same WndHero open as HeroInfoButton::onClick.
		if (Dungeon::hero != nullptr) {
			scenes::GameScene::show(
			    scenes::PixelScene::makeRestorableWindow<windows::WndHero>());
		}
	}

private:
	StatusPane* owner_;
};

// Java: public StatusPane( boolean large ) (:92-213)
StatusPane::StatusPane(bool large) : large(large) {
	const spd::Ref<watabou::noosa::Texture>& asset = statusAtlas();

	if (large) {
		bg = spd::makeRef<watabou::noosa::NinePatch>(asset, 0, 64, 41, 39, 33,
		                                            0, 4, 0);
	} else {
		bg = spd::makeRef<watabou::noosa::NinePatch>(asset, 0, 0, 82, 38, 32,
		                                            0, 5, 0);
	}
	add(bg);

	heroPaneCutout =
	    spd::makeRef<watabou::noosa::NinePatch>(asset, 0, 0, 5, 36, 4, 0, 0, 0);
	heroPaneCutout->visible = false;
	add(heroPaneCutout);

	hpCutout = spd::makeRef<watabou::noosa::Image>(asset, 90, 0, 12, 9);
	hpCutout->visible = false;
	add(hpCutout);

	heroInfo = spd::makeRef<HeroInfoButton>(this);
	heroInfo->init();
	add(heroInfo);

	// Java NPEs without a hero; outside a run the port shows an empty image.
	if (Dungeon::hero != nullptr) {
		// HeroSprite lives in actors::sprites (the port keeps Char::sprite's
		// declared type, see HeroSprite.h).
		avatar = actors::sprites::HeroSprite::avatar(*Dungeon::hero);
	} else {
		avatar = spd::makeRef<watabou::noosa::Image>();
	}
	add(avatar);

	talentBlink = 0.0f;

	// Java NPEs without a level. Compass's constructor resolves the cell's
	// world position (which refuses loudly with no Dungeon.level), so the
	// compass only exists inside a run; layout()/alpha() guard the null.
	if (Dungeon::level != nullptr) {
		const int compassCell = Statistics::amuletObtained
		                            ? Dungeon::level->entrance()
		                            : Dungeon::level->exit();
		compass = spd::makeRef<Compass>(compassCell);
		add(compass);
	}

	if (large) {
		shieldHP = spd::makeRef<watabou::noosa::Image>(asset, 0, 112, 128, 9);
	} else {
		shieldHP = spd::makeRef<watabou::noosa::Image>(asset, 0, 44, 50, 4);
	}
	add(shieldHP);

	if (large) {
		hp = spd::makeRef<watabou::noosa::Image>(asset, 0, 103, 128, 9);
	} else {
		hp = spd::makeRef<watabou::noosa::Image>(asset, 0, 40, 50, 4);
	}
	add(hp);

	if (large) {
		Dot = spd::makeRef<watabou::noosa::Image>(asset, 0, 103, 128, 9);
	} else {
		Dot = spd::makeRef<watabou::noosa::Image>(asset, 0, 40, 50, 4);
	}
	Dot->hardlight(0, 0, 0);
	Dot->alpha(0.25f);
	add(Dot);

	hpText = spd::makeRef<watabou::noosa::BitmapText>();
	hpText->alpha(0.6f);
	add(hpText);

	heroInfoOnBar = spd::makeRef<HeroInfoOnBarButton>(this);
	heroInfoOnBar->init();
	add(heroInfoOnBar);

	if (large) {
		exp = spd::makeRef<watabou::noosa::Image>(asset, 0, 121, 128, 7);
	} else {
		exp = spd::makeRef<watabou::noosa::Image>(asset, 0, 48, 17, 4);
	}
	add(exp);

	expText = spd::makeRef<watabou::noosa::BitmapText>();
	expText->hardlight(0xFFFFAA);
	expText->alpha(0.6f);
	add(expText);

	level = spd::makeRef<watabou::noosa::BitmapText>();
	level->hardlight(0xFFFFAA);
	add(level);

	// Java passes Dungeon.hero; BuffIndicator stores the Ref.
	buffs = spd::makeRef<BuffIndicator>(Dungeon::hero, large);
	add(buffs);

	busy = spd::makeRef<BusyIndicator>();
	add(busy);

	counter = spd::makeRef<effects::CircleArc>(18, 4.25f);
	counter->color(0x808080, true);
	counter->show(*this, *busy, 0.0f);
}

// Port-only test view, see StatusPane.h.
StatusPane::Bars StatusPane::bars() const {
	return Bars{hp, shieldHP, Dot, exp, hpCutout};
}

// Java: @Override protected void layout() (:215-315)
void StatusPane::layout() {
	height_ = large ? 39.0f : 38.0f;

	const float heroPaneWidth = 30.0f + heroPaneExtraWidth;

	bg->x = x_ + heroPaneExtraWidth;
	bg->y = y_;
	if (large) {
		bg->size(160, bg->height);  // HP bars must be 128px wide atm
	} else {
		bg->size(static_cast<float>(hpBarMaxWidth) + 32, bg->height);
	}

	avatar->x = bg->x - avatar->width / 2.0f + 15;
	avatar->y = bg->y - avatar->height / 2.0f + 16;
	scenes::PixelScene::align(avatar.get());

	heroInfo->setRect(x_, y_, heroPaneWidth, large ? 40.0f : 36.0f);

	if (compass) {
		compass->x = avatar->x + avatar->width / 2.0f - compass->origin.x;
		compass->y = avatar->y + avatar->height / 2.0f - compass->origin.y;
		scenes::PixelScene::align(compass.get());
	}

	if (large) {
		exp->x = x_ + 30;
		exp->y = y_ + 30;

		hp->x = shieldHP->x = Dot->x = x_ + 30;
		hp->y = shieldHP->y = Dot->y = y_ + 19;

		hpText->x = hp->x + (128 - hpText->widthScaled()) / 2.0f;
		hpText->y = hp->y + 1;
		scenes::PixelScene::align(hpText.get());

		expText->x = exp->x + (128 - expText->widthScaled()) / 2.0f;
		expText->y = exp->y;
		scenes::PixelScene::align(expText.get());

		heroInfoOnBar->setRect(heroInfo->right(), y_ + 19, 130, 20);

		// little extra for 14th buff
		buffs->setRect(x_ + 31, y_, 142, 16);

		busy->x = x_ + bg->width + 1;
		busy->y = y_ + bg->height - 9;
	} else {
		exp->x = x_ + 2;
		exp->y = y_ + 30;

		if (heroPaneExtraWidth > 0) {
			heroPaneCutout->visible = true;
			heroPaneCutout->x = x_;
			heroPaneCutout->y = y_;
			heroPaneCutout->size(heroPaneExtraWidth + 4,
			                     heroPaneCutout->height);
		}

		float hpleft = x_ + heroPaneWidth;
		if (hpBarMaxWidth < 82) {
			// the class variable assumes the left of the bar can't move, but
			// we can inset it 9px
			int hpWidth = hpBarMaxWidth;
			if (hpWidth <= 41) {
				hpleft -= 9;
				hpWidth += 9;
				hpCutout->visible = true;
				hpCutout->x = hpleft - 2;
				hpCutout->y = y_;
			}
			hp->frame(50 - hpWidth, 40, 50, 4);
			shieldHP->frame(50 - hpWidth, 44, 50, 4);
		}

		hp->x = shieldHP->x = Dot->x = hpleft;
		hp->y = shieldHP->y = Dot->y = y_ + 2;

		hpText->scale.set(scenes::PixelScene::align(0.5f));
		hpText->x = hp->x + 1;
		hpText->y =
		    hp->y + (hp->height - (hpText->baseLine() + hpText->scale.y)) / 2.0f;
		hpText->y -= 0.001f;  // prefer to be slightly higher
		scenes::PixelScene::align(hpText.get());

		expText->scale.set(scenes::PixelScene::align(0.5f));
		expText->x = exp->x + 1;
		expText->y = exp->y +
		             (exp->height - (expText->baseLine() + expText->scale.y)) /
		                 2.0f;
		expText->y -= 0.001f;  // prefer to be slightly higher
		scenes::PixelScene::align(expText.get());

		heroInfoOnBar->setRect(heroInfo->right(), y_, 50, 9);

		if (!buffBarRowMaxWidths.empty()) {
			for (size_t i = 0;
			     i < buffBarRowMaxWidths.size() && i < 9; i++) {
				buffs->rowWidthLimits[i] = buffBarRowMaxWidths[i];
			}
		}
		if (!buffBarRowAdjusts.empty()) {
			for (size_t i = 0; i < buffBarRowAdjusts.size() && i < 9; i++) {
				buffs->rowHeightAdjusts[i] = buffBarRowAdjusts[i];
			}
		}
		buffs->setRect(x_ + heroPaneWidth + 1, y_ + 8, 55, 16);

		busy->x = x_ + 1;
		busy->y = y_ + 37;
	}

	watabou::utils::PointF busyCenter = busy->center();
	counter->point(busyCenter);
}

// Java: @Override public void update() (:323-416)
void StatusPane::update() {
	watabou::noosa::ui::Component::update();

	if (Dungeon::hero == nullptr) {
		// Java NPEs here; nothing to update outside a run.
		return;
	}

	int health = Dungeon::hero->HP;
	int shield = Dungeon::hero->shielding();
	int incomingDOT = Dungeon::hero->incomingDOT();
	int max = Dungeon::hero->HT;

	if (!Dungeon::hero->isAlive()) {
		avatar->tint(0x000000, 0.5f);
	} else if ((health / static_cast<float>(max)) < 0.334f) {
		warning += watabou::noosa::Game::elapsed * 5.0f *
		           (0.4f - (health / static_cast<float>(max)));
		warning = std::fmod(warning, 1.0f);
		avatar->tint(watabou::utils::ColorMath::interpolate(warning,
		                                                    warningColors),
		             0.5f);
	} else if (talentBlink > 0.33f) {
		// stops early so it doesn't end in the middle of a blink
		talentBlink -= watabou::noosa::Game::elapsed;
		avatar->tint(1, 1, 0,
		             std::abs(std::cos(talentBlink * FLASH_RATE)) / 2.0f);
	} else {
		avatar->resetColor();
	}

	float healthPercent = health / static_cast<float>(max);
	float shieldPercent = shield / static_cast<float>(max);
	float DOTPercent = incomingDOT / static_cast<float>(max);

	if (healthPercent + shieldPercent > 1.0f) {
		float excess = healthPercent + shieldPercent;
		healthPercent /= excess;
		shieldPercent /= excess;
		DOTPercent /= excess;
	}

	hp->scale.x = healthPercent;
	shieldHP->scale.x = healthPercent + shieldPercent;
	Dot->scale.x = std::min(DOTPercent, shieldHP->scale.x);
	Dot->x = shieldHP->x + shieldHP->widthScaled() - Dot->widthScaled();

	if (oldHP != health || oldShield != shield || oldMax != max) {
		if (shield <= 0) {
			hpText->text(std::to_string(health) + "/" + std::to_string(max));
		} else {
			hpText->text(std::to_string(health) + "+" +
			             std::to_string(shield) + "/" + std::to_string(max));
		}
		oldHP = health;
		oldShield = shield;
		oldMax = max;
	}

	const int maxExp = Dungeon::hero->maxExp();
	if (large) {
		if (maxExp > 0) {
			exp->scale.x = (128.0f / exp->width) *
			               static_cast<float>(Dungeon::hero->exp) /
			               static_cast<float>(maxExp);
		}

		hpText->measure();
		hpText->x = hp->x + (128 - hpText->widthScaled()) / 2.0f;

		expText->text(std::to_string(Dungeon::hero->exp) + "/" +
		              std::to_string(maxExp));
		expText->measure();
		expText->x = hp->x + (128 - expText->widthScaled()) / 2.0f;
	} else {
		if (maxExp > 0) {
			exp->scale.x = ((17.0f + heroPaneExtraWidth) / exp->width) *
			               static_cast<float>(Dungeon::hero->exp) /
			               static_cast<float>(maxExp);
		}
		expText->text(std::to_string(Dungeon::hero->exp) + "/" +
		              std::to_string(maxExp));
	}

	if (Dungeon::hero->lvl != lastLvl) {
		if (lastLvl != -1) {
			showStarParticles();
		}

		lastLvl = Dungeon::hero->lvl;

		if (large) {
			level->text("lv. " + std::to_string(lastLvl));
			level->measure();
			level->x = x_ + (30.0f - level->widthScaled()) / 2.0f;
			level->y = y_ + 33.0f - level->baseLine() / 2.0f;
		} else {
			level->text(std::to_string(lastLvl));
			level->measure();
			level->x =
			    x_ + heroPaneExtraWidth + 25.5f - level->widthScaled() / 2.0f;
			level->y = y_ + 31.0f - level->baseLine() / 2.0f;
		}
		scenes::PixelScene::align(level.get());
	}

	// Java (:409-413): refresh the avatar when the armor tier changes.
	const int tier = Dungeon::hero->tier();
	if (tier != lastTier) {
		lastTier = tier;
		// HeroSprite::avatar(Hero&) forwards Hero::tier() (Wave 57), so the
		// copied image follows the armor tier exactly like Java.
		avatar->copy(*actors::sprites::HeroSprite::avatar(*Dungeon::hero));
	}

	counter->setSweep(
	    std::fmod(1.0f - std::fmod(actors::Actor::now(), 1.0f), 1.0f));
}

// Java: public void updateAvatar() (:418-420)
void StatusPane::updateAvatar() {
	if (Dungeon::hero == nullptr) {
		// Java NPEs without a hero.
		return;
	}
	avatar->copy(*actors::sprites::HeroSprite::avatar(*Dungeon::hero));
}

// Java: public void alpha( float value ) (:422-437)
void StatusPane::alpha(float value) {
	value = watabou::utils::GameMath::gate(0.0f, value, 1.0f);
	bg->alpha(value);
	heroPaneCutout->alpha(value);
	hpCutout->alpha(value);
	avatar->alpha(value);
	shieldHP->alpha(value);
	hp->alpha(value);
	hpText->alpha(0.6f * value);
	exp->alpha(value);
	if (expText) expText->alpha(0.6f * value);
	level->alpha(value);
	if (compass) compass->alpha(value);
	busy->alpha(value);
	counter->alpha(value);
}

// Java: public void showStarParticles() (:439-444)
void StatusPane::showStarParticles() {
	// Java recycles an Emitter child: `(Emitter)recycle( Emitter.class )`.
	// Group::recycle() has no class filter in the C++ port, and this pane has
	// no emitter pool, so a fresh Emitter is created instead.
	//
	// ASSET SEAM: Speck needs Assets.Effects.SPECKS, injected through
	// Speck::setTexture(). Without it no Speck can be constructed, so the
	// burst is skipped (film() is null until a Speck exists).
	if (effects::Speck::film() == nullptr) {
		return;
	}

	auto emitter = spd::makeRef<watabou::noosa::particles::Emitter>();
	add(emitter);
	emitter->revive();
	emitter->pos(avatar.get());
	emitter->burst(effects::Speck::factory(effects::Speck::STAR), 12);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
