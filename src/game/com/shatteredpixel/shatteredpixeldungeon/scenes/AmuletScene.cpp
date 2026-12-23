// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.AmuletScene (SPN v4.0.3),
// implementation. AmuletScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AmuletScene.h"

#include <algorithm>
#include <string>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Amulet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/RankingsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/noosa/tweeners/Delayer.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using watabou::noosa::Bitmap;
using watabou::noosa::Camera;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::Texture;
using watabou::utils::Random;
using watabou::utils::RectF;

// Java's Class records for Messages.get.
const messages::MessageClass PIXEL_SCENE_MESSAGE_CLASS = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene", nullptr};
const messages::MessageClass AMULET_SCENE_MESSAGE_CLASS = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.AmuletScene",
    &PIXEL_SCENE_MESSAGE_CLASS};

// Java: PixelScene.getCommonInsets(). Not declared in the ported PixelScene.h;
// the HAL has no system bars, cutouts or safe insets, so every edge is 0
// (the ChangesScene stand-in).
RectF commonInsets() {
	return RectF(0, 0, 0, 0);
}

// Java: TextureCache.get( Assets.Sprites.AMULET ). The PNG decoder is ported
// and the asset is staged, so the real 32x32 icon resolves through the HAL
// asset loader; the neutral stand-in (same size) covers headless runs and a
// failed lookup is retried (the UiAtlas rule).
const spd::Ref<Texture>& amuletTexture() {
	static spd::Ref<Texture> resolved;
	static spd::Ref<Texture> fallback;
	if (resolved == nullptr) {
		resolved = Texture::get(Assets::Sprites::AMULET);
	}
	if (resolved != nullptr) return resolved;
	if (fallback == nullptr) {
		fallback = spd::makeRef<Texture>(
		    spd::makeRef<Bitmap>(32, 32, 0xFFB08030u));
	}
	return fallback;
}

// Java: TextureCache.get( Assets.Effects.SPECKS ). UiAtlas is the port's
// retrying resolver for this sheet: the real 128x8 specks.png when available,
// a same-size neutral stand-in otherwise, so Speck's 7x7 frame grid is exact.
const spd::Ref<Texture>& speckTexture() {
	return ui::uiAtlas(Assets::Effects::SPECKS);
}

// Java: PixelScene.renderTextBlock( text, size ). PixelScene's C++ overload
// returns BitmapText, which lacks maxWidth(); this builds the
// RenderedTextBlock the layout needs (the ChangesScene helper).
spd::Ref<ui::RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<ui::RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// Keep items/Amulet.cpp (and its SPD_REGISTER_CLASS initializer) linked: the
// victory record names the class only by string through spd::findClass
// (HANDOVER risk 1). Never called -- the kLink pattern of the plants.
spd::Ref<items::Amulet> (*volatile const kLinkAmulet)() = []() {
	return spd::makeRef<items::Amulet>();
};

}  // namespace

// Java: the inner new Delayer(3f) { onComplete -> switch to Rankings }
// (:91-96). Defined before ExitDelayer, which constructs it: a Ref conversion
// needs the complete type.
class AmuletScene::RankingsDelayer
    : public watabou::noosa::tweeners::Delayer {
public:
	RankingsDelayer() : Delayer(3.0f) {}

protected:
	void onComplete() override {
		Delayer::onComplete();
		// Java: Game.switchScene( RankingsScene.class ).
		watabou::noosa::Game::switchScene(RankingsScene::createScene);
	}
};

// Java: new Delayer(0.1f) { onComplete -> ... } inside btnExit's onClick
// (:87-101).
class AmuletScene::ExitDelayer : public watabou::noosa::tweeners::Delayer {
public:
	explicit ExitDelayer(AmuletScene* scene) : Delayer(0.1f), scene_(scene) {}

protected:
	void onComplete() override {
		Delayer::onComplete();
		if (effects::BadgeBanner::isShowingBadges()) {
			scene_->add(spd::makeRef<RankingsDelayer>());
		} else {
			// Java: Game.switchScene( RankingsScene.class ).
			watabou::noosa::Game::switchScene(RankingsScene::createScene);
		}
	}

private:
	AmuletScene* scene_;
};

spd::Ref<watabou::noosa::Scene> AmuletScene::createScene() {
	return spd::makeRef<AmuletScene>();
}

// Port-only test accessors (headless scene tests).
spd::Ref<ui::StyledButton> AmuletScene::exitButton() const { return btnExit; }
spd::Ref<ui::StyledButton> AmuletScene::stayButton() const { return btnStay; }

// Java: public void create() (:66-157).
void AmuletScene::create() {
	PixelScene::create();
	// Java's instance initializer (:58-60): inGameScene = true.
	inGameScene = true;

	spd::Ref<ui::RenderedTextBlock> text;
	if (!noText) {
		text = renderText(
		    messages::Messages::get(&AMULET_SCENE_MESSAGE_CLASS, "text")
		        .str(),
		    8);
		text->maxWidth(PixelScene::landscape() ? 2 * WIDTH - 4 : WIDTH);
	}

	amulet = spd::makeRef<Image>(amuletTexture());
	add(amulet);

	// Java's anonymous StyledButton subclasses (:78-121): the onClick bodies
	// live in onExitClick()/onStayClick().
	btnExit = ui::StyledButton::create(
	    Chrome::Type::GREY_BUTTON_TR,
	    messages::Messages::get(&AMULET_SCENE_MESSAGE_CLASS, "exit").str());
	btnExit->setOnClick([this]() { onExitClick(); });
	btnExit->icon(
	    spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::AMULET));
	btnExit->setSize(static_cast<float>(WIDTH),
	                 static_cast<float>(BTN_HEIGHT));
	add(btnExit);

	btnStay = ui::StyledButton::create(
	    Chrome::Type::GREY_BUTTON_TR,
	    messages::Messages::get(&AMULET_SCENE_MESSAGE_CLASS, "stay").str());
	btnStay->setOnClick([this]() { onStayClick(); });
	btnStay->icon(ui::get(ui::Icons::CLOSE));
	btnStay->setSize(static_cast<float>(WIDTH),
	                 static_cast<float>(BTN_HEIGHT));
	add(btnStay);

	// Java: RectF insets = getCommonInsets();
	// int w = (int)(Camera.main.width - insets.left + insets.right);
	// int h = (int)(Camera.main.height - insets.top + insets.bottom);
	// NOTE: Java ADDS the right/bottom insets here, a quirk kept verbatim.
	const RectF insets = commonInsets();
	const int w = static_cast<int>(
	    static_cast<float>(Camera::main->width) - insets.left + insets.right);
	const int h = static_cast<int>(
	    static_cast<float>(Camera::main->height) - insets.top + insets.bottom);

	float height;
	if (noText) {
		height = amulet->height + LARGE_GAP + btnExit->height() + SMALL_GAP +
		         btnStay->height();

		amulet->x = insets.left + (static_cast<float>(w) - amulet->width) / 2;
		amulet->y = insets.top + (static_cast<float>(h) - height) / 2;
		align(amulet.get());

		btnExit->setPos(insets.left +
		                    (static_cast<float>(w) - btnExit->width()) / 2,
		                amulet->y + amulet->height + LARGE_GAP);
		btnStay->setPos(btnExit->left(), btnExit->bottom() + SMALL_GAP);
	} else {
		height = amulet->height + LARGE_GAP + text->height() + LARGE_GAP +
		         btnExit->height() + SMALL_GAP + btnStay->height();

		amulet->x = insets.left + (static_cast<float>(w) - amulet->width) / 2;
		amulet->y = insets.top + (static_cast<float>(h) - height) / 2;
		align(amulet.get());

		text->setPos(insets.left +
		                 (static_cast<float>(w) - text->width()) / 2,
		             amulet->y + amulet->height + LARGE_GAP);
		align(text.get());
		add(text);

		btnExit->setPos(insets.left +
		                    (static_cast<float>(w) - btnExit->width()) / 2,
		                text->top() + text->height() + LARGE_GAP);
		btnStay->setPos(btnExit->left(), btnExit->bottom() + SMALL_GAP);
	}

	auto flare = spd::makeRef<effects::Flare>(8, 48);
	flare->color(0xFFDDBB, true);
	flare->show(*this, *amulet, 0);
	flare->angularSpeed = +30;

	fadeIn();
}

// Java: btnExit's onClick (:80-106).
void AmuletScene::onExitClick() {
	(void)kLinkAmulet;

	// Java: Dungeon.win( Amulet.class ).
	const spd::Class* const cause = spd::findClass(
	    "com.shatteredpixel.shatteredpixeldungeon.items.Amulet");
	if (cause == nullptr) {
		// The registration lives in items/Amulet.cpp; kLinkAmulet keeps it
		// linked, so a miss means the registry itself was cleared.
		spd::throwJavaException(
		    "NullPointerException",
		    "AmuletScene::onExitClick: items.Amulet is not registered "
		    "(Java passed Amulet.class here)");
	}
	Dungeon::win(cause);
	// Rankings::submit -> Badges::displayBadge -> PixelScene::showBadge are
	// all ported now, so the first-unlock banner path is real (headless it is
	// skipped: no scene or no badges atlas).
	// Java: Dungeon.deleteGame( GamesInProgress.curSlot, true ).
	Dungeon::deleteGame(GamesInProgress::curSlot, true);
	Badges::saveGlobal();
	btnExit->enable(false);
	btnStay->enable(false);

	add(spd::makeRef<ExitDelayer>(this));

	// Java plays the THEME_2/THEME_1 playlist; Music::playTracks is ported
	// (Wave 64) but this call site still starts one track.
	watabou::noosa::Music::instance().play(Assets::Music::THEME_2);
}

// Java: btnStay's onClick (:114-119).
void AmuletScene::onStayClick() {
	onBackPressed();
	btnExit->enable(false);
	btnStay->enable(false);
}

// Java: protected void onBackPressed() (:160-165).
void AmuletScene::onBackPressed() {
	if (btnExit->isActive()) {
		InterlevelScene::mode = InterlevelScene::Mode::CONTINUE;
		watabou::noosa::Game::switchScene(InterlevelScene::createScene);
	}
}

// Java: public void update() (:170-180).
void AmuletScene::update() {
	PixelScene::update();

	if ((timer -= Game::elapsed) < 0) {
		timer = Random::Float(0.5f, 5.0f);

		// Java: Speck star = (Speck)recycle( Speck.class );
		// Group::recycle() has no Class filter in the port; the only members
		// that can be dead here are Specks, so the cast is exact (documented).
		spd::Ref<effects::Speck> star =
		    std::static_pointer_cast<effects::Speck>(recycle());
		if (star == nullptr) {
			star = spd::makeRef<effects::Speck>(speckTexture());
		} else {
			star->revive();
		}
		star->reset(0, amulet->x + 10.5f, amulet->y + 5.5f,
		            effects::Speck::DISCOVER);
		add(star);
	}
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
