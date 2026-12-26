// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.SurfaceScene (SPN v4.0.3),
// implementation. SurfaceScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/SurfaceScene.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/RemainsItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLivingEarth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfWarding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/RankingsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/EarthGuardianSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhostSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"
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
using watabou::noosa::ColorBlock;
using watabou::noosa::Game;
using watabou::noosa::Group;
using watabou::noosa::Image;
using watabou::noosa::Texture;
using watabou::noosa::TextureFilm;
using watabou::utils::PointF;
using watabou::utils::Random;
using watabou::utils::RectF;

// Java's Class records for Messages.get.
const messages::MessageClass PIXEL_SCENE_MESSAGE_CLASS = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene", nullptr};
const messages::MessageClass SURFACE_SCENE_MESSAGE_CLASS = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.SurfaceScene",
    &PIXEL_SCENE_MESSAGE_CLASS};

// The binary names the item lookup and the no-RTTI ability check use. Each
// class's own javaClassName() spells the same string.
constexpr const char* DRIED_ROSE_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose";
constexpr const char* WAND_OF_LIVING_EARTH_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth";
constexpr const char* WAND_OF_WARDING_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding";
constexpr const char* MAGES_STAFF_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";
constexpr const char* REMAINS_ITEM_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.items.remains.RemainsItem";
constexpr const char* RAT_ABILITY_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
    "Ratmogrify";

// Java: PixelScene.getCommonInsets(). Not declared in the ported PixelScene.h;
// the HAL has no system bars, cutouts or safe insets, so every edge is 0
// (the ChangesScene stand-in).
RectF commonInsets() {
	return RectF(0, 0, 0, 0);
}

// Java: TextureCache.get( Assets.Interfaces.SURFACE ). The staged asset is
// PNG bytes (tools/stage_assets.py) and the PNG decoder is ported, so the real
// 256x128 sheet resolves through the HAL asset loader. A failed lookup is
// never cached (the UiAtlas rule); the neutral stand-in keeps the real sheet
// size while there is no loader (headless).
const spd::Ref<Texture>& surfaceTexture() {
	static spd::Ref<Texture> resolved;
	static spd::Ref<Texture> fallback;
	if (resolved == nullptr) {
		resolved = Texture::get(Assets::Interfaces::SURFACE);
	}
	if (resolved != nullptr) return resolved;
	if (fallback == nullptr) {
		fallback = spd::makeRef<Texture>(
		    spd::makeRef<Bitmap>(256, 128, 0xFF405060u));
	}
	return fallback;
}

// Java: TextureCache.get( Assets.Sprites.AVATARS ). 256x32: six 24x32 hero
// avatars plus the spare cells; the same retrying rule as surfaceTexture().
const spd::Ref<Texture>& avatarsTexture() {
	static spd::Ref<Texture> resolved;
	static spd::Ref<Texture> fallback;
	if (resolved == nullptr) {
		resolved = Texture::get(Assets::Sprites::AVATARS);
	}
	if (resolved != nullptr) return resolved;
	if (fallback == nullptr) {
		fallback = spd::makeRef<Texture>(
		    spd::makeRef<Bitmap>(256, 32, 0xFF806040u));
	}
	return fallback;
}

// Java's GL gradient (Sky, and TextureCache in general) interpolates its
// stops per fragment and filters LINEAR (TextureCache.java:73). The port
// pre-bakes a 1 x height ramp and marks it LINEAR, so the stretched quad
// interpolates between the baked rows exactly like the GL original.
spd::Ref<Texture> verticalGradient(uint32_t top, uint32_t bottom, int height) {
	auto bmp = spd::makeRef<Bitmap>(1, height);
	const int denom = height > 1 ? height - 1 : 1;
	for (int y = 0; y < height; y++) {
		const float t = static_cast<float>(y) / static_cast<float>(denom);
		const auto channel = [t](uint32_t from, uint32_t to, int shift) {
			const int f = static_cast<int>((from >> shift) & 0xFFu);
			const int g = static_cast<int>((to >> shift) & 0xFFu);
			const int mixed = static_cast<int>(
			    static_cast<float>(f) +
			    (static_cast<float>(g) - static_cast<float>(f)) * t + 0.5f);
			return static_cast<uint32_t>(mixed) & 0xFFu;
		};
		const uint32_t color = (channel(top, bottom, 24) << 24) |
		                       (channel(top, bottom, 16) << 16) |
		                       (channel(top, bottom, 8) << 8) |
		                       channel(top, bottom, 0);
		bmp->set(0, y, color);
	}
	spd::Ref<Texture> tex = spd::makeRef<Texture>(bmp);
	// Java: TextureCache.createGradient() filters LINEAR (TextureCache:73).
	tex->filter(Texture::Filter::LINEAR);
	return tex;
}

}  // namespace

// Java: private static class Sky extends Visual (:299-360). The Java class
// hand-builds a gradient quad and draws it with NoosaScript; the port keeps the
// two gradient stops and draws an Image whose texture is the pre-baked ramp.
class SurfaceScene::Sky : public watabou::noosa::Image {
public:
	explicit Sky(bool dayTime)
	    : Image(dayTime ? dayGradient() : nightGradient()) {}

private:
	// Java: private static final int[] day = {0xFF4488FF, 0xFFCCEEFF};
	//         private static final int[] night = {0xFF001155, 0xFF335980};
	static const spd::Ref<Texture>& dayGradient() {
		static spd::Ref<Texture> tx;
		if (tx == nullptr) {
			tx = verticalGradient(0xFF4488FFu, 0xFFCCEEFFu, SKY_HEIGHT);
		}
		return tx;
	}
	static const spd::Ref<Texture>& nightGradient() {
		static spd::Ref<Texture> tx;
		if (tx == nullptr) {
			tx = verticalGradient(0xFF001155u, 0xFF335980u, SKY_HEIGHT);
		}
		return tx;
	}
};

// Java: private static class Cloud extends Image (:362-411).
class SurfaceScene::Cloud : public watabou::noosa::Image {
public:
	Cloud(float y, bool dayTime) : Image(surfaceTexture()) {
		int index;
		do {
			index = Random::Int(3);
		} while (index == lastIndex);

		switch (index) {
			case 0:
				frame(88, 0, 49, 20);
				break;
			case 1:
				frame(88, 20, 49, 22);
				break;
			case 2:
				frame(88, 42, 50, 18);
				break;
		}

		lastIndex = index;

		this->y = y;

		scale.set(1 - y / SKY_HEIGHT);
		x = Random::Float(SKY_WIDTH + widthScaled()) - widthScaled();
		speed.x = scale.x * (dayTime ? +8 : -8);

		if (dayTime) {
			tint(0xCCEEFF, 1 - scale.y);
		} else {
			rm = gm = bm = +3.0f;
			ra = ga = ba = -2.1f;
		}
	}

	void update() override {
		Image::update();
		if (speed.x > 0 && x > SKY_WIDTH) {
			x = -widthScaled();
		} else if (speed.x < 0 && x < -widthScaled()) {
			x = SKY_WIDTH;
		}
	}

private:
	// Java: private static int lastIndex = -1;
	inline static int lastIndex = -1;
};

// Java: private static class Avatar extends Image (:413-422).
class SurfaceScene::Avatar : public watabou::noosa::Image {
public:
	static constexpr int WIDTH = 24;
	static constexpr int HEIGHT = 32;

	explicit Avatar(actors::hero::HeroClass cl) : Image(avatarsTexture()) {
		const RectF* frameRect = film().get(static_cast<int>(cl));
		if (frameRect != nullptr) {
			frame(*frameRect);
		}
	}

private:
	// Java: new TextureFilm( texture, WIDTH, HEIGHT ).get( cl.ordinal() ).
	static const TextureFilm& film() {
		static TextureFilm f(avatarsTexture(), WIDTH, HEIGHT);
		return f;
	}
};

// Java: private static class Pet extends RatSprite (:424-436).
class SurfaceScene::Pet : public actors::sprites::RatSprite {
public:
	// Java: public void jump() { play( run ); }
	void jump() { play(run_); }

	// Java: @Override public void onComplete( Animation anim ) {
	//     if (anim == run) idle(); }
	void onComplete(watabou::noosa::MovieClip::Animation& anim) override {
		if (&anim == run_.get()) {
			idle();
		}
	}
};

// Java: private static class GrassPatch extends Image (:438-480).
class SurfaceScene::GrassPatch : public watabou::noosa::Image {
public:
	static constexpr int WIDTH = 16;
	static constexpr int HEIGHT = 14;

	GrassPatch(float tx, float ty, bool forward)
	    : Image(surfaceTexture()),
	      tx_(tx),
	      ty_(ty),
	      a_(Random::Float(5)),
	      forward_(forward) {
		frame(88 + Random::Int(4) * WIDTH, 60, WIDTH, HEIGHT);
	}

	void update() override {
		Image::update();
		a_ += Random::Float(Game::elapsed * 5);
		angle_ = (2 + std::cos(a_)) * (forward_ ? +0.2 : -0.2);

		scale.y = static_cast<float>(std::cos(angle_));

		x = tx_ + static_cast<float>(std::tan(angle_)) * width;
		y = ty_ - scale.y * height;
	}

protected:
	// Java: @Override protected void updateMatrix() { super.updateMatrix();
	//     Matrix.skewX( matrix, (float)(angle / Matrix.G2RAD) ); }
	void updateMatrix() override {
		Image::updateMatrix();
		// Matrix.G2RAD is (float)(PI / 180): angle_ is in radians.
		matrix_.skewX(static_cast<float>(angle_) / 0.017453292519943295f);
	}

private:
	// Java: private float tx; private float ty;
	float tx_;
	float ty_;
	// Java: private double a = Random.Float( 5 );
	double a_;
	// Java: private double angle;
	double angle_ = 0;
	// Java: private boolean forward;
	bool forward_;
};

// Java: the anonymous PointerArea over the sky (:236-240).
class SurfaceScene::SkyPointerArea : public watabou::noosa::PointerArea {
public:
	SkyPointerArea(const spd::Ref<watabou::noosa::Visual>& sky,
	               const spd::Ref<Pet>& pet)
	    : PointerArea(sky), pet_(pet) {}

protected:
	void onClick(const spd::Ref<watabou::input::PointerEvent>&) override {
		pet_->jump();
	}

private:
	spd::Ref<Pet> pet_;
};

spd::Ref<watabou::noosa::Scene> SurfaceScene::createScene() {
	return spd::makeRef<SurfaceScene>();
}

// Java: public void create() (:86-272).
void SurfaceScene::create() {
	PixelScene::create();

	// Java: Music.INSTANCE.playTracks(
	//     new String[]{THEME_2, THEME_1}, new float[]{1, 1}, false).
	const char* const tracks[] = {Assets::Music::THEME_2,
	                              Assets::Music::THEME_1};
	const float chances[] = {1.0f, 1.0f};
	watabou::noosa::Music::instance().playTracks(tracks, chances, 2, false);

	uiCamera->visible = false;

	int w = Camera::main->width;
	int h = Camera::main->height;

	const RectF insets = commonInsets();

	auto bg = spd::makeRef<ui::TitleBackground>(w, h);
	add(bg);

	w = static_cast<int>(static_cast<float>(w) - (insets.left + insets.right));
	h = static_cast<int>(static_cast<float>(h) - (insets.top + insets.bottom));

	const float vx =
	    align(insets.left + static_cast<float>(w - SKY_WIDTH) / 2.0f);
	const float vy = align(insets.top +
	                       static_cast<float>(h - SKY_HEIGHT - BUTTON_HEIGHT) /
	                           2.0f);

	const watabou::utils::Point s = Camera::main->cameraToScreen(vx, vy);
	viewport =
	    spd::makeRef<Camera>(s.x, s.y, SKY_WIDTH, SKY_HEIGHT, defaultZoom);
	Camera::add(viewport);

	auto window = spd::makeRef<Group>();
	window->camera_ = viewport.get();
	add(window);

	// Java: Calendar cal = GregorianCalendar.getInstance();
	// boolean dayTime = HOUR_OF_DAY >= 8 && HOUR_OF_DAY <= 19;
	std::time_t now = std::time(nullptr);
	const std::tm* local = std::localtime(&now);
	const int hour = local != nullptr ? local->tm_hour : 0;
	const bool dayTime = hour >= 8 && hour <= 19;

	auto sky = spd::makeRef<Sky>(dayTime);
	// Java: sky.scale.set( SKY_WIDTH, SKY_HEIGHT ). The port's gradient
	// texture already spans SKY_HEIGHT, so only the width is scaled.
	sky->scale.set(static_cast<float>(SKY_WIDTH), 1.0f);
	window->add(sky);

	if (!dayTime) {
		for (int i = 0; i < NSTARS; i++) {
			const float size = Random::Float();
			auto star = spd::makeRef<ColorBlock>(size, size, 0xFFFFFFFF);
			star->x = Random::Float(SKY_WIDTH) - size / 2;
			star->y = Random::Float(SKY_HEIGHT) - size / 2;
			star->am = size * (1 - star->y / SKY_HEIGHT);
			window->add(star);
		}
	}

	// Java: float range = SKY_HEIGHT * 2 / 3; -- int arithmetic first.
	const float range = static_cast<float>(SKY_HEIGHT * 2 / 3);
	for (int i = 0; i < NCLOUDS; i++) {
		auto cloud = spd::makeRef<Cloud>(
		    static_cast<float>(NCLOUDS - 1 - i) * (range / NCLOUDS) +
		        Random::Float(range / NCLOUDS),
		    dayTime);
		window->add(cloud);
	}

	const int nPatches = static_cast<int>(sky->widthScaled() / GrassPatch::WIDTH + 1);

	for (int i = 0; i < nPatches * 4; i++) {
		auto patch = spd::makeRef<GrassPatch>(
		    (i - 0.75f) * GrassPatch::WIDTH / 4,
		    static_cast<float>(SKY_HEIGHT + 1), dayTime);
		patch->brightness(dayTime ? 0.7f : 0.4f);
		window->add(patch);
	}

	// Java: Avatar a = new Avatar( Dungeon.hero.heroClass );
	// The hero can be null in the ported shell (Java would NPE); WARRIOR is the
	// documented fallback.
	actors::hero::HeroClass heroClass = actors::hero::HeroClass::WARRIOR;
	if (Dungeon::hero != nullptr) {
		heroClass = Dungeon::hero->heroClass;
	}
	auto a = spd::makeRef<Avatar>(heroClass);
	// Removing semitransparent contour
	a->am = 2;
	a->aa = -1;
	a->x = (static_cast<float>(SKY_WIDTH) - a->width) / 2.0f;
	a->y = static_cast<float>(SKY_HEIGHT) - a->height;
	align(a.get());

	// Java: Dungeon.hero.armorAbility instanceof Ratmogrify. No RTTI: the
	// ability's Java class name is the identity.
	bool hasRatmogrify = false;
	if (Dungeon::hero != nullptr && Dungeon::hero->armorAbility != nullptr) {
		hasRatmogrify = std::string(
		    Dungeon::hero->armorAbility->javaClassName()) == RAT_ABILITY_NAME;
	}

	if (hasRatmogrify) {
		rats.resize(30);
		for (size_t i = 0; i < rats.size(); i++) {
			auto pet = spd::makeRef<Pet>();
			pet->rm = pet->gm = pet->bm = 1.2f;
			pet->x = static_cast<float>(Random::Int(SKY_WIDTH) - 10);
			pet->y = static_cast<float>(SKY_HEIGHT) - pet->height;
			window->add(pet);
			rats[i] = pet;
			if (dayTime) {
				pet->brightness(1.2f);
			}
		}
	}

	auto pet = spd::makeRef<Pet>();
	pet->rm = pet->gm = pet->bm = 1.2f;
	pet->x = static_cast<float>(SKY_WIDTH / 2 + 2);
	pet->y = static_cast<float>(SKY_HEIGHT) - pet->height;
	align(pet.get());

	// allies. Attempts to pick highest level, but prefers rose > earth > ward.
	// Rose level is halved because it's easier to upgrade.
	spd::Ref<actors::sprites::CharSprite> allySprite;
	spd::Ref<actors::sprites::WardSprite> wardSprite;

	// picks the highest between ghost's weapon, armor, and rose level/2
	int roseLevel = 0;
	if (Dungeon::hero != nullptr) {
		spd::Ref<items::Item> rose =
		    Dungeon::hero->belongings.getItem(DRIED_ROSE_NAME);
		if (rose != nullptr) {
			auto driedRose =
			    std::static_pointer_cast<items::artifacts::DriedRose>(rose);
			roseLevel = driedRose->level() / 2;
			if (driedRose->ghostWeapon() != nullptr) {
				roseLevel =
				    std::max<int32_t>(roseLevel, driedRose->ghostWeapon()->level());
			}
			if (driedRose->ghostArmor() != nullptr) {
				roseLevel =
				    std::max<int32_t>(roseLevel, driedRose->ghostArmor()->level());
			}
		}
	}

	int earthLevel = 0;
	int wardLevel = 0;
	if (Dungeon::hero != nullptr) {
		spd::Ref<items::Item> earthWand =
		    Dungeon::hero->belongings.getItem(WAND_OF_LIVING_EARTH_NAME);
		if (earthWand != nullptr) {
			earthLevel = earthWand->level();
		}
		spd::Ref<items::Item> wardWand =
		    Dungeon::hero->belongings.getItem(WAND_OF_WARDING_NAME);
		if (wardWand != nullptr) {
			wardLevel = wardWand->level();
		}

		spd::Ref<items::Item> staffItem =
		    Dungeon::hero->belongings.getItem(MAGES_STAFF_NAME);
		if (staffItem != nullptr) {
			auto staff =
			    std::static_pointer_cast<items::weapon::melee::MagesStaff>(
			        staffItem);
			if (staff->wandClass() ==
			    items::wands::WandOfLivingEarth::staticMessageClass()) {
				earthLevel = std::max<int32_t>(earthLevel, staff->level());
			} else if (staff->wandClass() ==
			           items::wands::WandOfWarding::staticMessageClass()) {
				wardLevel = std::max<int32_t>(wardLevel, staff->level());
			}
		}
	}

	if (roseLevel >= 3 && roseLevel >= earthLevel && roseLevel >= wardLevel) {
		auto ghost = spd::makeRef<actors::sprites::GhostSprite>();
		if (dayTime) {
			ghost->alpha(0.4f);
		}
		allySprite = ghost;
	} else if (earthLevel >= 3 && earthLevel >= wardLevel) {
		allySprite = spd::makeRef<actors::sprites::EarthGuardianSprite>();
	} else if (wardLevel >= 3) {
		wardSprite = spd::makeRef<actors::sprites::WardSprite>();
		wardSprite->updateTier(std::min<int32_t>(wardLevel + 2, 6));
		allySprite = wardSprite;
	}

	if (allySprite != nullptr) {
		allySprite->add(actors::sprites::CharSprite::State::PARALYSED);
		allySprite->scale.set(2.0f, 2.0f);
		allySprite->x = a->x - allySprite->widthScaled() * 0.75f;
		allySprite->y = static_cast<float>(SKY_HEIGHT) - allySprite->heightScaled();
		align(allySprite.get());
		window->add(allySprite);
	}

	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->belongings.getItem(REMAINS_ITEM_NAME) != nullptr) {
		auto grave = spd::makeRef<Image>(surfaceTexture(), 88, 74, 16, 22);

		grave->x = a->x + a->widthScaled() + 10;
		grave->y = a->y + a->heightScaled() - grave->height;
		window->add(grave);
	}

	window->add(a);
	window->add(pet);

	window->add(spd::makeRef<SkyPointerArea>(sky, pet));

	for (int i = 0; i < nPatches; i++) {
		auto patch = spd::makeRef<GrassPatch>(
		    (i - 0.5f) * GrassPatch::WIDTH, static_cast<float>(SKY_HEIGHT),
		    dayTime);
		patch->brightness(dayTime ? 1.0f : 0.8f);
		window->add(patch);
	}

	auto frame = spd::makeRef<Image>(surfaceTexture());

	frame->frame(0, 0, FRAME_WIDTH, FRAME_HEIGHT);
	frame->x = vx - FRAME_MARGIN_X;
	frame->y = vy - FRAME_MARGIN_TOP;
	add(frame);

	if (dayTime) {
		a->brightness(1.2f);
		pet->brightness(1.2f);
	} else {
		frame->hardlight(0xDDEEFF);
	}

	// Java: Game.switchScene( RankingsScene.class ).
	auto gameOver = ui::RedButton::create(
	    messages::Messages::get(&SURFACE_SCENE_MESSAGE_CLASS, "exit").str());
	gameOver->setOnClick([]() {
		watabou::noosa::Game::switchScene(RankingsScene::createScene);
	});
	gameOver->setSize(static_cast<float>(SKY_WIDTH - FRAME_MARGIN_X * 2),
	                  static_cast<float>(BUTTON_HEIGHT));
	gameOver->setPos(frame->x + FRAME_MARGIN_X * 2,
	                 frame->y + frame->height + 4);
	add(gameOver);

	fadeIn();
}

// Java: public void update() (:276-287).
void SurfaceScene::update() {
	if (!rats.empty()) {
		ratJumpTimer -= Game::elapsed;
		while (ratJumpTimer <= 0.0f) {
			ratJumpTimer += 0.02f;
			// Java: Random.element(rats).jump(); the port's vector overload
			// returns a pointer to the chosen element.
			(*Random::element(rats))->jump();
		}
	}

	PixelScene::update();
}

// Java: public void destroy() (:290-293).
void SurfaceScene::destroy() {
	Camera::remove(viewport);
	viewport = nullptr;
	PixelScene::destroy();
}

// Java: protected void onBackPressed() (:296-297) -- does nothing.
void SurfaceScene::onBackPressed() {
	// Do nothing
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
