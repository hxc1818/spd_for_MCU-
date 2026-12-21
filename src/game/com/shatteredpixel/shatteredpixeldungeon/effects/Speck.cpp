// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Speck.
// See Speck.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"

#include <cmath>
#include <limits>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using scenes::PixelScene;
using watabou::noosa::Game;
using watabou::noosa::Texture;
using watabou::noosa::TextureFilm;
using watabou::noosa::particles::Emitter;
using watabou::utils::ColorMath;
using watabou::utils::PointF;
using watabou::utils::Random;

namespace {

// Java: private static final int SIZE = 7;
constexpr int SIZE = 7;

// Java's Math.sqrt is the double overload; the result is cast back to float at
// every call site. Keeping the cast explicit avoids selecting the C++ float
// overload, which would round differently.
float javaSqrt(float value) {
	return static_cast<float>(std::sqrt(static_cast<double>(value)));
}

// Java: (float)Math.cos( double )
float javaCos(float value) {
	return static_cast<float>(std::cos(static_cast<double>(value)));
}

}  // namespace

// Java's anonymous Emitter.Factory (:547-557): recycles a dead Speck child or
// creates one, then resets it with the captured type.
class Speck::SpeckFactory : public Emitter::Factory {
public:
	SpeckFactory(int type, bool lightMode) : type_(type), lightMode_(lightMode) {}

	void emit(Emitter& emitter, int index, float posX, float posY) override {
		// Java: Speck p = (Speck)emitter.recycle( Speck.class );
		spd::Ref<watabou::noosa::Gizmo> member = emitter.recycle();
		Speck* particle = nullptr;
		if (member) {
			// See the class note: the port's recycle() has no Class filter, so
			// this cast is Java's checked cast under the same contract.
			particle = static_cast<Speck*>(member.get());
		} else {
			// Java always does texture( Assets.Effects.SPECKS ); the Speck
			// constructor resolves an uninjected sheet through Texture::get
			// (the HAL asset loader at boot, null headless where reset()
			// then leaves the particle invisible). No texture is not an
			// error here.
			spd::Ref<Speck> fresh = spd::makeRef<Speck>(assetTexture_);
			emitter.add(fresh);
			particle = fresh.get();
		}
		// Java: p.reset( index, x, y, type );
		particle->reset(index, posX, posY, type_);
	}

	bool lightMode() const override { return lightMode_; }

private:
	int type_;
	bool lightMode_;
};

// Java: public Speck() (:86-95)
Speck::Speck(const spd::Ref<Texture>& tx) {
	// Java: texture( Assets.Effects.SPECKS ); -- an injected sheet wins.
	resolveSheet(tx);

	// Java: origin.set( SIZE / 2f );
	origin.set(SIZE / 2.0f);
}

// Retrying resolution shared by the constructor, reset() and film(): Java
// assumes the assets are always loaded, but the port can run a lookup before
// the HAL asset loader is installed. Keeping the miss out of the cache is the
// same contract BitmapCache/UiAtlas already keep.
void Speck::resolveSheet(const spd::Ref<Texture>& tx) {
	if (tx != nullptr) {
		assetTexture_ = tx;
	}
	if (assetTexture_ == nullptr) {
		assetTexture_ = Texture::get(Assets::Effects::SPECKS);
	}
	// Java: if (film == null) film = new TextureFilm( texture, SIZE, SIZE );
	if (film_ == nullptr && assetTexture_ != nullptr) {
		film_ = spd::makeRef<TextureFilm>(assetTexture_, SIZE, SIZE);
	}
	// A recycled particle created before a late install still has no texture;
	// adopt the now-available sheet (the frame is set by the caller).
	if (texture == nullptr && assetTexture_ != nullptr) {
		watabou::noosa::Image::setTexture(assetTexture_);
	}
}

// Java: public Speck image( int type ) (:97-111)
Speck& Speck::image(int type) {
	reset(0, 0, 0, type);

	left_ = lifespan_ = std::numeric_limits<float>::infinity();
	type_ = -1;

	resetColor();
	scale.set(1);
	speed.set(0);
	acc.set(0);
	angle = 0;
	angularSpeed = 0;

	return *this;
}

// Java: public void reset( int index, float x, float y, int type ) (:113-411)
void Speck::reset(int index, float posX, float posY, int type) {
	revive();

	type_ = type;
	if (film_ == nullptr || texture == nullptr) {
		// Retry a lookup that missed before the asset loader was installed
		// (the emitter recycles dead Specks, so this instance may predate it).
		resolveSheet(nullptr);
	}
	if (film_ == nullptr) {
		// Headless: no effects sheet, so there is no frame to show. Java would
		// NPE on the null film; the particle simply stays invisible here.
		return;
	}
	const watabou::utils::RectF* frameRect = nullptr;
	switch (type) {
	case DISCOVER:
	case RED_LIGHT:
	case YELLOW_LIGHT:
	case BLUE_LIGHT:
		frameRect = film_->get(LIGHT);
		break;
	case EVOKE:
	case MASK:
	case CROWN:
	case FORGE:
		frameRect = film_->get(STAR);
		break;
	case RATTLE:
		frameRect = film_->get(BONE);
		break;
	case JET:
	case TOXIC:
	case CORROSION:
	case PARALYSIS:
	case STENCH:
	case CONFUSION:
	case STORM:
	case DUST:
	case SMOKE:
	case BLIZZARD:
	case INFERNO:
		frameRect = film_->get(STEAM);
		break;
	case CALM:
		frameRect = film_->get(SCREAM);
		break;
	default:
		frameRect = film_->get(type);
	}
	// Java would NPE in Image.frame on a missing id.
	SPD_ASSERT(frameRect != nullptr, "Speck::reset: film has no such frame");
	if (frameRect != nullptr) {
		frame(*frameRect);
	}

	x = posX - origin.x;
	y = posY - origin.y;

	resetColor();
	scale.set(1);
	speed.set(0);
	acc.set(0);
	angle = 0;
	angularSpeed = 0;

	switch (type) {
	case HEALING:
		speed.set(0, -20);
		lifespan_ = 1.0f;
		break;

	case STAR: {
		// Java evaluates the arguments left to right; sequence the draws.
		const float starAngle = Random::Float(2 * 3.1415926f);
		const float starSpeed = Random::Float(128);
		speed.polar(starAngle, starSpeed);
	}
		acc.set(0, 128);
		angle = Random::Float(360);
		angularSpeed = Random::Float(-360, +360);
		lifespan_ = 1.0f;
		break;

	case FORGE: {
		// Java evaluates the arguments left to right; sequence the draws.
		const float forgeAngle = Random::Float(-3.1415926f);
		const float forgeSpeed = Random::Float(64);
		speed.polar(forgeAngle, forgeSpeed);
	}
		acc.set(0, 128);
		angle = Random::Float(360);
		angularSpeed = Random::Float(-360, +360);
		lifespan_ = 0.51f;
		break;

	case EVOKE:
		speed.polar(Random::Float(-3.1415926f), 50);
		acc.set(0, 50);
		angle = Random::Float(360);
		angularSpeed = Random::Float(-180, +180);
		lifespan_ = 1.0f;
		break;

	case MASK:
		speed.polar(index * 3.1415926f / 5, 50);
		acc.set(-speed.x, -speed.y);
		angle = index * 36;
		angularSpeed = 360;
		lifespan_ = 1.0f;
		break;

	case CROWN:
		acc.set(index % 2 == 0 ? Random::Float(-512, -256)
		                      : Random::Float(+256, +512),
		        0);
		angularSpeed = acc.x < 0 ? -180 : +180;
		lifespan_ = 0.5f;
		break;

	case RED_LIGHT:
		tint(0xFFCC0000);
		angle = Random::Float(360);
		angularSpeed = 90;
		lifespan_ = 1.0f;
		break;

	case LIGHT:
		angle = Random::Float(360);
		angularSpeed = 90;
		lifespan_ = 1.0f;
		break;

	case YELLOW_LIGHT:
		tint(0xFFDDDD00);
		angle = Random::Float(360);
		angularSpeed = 90;
		lifespan_ = 1.0f;
		break;

	case BLUE_LIGHT:
		tint(0xFF00CCFF);
		angle = Random::Float(360);
		angularSpeed = 90;
		lifespan_ = 1.0f;
		break;

	case DISCOVER:
		angle = Random::Float(360);
		angularSpeed = 90;
		lifespan_ = 0.5f;
		am = 0;
		break;

	case QUESTION:
		lifespan_ = 0.8f;
		break;

	case UP:
		speed.set(0, -20);
		lifespan_ = 1.0f;
		break;
	case DOWN:
		speed.set(0, 20);
		lifespan_ = 1.0f;
		break;

	case CALM:
		color(0, 1, 1);
		[[fallthrough]];
	case SCREAM:
		lifespan_ = 0.9f;
		break;

	case BONE:
		lifespan_ = 0.2f;
		speed.polar(Random::Float(2 * 3.1415926f), 24 / lifespan_);
		acc.set(0, 128);
		angle = Random::Float(360);
		angularSpeed = 360;
		break;

	case RATTLE:
		lifespan_ = 0.5f;
		speed.set(0, -100);
		acc.set(0, -2 * speed.y / lifespan_);
		angle = Random::Float(360);
		angularSpeed = 360;
		break;

	case WOOL:
		lifespan_ = 0.5f;
		speed.set(0, -50);
		angle = Random::Float(360);
		angularSpeed = Random::Float(-360, +360);
		break;

	case ROCK:
		angle = Random::Float(360);
		angularSpeed = Random::Float(-360, +360);
		scale.set(Random::Float(1, 2));
		speed.set(0, 64);
		lifespan_ = 0.2f;
		y -= speed.y * lifespan_;
		break;

	case NOTE:
		angularSpeed = Random::Float(-30, +30);
		speed.polar((angularSpeed - 90) * PointF::G2R, 30);
		lifespan_ = 1.0f;
		break;

	case CHANGE:
		angle = Random::Float(360);
		speed.polar((angle - 90) * PointF::G2R, Random::Float(4, 12));
		lifespan_ = 1.5f;
		break;

	case HEART:
		speed.set(static_cast<float>(Random::IntRange(-10, +10)), -40);
		angularSpeed = Random::Float(-45, +45);
		lifespan_ = 1.0f;
		break;

	case BUBBLE:
		speed.set(0, -15);
		scale.set(PixelScene::align(Random::Float(0.8f, 1)));
		lifespan_ = Random::Float(0.8f, 1.5f);
		break;

	case STEAM:
		speed.y = -Random::Float(10, 15);
		angularSpeed = Random::Float(+180);
		angle = Random::Float(360);
		lifespan_ = 1.0f;
		break;

	case JET:
		speed.y = +32;
		acc.y = -64;
		angularSpeed = Random::Float(180, 360);
		angle = Random::Float(360);
		lifespan_ = 0.5f;
		break;

	case TOXIC:
		hardlight(0x50FF60);
		angularSpeed = 30;
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 3.0f);
		break;

	case CORROSION:
		hardlight(0xAAAAAA);
		angularSpeed = 30;
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 3.0f);
		break;

	case PARALYSIS:
		hardlight(0xFFFF66);
		angularSpeed = -30;
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 3.0f);
		break;

	case STENCH:
		hardlight(0x003300);
		angularSpeed = -30;
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 3.0f);
		break;

	case CONFUSION:
		hardlight(static_cast<int>(Random::Int(0x1000000) | 0x000080));
		angularSpeed = Random::Float(-20, +20);
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 3.0f);
		break;

	case STORM:
		hardlight(0x8AD8D8);
		angularSpeed = Random::Float(-20, +20);
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 3.0f);
		break;

	case INFERNO:
		hardlight(0xEE7722);
		{
			// Java evaluates the operands left to right; sequence the draws.
			const float infernoSpeed = Random::Float(200, 300);
			const int infernoSign = Random::Int(2) == 0 ? -1 : 1;
			angularSpeed = infernoSpeed * infernoSign;
		}
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 3.0f);
		break;

	case BLIZZARD:
		hardlight(0xFFFFFF);
		{
			// Java evaluates the operands left to right; sequence the draws.
			const float blizzardSpeed = Random::Float(200, 300);
			const int blizzardSign = Random::Int(2) == 0 ? -1 : 1;
			angularSpeed = blizzardSpeed * blizzardSign;
		}
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 3.0f);
		break;

	case SMOKE:
		hardlight(0x000000);
		angularSpeed = 30;
		angle = Random::Float(360);
		lifespan_ = Random::Float(1.0f, 1.5f);
		break;

	case DUST:
		hardlight(0xFFFF66);
		angle = Random::Float(360);
		// Java evaluates the arguments left to right; sequence the draws.
		{
			const float dustAngle = Random::Float(2 * 3.1415926f);
			const float dustSpeed = Random::Float(16, 48);
			speed.polar(dustAngle, dustSpeed);
		}
		lifespan_ = 0.5f;
		break;

	case COIN:
		// Java evaluates the arguments left to right; sequence the draws.
		{
			const float coinAngle = -PointF::PI * Random::Float(0.3f, 0.7f);
			const float coinSpeed = Random::Float(48, 96);
			speed.polar(coinAngle, coinSpeed);
		}
		acc.y = 256;
		lifespan_ = -speed.y / acc.y * 2;
		break;
	}

	left_ = lifespan_;
}

// Java: @Override public void update() (:413-536)
void Speck::update() {
	Image::update();

	left_ -= Game::elapsed;
	if (left_ <= 0) {
		kill();
	} else {
		const float p = 1 - left_ / lifespan_;  // 0 -> 1

		switch (type_) {
		case STAR:
		case FORGE:
			scale.set(1 - p);
			am = p < 0.2f ? p * 5.0f : (1 - p) * 1.25f;
			break;

		case MASK:
		case CROWN:
			am = 1 - p * p;
			break;

		case EVOKE:
			[[fallthrough]];
		case HEALING:
			am = p < 0.5f ? 1 : 2 - p * 2;
			break;

		case RED_LIGHT:
		case YELLOW_LIGHT:
		case BLUE_LIGHT:
		case LIGHT:
			am = scale.set(p < 0.2f ? p * 5.0f : (1 - p) * 1.25f).x;
			break;

		case DISCOVER:
			am = 1 - p;
			scale.set((p < 0.5f ? p : 1 - p) * 2);
			break;

		case QUESTION:
			scale.set(javaSqrt(p < 0.5f ? p : 1 - p) * 3);
			break;

		case UP:
		case DOWN:
			scale.set(javaSqrt(p < 0.5f ? p : 1 - p) * 2);
			break;

		case CALM:
		case SCREAM:
			am = javaSqrt((p < 0.5f ? p : 1 - p) * 2.0f);
			scale.set(p * 7);
			break;

		case BONE:
		case RATTLE:
			am = p < 0.9f ? 1 : (1 - p) * 10;
			break;

		case ROCK:
			am = p < 0.2f ? p * 5 : 1;
			break;

		case NOTE:
			am = 1 - p * p;
			break;

		case WOOL:
			scale.set(1 - p);
			break;

		case CHANGE:
			am = javaSqrt((p < 0.5f ? p : 1 - p) * 2);
			scale.y = (1 + p) * 0.5f;
			scale.x = scale.y * javaCos(left_ * 15);
			break;

		case HEART:
			scale.set(1 - p);
			am = 1 - p * p;
			break;

		case BUBBLE:
			am = p < 0.2f ? p * 5 : 1;
			break;

		case STEAM:
		case TOXIC:
		case PARALYSIS:
		case CONFUSION:
		case STORM:
		case BLIZZARD:
		case INFERNO:
		case DUST:
			am = javaSqrt((p < 0.5f ? p : 1 - p) * 0.5f);
			scale.set(1 + p);
			break;

		case CORROSION:
			hardlight(ColorMath::interpolate(0xAAAAAA, 0xFF8800, p));
			[[fallthrough]];
		case STENCH:
		case SMOKE:
			am = javaSqrt(p < 0.5f ? p : 1 - p);
			scale.set(1 + p);
			break;

		case JET:
			am = (p < 0.5f ? p : 1 - p) * 2;
			scale.set(p * 1.5f);
			break;

		case COIN:
			scale.x = javaCos(left_ * 5);
			rm = gm = bm = (std::fabs(scale.x) + 1) * 0.5f;
			am = p < 0.9f ? 1 : (1 - p) * 10;
			break;
		}
	}
}

// Java: public static Emitter.Factory factory( int type ) (:538-540)
Emitter::Factory* Speck::factory(int type) {
	return factory(type, false);
}

// Java: public static Emitter.Factory factory( int type, boolean lightMode )
// (:542-562)
Emitter::Factory* Speck::factory(int type, bool lightMode) {
	// Java: Emitter.Factory factory = factories.get( type );
	spd::Ref<Emitter::Factory> cached = factories_.get(type);

	if (!cached) {
		// Java: new Emitter.Factory() { ... }
		cached = spd::makeRef<SpeckFactory>(type, lightMode);
		// Java: factories.put( type, factory );
		factories_.put(type, cached);
	}

	return cached.get();
}

void Speck::setTexture(const spd::Ref<Texture>& tx) {
	assetTexture_ = tx;
}

const TextureFilm* Speck::film() {
	if (film_ == nullptr) {
		// No instance to adopt the sheet into, but the film only needs the
		// shared asset: retry here too (StatusPane gates its star burst on
		// this accessor, so a late install must upgrade it).
		if (assetTexture_ == nullptr) {
			assetTexture_ = Texture::get(Assets::Effects::SPECKS);
		}
		if (assetTexture_ != nullptr) {
			film_ = spd::makeRef<TextureFilm>(assetTexture_, SIZE, SIZE);
		}
	}
	return film_.get();
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
