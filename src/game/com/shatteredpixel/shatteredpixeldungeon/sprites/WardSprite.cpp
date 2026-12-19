// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.WardSprite.
// See WardSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfWarding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// The dotted JVM names of WandOfWarding.Ward and its WardSentry subclass.
constexpr const char* kWardName =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands."
    "WandOfWarding$Ward";
constexpr const char* kWardSentryName =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands."
    "WandOfWarding$Ward$WardSentry";

// Java's `ch instanceof WandOfWarding.Ward` (WardSentry is a Ward).
bool isWard(const Char* ch) {
	if (ch == nullptr) {
		return false;
	}
	const char* const name = ch->javaClassName();
	return std::strcmp(name, kWardName) == 0 ||
	       std::strcmp(name, kWardSentryName) == 0;
}

// Java's `(WandOfWarding.Ward) ch`.
items::wands::WandOfWarding::Ward* asWard(Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null",
		                        where);
	}
	if (!isWard(ch)) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not a WandOfWarding.Ward (Java's cast would "
		    "throw)",
		    where, ch->javaClassName());
	}
	return static_cast<items::wands::WandOfWarding::Ward*>(ch);
}

// Java: new AlphaTweener( this, 0, 2f ) { onComplete ->
//     WardSprite.this.killAndErase(); parent.erase(this); } (:90-96).
class WardFadeTweener : public watabou::noosa::tweeners::AlphaTweener {
public:
	WardFadeTweener(WardSprite* sprite, float alpha, float time)
	    : AlphaTweener(sprite, alpha, time), sprite_(sprite) {}

protected:
	void onComplete() override {
		// Java: WardSprite.this.killAndErase(); parent.erase( this );
		sprite_->killAndErase();
		// parent.erase(this) is omitted: the group drops its Ref while this
		// update() is still running (see WardSprite.h).
	}

private:
	WardSprite* sprite_;
};

// Java: texture.uvRect( left, top, right, bottom ) for the WARDS sheet. The
// ids are 1..6, matching the tier index; when the sheet is unavailable the
// synthetic 64x16 grid keeps every tier frame's exact pixel size.
watabou::noosa::TextureFilm wardFilm(
    const spd::Ref<watabou::noosa::Texture>& texture) {
	watabou::noosa::TextureFilm film =
	    texture != nullptr
	        ? watabou::noosa::TextureFilm(texture, 64, 16)
	        : watabou::noosa::TextureFilm(
	              64 * headless::SHEET_CELLS, 16 * headless::SHEET_CELLS, 64,
	              16);
	film.add(1, 0, 0, 9, 10);
	film.add(2, 10, 0, 21, 12);
	film.add(3, 22, 0, 37, 16);
	film.add(4, 38, 0, 44, 13);
	film.add(5, 45, 0, 51, 15);
	film.add(6, 52, 0, 60, 15);
	return film;
}

// The synthetic film's sheet dimensions for a 64x16 grid: the normalized tier
// frames are expressed against these when no texture is loaded.
constexpr float kFilmTexWidth =
    64.0f * static_cast<float>(headless::SHEET_CELLS);
constexpr float kFilmTexHeight =
    16.0f * static_cast<float>(headless::SHEET_CELLS);

}  // namespace

// Java: public WardSprite() (:39-61)
WardSprite::WardSprite() {
	// Java: texture(Assets.Sprites.WARDS );
	setTexture(watabou::noosa::Texture::get(Assets::Sprites::WARDS));
	const watabou::noosa::TextureFilm film = wardFilm(texture);

	for (int tier = 1; tier <= 6; ++tier) {
		tierIdles[tier] = headless::animation(1, true, film, {tier});
	}
}

// Java: @Override public void zap( int pos ) (:63-77)
void WardSprite::zap(int pos) {
	idle();
	flash();
	// Java: emitter().burst(MagicMissile.WardParticle.UP, 2);
	watabou::noosa::particles::Emitter* const emitter = this->emitter();
	if (emitter != nullptr) {
		emitter->burst(effects::MagicMissile::WardParticle::UP, 2);
	}
	if (Actor::findChar(pos) != nullptr) {
		Char* const target = Actor::findChar(pos);
		if (target->sprite == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "WardSprite::zap(): Actor.findChar(pos).sprite is null "
			    "(WardSprite.java:70)");
		}
		if (parent != nullptr) {
			parent->add(spd::makeRef<effects::Beam::DeathRay>(
			    center(), target->sprite->center()));
		}
	} else {
		if (parent != nullptr) {
			parent->add(spd::makeRef<effects::Beam::DeathRay>(
			    center(), tiles::DungeonTilemap::raisedTileCenterToWorld(
			                  pos)));
		}
	}
	// Java: Sample.INSTANCE.play( Assets.Sounds.RAY );
	watabou::noosa::Sample::instance().play(Assets::Sounds::RAY);
	asWard(ch, "WardSprite::zap")->onZapComplete();
}

// Java: @Override public void turnTo(int from, int to) (:79-82)
void WardSprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
	// do nothing
}

// Java: @Override public void die() (:84-98)
void WardSprite::die() {
	MobSprite::die();
	// cancels die animation and fades out immediately
	// Java: play( idle, true ); -- MovieClip's two-argument overload.
	watabou::noosa::MovieClip::play(idle_, true);
	// Java: emitter().burst(MagicMissile.WardParticle.UP, 10);
	watabou::noosa::particles::Emitter* const emitter = this->emitter();
	if (emitter != nullptr) {
		emitter->burst(effects::MagicMissile::WardParticle::UP, 10);
	}
	// Java: parent.add( new AlphaTweener( this, 0, 2f ) {...} );
	if (parent != nullptr) {
		parent->add(spd::makeRef<WardFadeTweener>(this, 0.0f, 2.0f));
	}
}

// Java: @Override public void resetColor() (:100-109)
void WardSprite::resetColor() {
	CharSprite::resetColor();
	if (isWard(ch)) {
		items::wands::WandOfWarding::Ward* const ward =
		    asWard(ch, "WardSprite::resetColor");
		if (ward->tier <= 3) {
			brightness(std::max(
			    0.2f, 1.0f - (static_cast<float>(ward->totalZaps) /
			                  static_cast<float>(2 * ward->tier - 1))));
		}
	}
}

// Java: @Override public void linkVisuals(Char ch) (:111-119)
void WardSprite::linkVisuals(Char& ch) {
	if (isWard(&ch)) {
		updateTier(asWard(&ch, "WardSprite::linkVisuals")->tier);
	} else {
		updateTier(5);  // defaults to 5
	}
}

// Java: public void updateTier(int tier) (:121-147)
void WardSprite::updateTier(int tier) {
	if (tier < 0 || tier >= 7) {
		spd::throwJavaException(
		    "ArrayIndexOutOfBoundsException",
		    "WardSprite::updateTier(): tierIdles[%d], length 7", tier);
	}
	if (tierIdles[tier] == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "WardSprite::updateTier(): tierIdles[%d] is null (Java NPE'd "
		    "at idle.clone(), WardSprite.java:124)",
		    tier);
	}

	idle_ = tierIdles[tier];
	run_ = headless::clone(idle_);
	attack_ = headless::clone(idle_);
	die_ = headless::clone(idle_);

	// always render first
	if (parent != nullptr) {
		parent->sendToBack(this);
	}

	resetColor();
	if (ch != nullptr) {
		place(ch->pos);
	}
	idle();

	// Java's Image.frame derives width/height from the real texture. The tier
	// frames are installed directly (not through Image::frame), so apply the
	// exact pixel size here: the real sheet's dimensions when it is loaded,
	// the synthetic film's grid otherwise.
	const watabou::utils::RectF& frame = idle_->frames[0];
	const float texWidth =
	    texture != nullptr ? static_cast<float>(texture->width()) : kFilmTexWidth;
	const float texHeight = texture != nullptr
	                            ? static_cast<float>(texture->height())
	                            : kFilmTexHeight;
	width = frame.width() * texWidth;
	height = frame.height() * texHeight;

	if (tier <= 3) {
		shadowWidth = 1.0f;
		shadowHeight = 1.0f;
		// center of the cell
		perspectiveRaise = (16 - heightScaled()) / 32.0f;
	} else {
		shadowWidth = 1.2f;
		shadowHeight = 0.25f;
		perspectiveRaise = 6 / 16.0f;  // 6 pixels
	}
}

// Java: @Override public void place(int cell) (:151-154)
void WardSprite::place(int cell) {
	CharSprite::place(cell);
	baseY = y;
}

// Java: @Override public void update() (:156-165)
void WardSprite::update() {
	MobSprite::update();
	// if tier is greater than 3
	if (perspectiveRaise >= 6 / 16.0f && !paused) {
		if (std::isnan(baseY)) {
			baseY = y;
		}
		// Java: (float) Math.sin(Game.timeTotal) -- computed in double, like
		// java.lang.Math.
		const float wave = static_cast<float>(
		    std::sin(static_cast<double>(watabou::noosa::Game::timeTotal)));
		y = baseY + wave;
		shadowOffset = 0.25f - 0.8f * wave;
	}
}

// Java: @Override public int blood() (:167-169)
int WardSprite::blood() {
	return 0xFFCC33FF;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
