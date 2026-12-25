// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.BadgeBanner.
// See BadgeBanner.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PointF.h"

#include <algorithm>
#include <unordered_map>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Bitmap;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::Texture;
using watabou::noosa::TextureFilm;
using watabou::utils::Point;
using watabou::utils::PointF;

void BadgeBanner::setTexture(const spd::Ref<Texture>& badges) {
	assetTexture_ = badges;
	atlas_ = nullptr;
}

// Java reads Assets.Interfaces.BADGES directly; the port keeps the injection
// seam but defaults to the real asset (the Speck/FloatingText pattern).
const spd::Ref<Texture>& BadgeBanner::sheet() {
	if (assetTexture_ == nullptr) {
		assetTexture_ = Texture::get(Assets::Interfaces::BADGES);
	}
	return assetTexture_;
}

// Java: private BadgeBanner( int index ) (:52-64)
BadgeBanner::BadgeBanner(int badgeIndex) : Image(sheet()) {
	SPD_ASSERT(assetTexture_ != nullptr,
	           "BadgeBanner: no badges texture (no HAL asset loader and no "
	           "injected sheet)");

	if (!atlas_ && assetTexture_ != nullptr) {
		atlas_ = spd::makeRef<TextureFilm>(assetTexture_, SIZE, SIZE);
	}

	setup(badgeIndex);
}

// Java: public void setup( int index ) (:66-82)
void BadgeBanner::setup(int badgeIndex) {
	this->index = badgeIndex;

	// Java reads the static atlas built by the constructor; retry it while it
	// is missing so a late asset install upgrades an existing banner (the
	// UiAtlas late-loading rule).
	if (atlas_ == nullptr) {
		const spd::Ref<Texture>& badges = sheet();
		if (badges != nullptr) {
			atlas_ = spd::makeRef<TextureFilm>(badges, SIZE, SIZE);
		}
	}

	// Java: frame( atlas.get( index ) );
	if (atlas_ == nullptr) {
		// Java NPEs here; the port refuses loudly with the real cause.
		SPD_ASSERT(atlas_ != nullptr,
		           "BadgeBanner::setup: no badges atlas (no HAL asset loader "
		           "and no injected sheet)");
		return;
	}
	const watabou::utils::RectF* frameRect = atlas_->get(index);
	SPD_ASSERT(frameRect != nullptr, "BadgeBanner::setup: no such badge");
	if (frameRect != nullptr) {
		frame(*frameRect);
	}
	origin.set(width / 2, height / 2);

	alpha(0);
	scale.set(2 * DEFAULT_SCALE);

	state = State::FADE_IN;
	time = FADE_IN_TIME;

	// Java: Sample.INSTANCE.play( Assets.Sounds.BADGE );
	watabou::noosa::Sample::instance().play(Assets::Sounds::BADGE);
}

// Java: @Override public void update() (:84-128)
void BadgeBanner::update() {
	Image::update();

	time -= Game::elapsed;
	if (time >= 0) {
		switch (state) {
		case State::FADE_IN: {
			float p = time / FADE_IN_TIME;
			scale.set((1 + p) * DEFAULT_SCALE);
			alpha(1 - p);
			break;
		}
		case State::STATIC:
			break;
		case State::FADE_OUT:
			alpha(time / FADE_OUT_TIME);
			break;
		}
	} else {
		switch (state) {
		case State::FADE_IN:
			time = STATIC_TIME;
			state = State::STATIC;
			scale.set(DEFAULT_SCALE);
			alpha(1);
			highlight(*this, index);
			break;
		case State::STATIC:
			time = FADE_OUT_TIME;
			state = State::FADE_OUT;
			break;
		case State::FADE_OUT:
			killAndErase();
			break;
		}
	}
}

// Java: @Override public void kill() (:130-134)
void BadgeBanner::kill() {
	auto it = std::find(showing.begin(), showing.end(), this);
	if (it != showing.end()) {
		showing.erase(it);
	}
	Image::kill();
}

// Java: @Override public void destroy() (:136-140)
void BadgeBanner::destroy() {
	auto it = std::find(showing.begin(), showing.end(), this);
	if (it != showing.end()) {
		showing.erase(it);
	}
	Image::destroy();
}

namespace {

// Java: private static HashMap<Integer, Point> highlightPositions (:143) plus
// the static block that seeds MASTERY_COMBO with Point(3, 7) (:144). Badges is
// ported, so the atlas index comes from badgeImage() instead of the literal 68.
std::unordered_map<int, Point>& highlightPositions() {
	static std::unordered_map<int, Point> positions = {
	    {Badges::badgeImage(Badges::Badge::MASTERY_COMBO), Point(3, 7)}};
	return positions;
}

}  // namespace

// Java: public static void highlight( Image image, int index ) (:150-204)
void BadgeBanner::highlight(Image& image, int badgeIndex) {
	PointF p;

	auto& positions = highlightPositions();
	auto it = positions.find(badgeIndex);
	if (it != positions.end()) {
		p.x = static_cast<float>(it->second.x) * image.scale.x;
		p.y = static_cast<float>(it->second.y) * image.scale.y;
	} else {
		// Java: SmartTexture tx = TextureCache.get( Assets.Interfaces.BADGES );
		SPD_ASSERT(image.texture != nullptr,
		           "BadgeBanner::highlight: image has no texture");
		const Bitmap& tx = image.texture->bitmap();

		int size = 16;

		int cols = tx.width() / size;
		int row = badgeIndex / cols;
		int col = badgeIndex % cols;

		int x = 3;
		int y = 4;
		int bgColor = static_cast<int>(
		    tx.get(col * size + x, row * size + y));
		int curColor = 0;

		for (x = 3; x <= 12; x++) {
			curColor = static_cast<int>(
			    tx.get(col * size + x, row * size + y));
			if (curColor != bgColor) break;
		}

		if (curColor == bgColor) {
			y++;
			for (x = 3; x <= 12; x++) {
				curColor = static_cast<int>(
				    tx.get(col * size + x, row * size + y));
				if (curColor != bgColor) break;
			}
		}

		p.x = static_cast<float>(x) * image.scale.x;
		p.y = static_cast<float>(y) * image.scale.y;

		// erase+emplace instead of positions[badgeIndex] = ...: Point has a
		// user-declared copy constructor, so its implicit copy assignment is
		// deprecated (-Wdeprecated-copy), the same fix TextureFilm::add uses.
		positions.erase(badgeIndex);
		positions.emplace(badgeIndex, Point(x, y));
	}

	p.offset(-image.origin.x * (image.scale.x - 1),
	         -image.origin.y * (image.scale.y - 1));
	PointF imagePoint = image.point();
	p.offset(imagePoint);

	// Java: Speck star = new Speck(); star.reset( 0, p.x, p.y, Speck.DISCOVER );
	// star.camera = image.camera(); image.parent.add( star );
	// The Speck's effects sheet is the same host seam as the rest of Speck
	// (injected, or resolved through Texture::get); with no sheet it stays
	// textureless. A parentless image would NPE in Java, so it is skipped.
	if (image.parent != nullptr) {
		auto star = spd::makeRef<Speck>();
		star->reset(0, p.x, p.y, Speck::DISCOVER);
		star->camera_ = image.camera();
		image.parent->add(star);
	}
}

// Java: public static BadgeBanner show( int image ) (:206-210)
spd::Ref<BadgeBanner> BadgeBanner::show(int image) {
	// Java: BadgeBanner banner = new BadgeBanner(image); showing.add(banner);
	// The constructor is private, so the Ref is built with `new` (a static
	// member function has access; std::make_shared would not).
	spd::Ref<BadgeBanner> banner(new BadgeBanner(image));
	showing.push_back(banner.get());
	return banner;
}

// Java: public static boolean isShowingBadges() (:212-214)
bool BadgeBanner::isShowingBadges() {
	return !showing.empty();
}

// Java: public static Image image( int index ) (:216-223)
spd::Ref<Image> BadgeBanner::image(int badgeIndex) {
	// Java: Image image = new Image( Assets.Interfaces.BADGES );
	auto result = spd::makeRef<Image>(sheet());
	if (!atlas_ && assetTexture_ != nullptr) {
		atlas_ = spd::makeRef<TextureFilm>(assetTexture_, 16, 16);
	}
	if (atlas_) {
		const watabou::utils::RectF* frameRect = atlas_->get(badgeIndex);
		if (frameRect != nullptr) {
			result->frame(*frameRect);
		}
	}
	return result;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
