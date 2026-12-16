// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.
// TitleBackground. See TitleBackground.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::utils::Random;

// Java: TextureCache.get( Assets.Splashes.Title.* ). Each real atlas loads
// through BitmapCache when the HAL asset loader is installed; the placeholder
// keeps the real Java dimensions so the TextureFilms below slice exactly the
// same frames headlessly.
const spd::Ref<Texture>& archAtlas() {
	static spd::Ref<Texture> tx =
	    Texture::get(Assets::Splashes::Title::ARCHS);
	if (tx != nullptr) return tx;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(1024, 256, 0xFF808080u));
	return fallback;
}

const spd::Ref<Texture>& clusterAtlas() {
	static spd::Ref<Texture> tx =
	    Texture::get(Assets::Splashes::Title::BACK_CLUSTERS);
	if (tx != nullptr) return tx;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(512, 512, 0xFF808080u));
	return fallback;
}

const spd::Ref<Texture>& smallAtlas() {
	static spd::Ref<Texture> tx =
	    Texture::get(Assets::Splashes::Title::FRONT_SMALL);
	if (tx != nullptr) return tx;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(1024, 512, 0xFF808080u));
	return fallback;
}

const spd::Ref<Texture>& midAtlas() {
	static spd::Ref<Texture> tx =
	    Texture::get(Assets::Splashes::Title::MID_MIXED);
	if (tx != nullptr) return tx;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(2048, 1024, 0xFF808080u));
	return fallback;
}

// Java:
//   ARCH_FILM    = new TextureFilm( Title.ARCHS, 333, 100 );
//   CLUSTER_FILM = new TextureFilm( Title.BACK_CLUSTERS, 450, 250 );
//   SMALL_FILM   = new TextureFilm( Title.FRONT_SMALL, 112, 116 );
//   MID_FILM     = new TextureFilm( Title.MID_MIXED, 273, 242 );
TextureFilm& archFilm() {
	static TextureFilm film(archAtlas(), 333, 100);
	return film;
}
TextureFilm& clusterFilm() {
	static TextureFilm film(clusterAtlas(), 450, 250);
	return film;
}
TextureFilm& smallFilm() {
	static TextureFilm film(smallAtlas(), 112, 116);
	return film;
}
TextureFilm& midFilm() {
	static TextureFilm film(midAtlas(), 273, 242);
	return film;
}

// Java: TextureCache.createGradient( colors... ). The port has no gradient
// texture cache: build a 1 x N texture holding the exact ARGB stops. The
// renderer samples it nearest, so the overlay is banded instead of smooth --
// the same geometry and colours, only the interpolation is missing.
spd::Ref<Image> gradientImage(std::initializer_list<uint32_t> colors) {
	const int n = static_cast<int>(colors.size());
	auto bitmap = spd::makeRef<Bitmap>(1, n);
	int row = 0;
	for (const uint32_t color : colors) {
		bitmap->set(0, row++, color);
	}
	return spd::makeRef<Image>(spd::makeRef<Texture>(bitmap));
}

// Java's private static chance tables, cloned when exhausted.
constexpr int kArchCount = 6;
const float kInitArchChances[kArchCount] = {5, 5, 2, 2, 2, 2};
float archChances[kArchCount] = {5, 5, 2, 2, 2, 2};

constexpr int kClusterCount = 2;
const float kInitClusterChances[kClusterCount] = {2, 2};
float clusterChances[kClusterCount] = {2, 2};

constexpr int kMidCount = 24;
const float kInitMidChances[kMidCount] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
float midChances[kMidCount] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

constexpr int kSmallCount = 20;
const float kInitSmallChances[kSmallCount] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
float smallChances[kSmallCount] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

std::vector<int> lastMids;
std::vector<int> lastSmalls;

bool contains(const std::vector<int>& list, int value) {
	return std::find(list.begin(), list.end(), value) != list.end();
}

}  // namespace

// Java's static layer state.
spd::Ref<Group> TitleBackground::archLayer;
std::vector<spd::Ref<Image>> TitleBackground::archs;

std::vector<spd::Ref<Image>> TitleBackground::clusters;
spd::Ref<Group> TitleBackground::clusterLayer;

std::vector<spd::Ref<Image>> TitleBackground::clustersFar;
spd::Ref<Group> TitleBackground::clustersFarLayer;

std::vector<spd::Ref<Image>> TitleBackground::smallFars;
spd::Ref<Group> TitleBackground::smallFarLayer;

std::vector<spd::Ref<Image>> TitleBackground::mids1;
spd::Ref<Group> TitleBackground::mids1Layer;

std::vector<spd::Ref<Image>> TitleBackground::mids2;
spd::Ref<Group> TitleBackground::mids2Layer;

std::vector<spd::Ref<Image>> TitleBackground::smallCloses;
spd::Ref<Group> TitleBackground::smallCloseLayer;

bool TitleBackground::wasLandscape = false;
float TitleBackground::oldBaseScale = 1.0f;
float TitleBackground::oldWidth = 0.0f;
bool TitleBackground::wasInitialized = false;

// Java: public TitleBackground( int width, int height ) (:90-96)
TitleBackground::TitleBackground(int width, int height) {
	x_ = 0;
	y_ = 0;
	width_ = static_cast<float>(width);
	height_ = static_cast<float>(height);
	setupObjects();
}

// Java: public static void reset() (:80-88)
void TitleBackground::reset() {
	archs.clear();
	clusters.clear();
	clustersFar.clear();
	smallFars.clear();
	mids1.clear();
	mids2.clear();
	smallCloses.clear();
	wasInitialized = false;
}

// Java: protected void setupObjects() (:98-193)
void TitleBackground::setupObjects() {
	const bool landscape = width_ > height_;

	float scale = height_ / 450.0f;

	// Reset when the orientation (and therefore the scale) changes.
	// Faithful Java quirk: it nulls smallFarLayer, not smallFars, so the
	// small-far images are converted while the other layers are rebuilt.
	if (wasInitialized && landscape != wasLandscape) {
		archs.clear();
		clustersFar.clear();
		clusters.clear();
		smallFarLayer.reset();
		mids1.clear();
		mids2.clear();
		smallCloses.clear();
	}
	wasLandscape = landscape;

	archLayer = spd::makeRef<Group>();
	if (!wasInitialized) {
		archs.clear();
	} else {
		convertArchLayer(archs, archLayer, scale);
	}
	add(archLayer);

	auto darkness = gradientImage({0x00000000u, 0x11000000u, 0x22000000u,
	                              0x33000000u, 0x44000000u, 0x88000000u});
	darkness->angle = 90;
	darkness->x = width_;
	darkness->scale.x = height_ / 6.0f;
	darkness->scale.y = width_;
	add(darkness);

	if (!landscape) {
		scale /= 1.5f;
		oldBaseScale /= 1.5f;
	}

	density = width_ / (800.0f * scale);
	// Pull density 33% of the way toward 1 if it is beyond it.
	density = (density + 0.5f) / 1.5f;

	clustersFarLayer = spd::makeRef<Group>();
	setupLayer(clustersFar, clustersFarLayer, scale);
	add(clustersFarLayer);

	clusterLayer = spd::makeRef<Group>();
	setupLayer(clusters, clusterLayer, scale);
	add(clusterLayer);

	smallFarLayer = spd::makeRef<Group>();
	setupLayer(smallFars, smallFarLayer, scale);
	add(smallFarLayer);

	mids1Layer = spd::makeRef<Group>();
	setupLayer(mids1, mids1Layer, scale);
	add(mids1Layer);

	mids2Layer = spd::makeRef<Group>();
	setupLayer(mids2, mids2Layer, scale);
	add(mids2Layer);

	smallCloseLayer = spd::makeRef<Group>();
	setupLayer(smallCloses, smallCloseLayer, scale);
	add(smallCloseLayer);

	oldWidth = width_ / scale;
	if (!landscape) {
		scale *= 1.5f;
	}
	oldBaseScale = scale;

	wasInitialized = true;
}

// Java's per-layer "if ( list == null ) new ArrayList else convert".
void TitleBackground::setupLayer(
    std::vector<spd::Ref<Image>>& list, const spd::Ref<Group>& group,
    float scale) {
	if (!wasInitialized) {
		list.clear();
	} else {
		convertFloatingLayer(list, group, scale, oldWidth);
	}
}

// Java: protected Image convertImage( Image oldImg, float newBaseScale )
// (:198-209)
spd::Ref<Image> TitleBackground::convertImage(
    const spd::Ref<Image>& oldImg, float newBaseScale) {
	spd::Ref<Image> newImg = spd::makeRef<Image>(oldImg->texture);
	newImg->frame(oldImg->frame());
	const float oldScale = oldImg->scale.x / oldBaseScale;
	newImg->scale.set(newBaseScale * oldScale);
	newImg->brightness(oldImg->rm);
	const float scaleDiff = newImg->scale.y / oldImg->scale.y;
	newImg->x = oldImg->x * scaleDiff;
	newImg->y = oldImg->y * scaleDiff;
	newImg->angle = oldImg->angle;
	return newImg;
}

// Java: protected void convertArchLayer( ArrayList<Image> layerList,
//     Group layerGroup, float newBaseScale ) (:211-233)
void TitleBackground::convertArchLayer(
    std::vector<spd::Ref<Image>>& layerList,
    const spd::Ref<Group>& layerGroup, float newBaseScale) {
	const std::vector<spd::Ref<Image>> oldImages = layerList;
	layerList.clear();
	for (std::size_t i = 0; i < oldImages.size(); i++) {
		const spd::Ref<Image>& oldArch = oldImages[i];
		spd::Ref<Image> newArch = convertImage(oldArch, newBaseScale);
		layerList.push_back(newArch);
		layerGroup->add(newArch);
		// If at the end of a row and not at the end of the list, add archs.
		while (newArch->x + newArch->widthScaled() < width_ &&
		       (i == oldImages.size() - 1 ||
		        oldImages[i + 1]->y != oldArch->y)) {
			spd::Ref<Image> extraArch = spd::makeRef<Image>(archAtlas());
			extraArch->frame(getArchFrame());
			extraArch->scale.set(newBaseScale);
			extraArch->x = newArch->x + newArch->widthScaled();
			extraArch->x -= 9 * newArch->scale.x;  // still inset here
			extraArch->y = newArch->y;             // y inset already done
			layerList.push_back(extraArch);
			layerGroup->add(extraArch);
			newArch = extraArch;
		}
	}
}

// Java: protected void convertFloatingLayer( ArrayList<Image> layerList,
//     Group layerGroup, float newBaseScale, float oldWidth ) (:235-249)
void TitleBackground::convertFloatingLayer(
    std::vector<spd::Ref<Image>>& layerList,
    const spd::Ref<Group>& layerGroup, float newBaseScale,
    float oldWidthValue) {
	const std::vector<spd::Ref<Image>> oldImages = layerList;
	layerList.clear();

	const float xShift = (width_ / newBaseScale) / oldWidthValue;
	for (const spd::Ref<Image>& oldImage : oldImages) {
		spd::Ref<Image> newImage = convertImage(oldImage, newBaseScale);
		if (newImage->x > 0) {
			newImage->x *= xShift;
		}
		layerList.push_back(newImage);
		layerGroup->add(newImage);
	}
}

// Java: @Override public synchronized void update() (:253-280)
void TitleBackground::update() {
	watabou::noosa::ui::Component::update();

	float scale = height_ / 450.0f;
	float shift = watabou::noosa::Game::elapsed * SCROLL_SPEED * scale;

	if (width_ <= height_) {
		shift /= 1.5f;
	}
	updateArchLayer(scale, shift);
	if (width_ <= height_) {
		scale /= 1.5f;
	}
	shift *= 1.33f;
	updateClusterFarLayer(scale, shift);
	shift *= 1.5f;
	updateClusterLayer(scale, shift);
	shift *= 1.33f;
	updateFarSmallLayer(scale, shift);
	shift *= 1.33f;
	updateMid1Layer(scale, shift);
	shift *= 1.33f;
	updateMid2Layer(scale, shift);
	shift *= 1.33f;
	updateFrontSmallLayer(scale, shift);
}

// ------------------------------------------------------------ arch layer --

// Java: public RectF getArchFrame() (:287-297)
watabou::utils::RectF TitleBackground::getArchFrame() {
	int tile = Random::chances(archChances, kArchCount);
	if (tile == -1) {
		std::copy(kInitArchChances, kInitArchChances + kArchCount,
		          archChances);
		tile = Random::chances(archChances, kArchCount);
	}
	archChances[tile]--;

	return *archFilm().get(tile);
}

// Java: private void updateArchLayer( float scale, float shift ) (:299-339)
void TitleBackground::updateArchLayer(float scale, float shift) {
	float bottom = 0;

	// Pass over existing archs, raise them.
	for (const spd::Ref<Image>& arch : archs) {
		arch->y -= shift;
		if (arch->y + arch->heightScaled() < 0) {
			toMove.push_back(arch);
		} else if (arch->y + arch->heightScaled() > bottom) {
			bottom = arch->y + arch->heightScaled();
		}
	}

	// Move archs that scrolled off camera to the bottom.
	if (!toMove.empty()) {
		// One row.
		for (const spd::Ref<Image>& arch : toMove) {
			arch->frame(getArchFrame());
			arch->y = bottom - 5 * scale;
		}
		bottom += 100 * scale;  // arch height
		toMove.clear();
	}

	// If not low enough, add more arch layers.
	while (bottom < height_) {
		float left = -5 + (-33.334f * Random::Int(1, 9) * scale);
		while (left < width_) {
			spd::Ref<Image> arch = spd::makeRef<Image>(archAtlas());
			arch->frame(getArchFrame());
			arch->scale.set(scale);
			arch->x = left;
			arch->y = bottom - 5 * scale;
			archLayer->add(arch);
			archs.push_back(arch);
			left += arch->widthScaled() - (9 * scale);
		}
		bottom += 100 * scale;  // arch height
	}
}

// --------------------------------------------------------- cluster layer --

// Java: public RectF getClusterFrame() (:346-356)
watabou::utils::RectF TitleBackground::getClusterFrame() {
	int tile = Random::chances(clusterChances, kClusterCount);
	if (tile == -1) {
		std::copy(kInitClusterChances,
		          kInitClusterChances + kClusterCount, clusterChances);
		tile = Random::chances(clusterChances, kClusterCount);
	}
	clusterChances[tile]--;

	return *clusterFilm().get(tile);
}

// Java: private void updateClusterFarLayer( float scale, float shift )
// (:358-411)
void TitleBackground::updateClusterFarLayer(float scale, float shift) {
	float bottom = 0;
	float lastX = 0;

	for (const spd::Ref<Image>& cluster : clustersFar) {
		cluster->y -= shift;
		if (cluster->y + cluster->heightScaled() < -20) {
			toMove.push_back(cluster);
		} else if (cluster->y + cluster->heightScaled() > bottom) {
			bottom = cluster->y + cluster->heightScaled();
			lastX = cluster->x;
		}
	}

	if (!toMove.empty()) {
		for (const spd::Ref<Image>& cluster : toMove) {
			cluster->frame(getClusterFrame());
			float flex = 0;
			do {
				cluster->x = Random::Float(
				    -cluster->widthScaled() / 3.0f,
				    width_ - 2 * cluster->widthScaled() / 3.0f);
				flex += 1;
			} while (std::abs(cluster->x - lastX) <
			         density * (cluster->widthScaled() / 2.0f - flex));
			cluster->y = bottom - cluster->heightScaled() +
			             Random::Float(cluster->heightScaled() / 2.0f,
			                           cluster->heightScaled()) /
			                 density;
			cluster->angle = Random::Float(-20, 20);
			bottom = cluster->y + cluster->heightScaled();
			lastX = cluster->x;
		}
		toMove.clear();
	}

	// Clusters are 250 tall, add a bit for safety.
	const float padding = 300 - (300 / 2.0f / density);
	while (bottom < (height_ + padding)) {
		spd::Ref<Image> cluster = spd::makeRef<Image>(clusterAtlas());
		cluster->frame(getClusterFrame());
		cluster->scale.set(scale * 0.5f);

		float flex = 0;
		do {
			cluster->x = Random::Float(
			    -cluster->widthScaled() / 3.0f,
			    width_ - 2 * cluster->widthScaled() / 3.0f);
			flex += 1;
		} while (std::abs(cluster->x - lastX) <
		         density * (cluster->widthScaled() / 2.0f - flex));
		cluster->y = bottom - cluster->heightScaled() +
		             Random::Float(cluster->heightScaled() / 2.0f,
		                           cluster->heightScaled()) /
		                 density;
		cluster->angle = Random::Float(-20, 20);

		cluster->brightness(0.5f);

		clustersFar.push_back(cluster);
		clustersFarLayer->add(cluster);

		bottom = cluster->y + cluster->heightScaled();
		lastX = cluster->x;
	}
}

// Java: private void updateClusterLayer( float scale, float shift )
// (:413-466)
void TitleBackground::updateClusterLayer(float scale, float shift) {
	float bottom = 0;
	float lastX = 0;

	for (const spd::Ref<Image>& cluster : clusters) {
		cluster->y -= shift;
		if (cluster->y + cluster->heightScaled() < -20) {
			toMove.push_back(cluster);
		} else if (cluster->y + cluster->heightScaled() > bottom) {
			bottom = cluster->y + cluster->heightScaled();
			lastX = cluster->x;
		}
	}

	if (!toMove.empty()) {
		for (const spd::Ref<Image>& cluster : toMove) {
			cluster->frame(getClusterFrame());
			float flex = 0;
			do {
				cluster->x = Random::Float(
				    -cluster->widthScaled() / 3.0f,
				    width_ - 2 * cluster->widthScaled() / 3.0f);
				flex += 1;
			} while (std::abs(cluster->x - lastX) <
			         density * (cluster->widthScaled() / 2.0f - flex));
			cluster->y = bottom - cluster->heightScaled() +
			             Random::Float(cluster->heightScaled() / 2.0f,
			                           cluster->heightScaled()) /
			                 density;
			cluster->angle = Random::Float(-20, 20);
			bottom = cluster->y + cluster->heightScaled();
			lastX = cluster->x;
		}
		toMove.clear();
	}

	// Clusters are 250 tall, add a bit for safety.
	const float padding = 300 - (300 / 2.0f / density);
	while (bottom < (height_ + padding)) {
		spd::Ref<Image> cluster = spd::makeRef<Image>(clusterAtlas());
		cluster->frame(getClusterFrame());
		cluster->scale.set(scale);

		float flex = 0;
		do {
			cluster->x = Random::Float(
			    -cluster->widthScaled() / 3.0f,
			    width_ - 2 * cluster->widthScaled() / 3.0f);
			flex += 1;
		} while (std::abs(cluster->x - lastX) <
		         density * (cluster->widthScaled() / 2.0f - flex));
		cluster->y = bottom - cluster->heightScaled() +
		             Random::Float(cluster->heightScaled() / 2.0f,
		                           cluster->heightScaled()) /
		                 density;
		cluster->angle = Random::Float(-20, 20);

		cluster->brightness(0.75f);

		clusters.push_back(cluster);
		clusterLayer->add(cluster);

		bottom = cluster->y + cluster->heightScaled();
		lastX = cluster->x;
	}
}

// ------------------------------------------------------------ mid layers --

// Java: public RectF getMidFrame() (:475-493)
watabou::utils::RectF TitleBackground::getMidFrame() {
	int tile = -1;
	do {
		tile = Random::chances(midChances, kMidCount);
		if (tile == -1) {
			std::copy(kInitMidChances, kInitMidChances + kMidCount,
			          midChances);
			tile = Random::chances(midChances, kMidCount);
		}
	} while (contains(lastMids, tile));
	midChances[tile]--;

	lastMids.insert(lastMids.begin(), tile);
	if (lastMids.size() >= 20) {
		lastMids.erase(lastMids.begin() + 19);
	}

	return *midFilm().get(tile);
}

// Java: private void updateMid1Layer( float scale, float shift ) (:495-548)
void TitleBackground::updateMid1Layer(float scale, float shift) {
	float bottom = 0;
	float lastX = 0;

	for (const spd::Ref<Image>& mid : mids1) {
		mid->y -= shift;
		if (mid->y + mid->heightScaled() < -20) {
			toMove.push_back(mid);
		} else if (mid->y + mid->heightScaled() > bottom) {
			bottom = mid->y + mid->heightScaled();
			lastX = mid->x;
		}
	}

	if (!toMove.empty()) {
		for (const spd::Ref<Image>& mid : toMove) {
			mid->frame(getMidFrame());
			mid->scale.set(scale * Random::Float(0.75f, 1.25f));
			float flex = 0;
			do {
				mid->x = Random::Float(
				    -mid->widthScaled() / 3.0f,
				    width_ - 2 * mid->widthScaled() / 3.0f);
				flex += 1;
			} while (std::abs(mid->x - lastX) <
			         density * (mid->widthScaled() * 0.75f - flex));
			mid->y = bottom - mid->heightScaled() +
			         Random::Float(mid->heightScaled() * 0.75f,
			                       mid->heightScaled()) /
			             density;
			mid->angle = Random::Float(-20, 20);
			bottom = mid->y + mid->heightScaled();
			lastX = mid->x;
		}
		toMove.clear();
	}

	// Mids are ~250 tall, add a bit for safety.
	const float padding = 300 - (300 / 2.0f / density);
	while (bottom < (height_ + padding)) {
		spd::Ref<Image> mid = spd::makeRef<Image>(midAtlas());
		mid->frame(getMidFrame());
		mid->scale.set(scale * Random::Float(0.75f, 1.25f));
		mid->brightness(0.9f);

		float flex = 0;
		do {
			mid->x = Random::Float(
			    -mid->widthScaled() / 3.0f,
			    width_ - 2 * mid->widthScaled() / 3.0f);
			flex += 1;
		} while (std::abs(mid->x - lastX) <
		         density * (mid->widthScaled() * 0.75f - flex));
		mid->y = bottom - mid->heightScaled() +
		         Random::Float(mid->heightScaled() / 2.0f,
		                       mid->heightScaled()) /
		             density;
		mid->angle = Random::Float(-20, 20);

		mids1.push_back(mid);
		mids1Layer->add(mid);

		bottom = mid->y + mid->heightScaled();
		lastX = mid->x;
	}
}

// Java: private void updateMid2Layer( float scale, float shift ) (:550-602)
void TitleBackground::updateMid2Layer(float scale, float shift) {
	float bottom = 0;
	float lastX = 0;

	for (const spd::Ref<Image>& mid : mids2) {
		mid->y -= shift;
		if (mid->y + mid->heightScaled() < -20) {
			toMove.push_back(mid);
		} else if (mid->y + mid->heightScaled() > bottom) {
			bottom = mid->y + mid->heightScaled();
			lastX = mid->x;
		}
	}

	if (!toMove.empty()) {
		for (const spd::Ref<Image>& mid : toMove) {
			mid->frame(getMidFrame());
			mid->scale.set(scale * Random::Float(1.25f, 1.75f));
			float flex = 0;
			do {
				mid->x = Random::Float(
				    -mid->widthScaled() / 3.0f,
				    width_ - 2 * mid->widthScaled() / 3.0f);
				flex += 1;
			} while (std::abs(mid->x - lastX) <
			         density * (mid->widthScaled() * 0.75f - flex));
			mid->y = bottom - mid->heightScaled() +
			         Random::Float(mid->heightScaled() / 2.0f,
			                       mid->heightScaled()) /
			             density;
			mid->angle = Random::Float(-20, 20);
			bottom = mid->y + mid->heightScaled();
			lastX = mid->x;
		}
		toMove.clear();
	}

	// Mids are ~250 tall, add a bit for safety.
	const float padding = 300 - (300 / 2.0f / density);
	while (bottom < (height_ + padding)) {
		spd::Ref<Image> mid = spd::makeRef<Image>(midAtlas());
		mid->frame(getMidFrame());
		mid->scale.set(scale * Random::Float(1.25f, 1.75f));

		float flex = 0;
		do {
			mid->x = Random::Float(
			    -mid->widthScaled() / 3.0f,
			    width_ - 2 * mid->widthScaled() / 3.0f);
			flex += 1;
		} while (std::abs(mid->x - lastX) <
		         density * (mid->widthScaled() * 0.75f - flex));
		mid->y = bottom - mid->heightScaled() +
		         Random::Float(mid->heightScaled() / 2.0f,
		                       mid->heightScaled()) /
		             density;
		mid->angle = Random::Float(-20, 20);

		mids2.push_back(mid);
		mids2Layer->add(mid);

		bottom = mid->y + mid->heightScaled();
		lastX = mid->x;
	}
}

// ---------------------------------------------------------- small layers --

// Java: public RectF getSmallFrame() (:611-629)
watabou::utils::RectF TitleBackground::getSmallFrame() {
	int tile = -1;
	do {
		tile = Random::chances(smallChances, kSmallCount);
		if (tile == -1) {
			std::copy(kInitSmallChances, kInitSmallChances + kSmallCount,
			          smallChances);
			tile = Random::chances(smallChances, kSmallCount);
		}
	} while (contains(lastSmalls, tile));
	smallChances[tile]--;

	lastSmalls.insert(lastSmalls.begin(), tile);
	if (lastSmalls.size() >= 15) {
		lastSmalls.erase(lastSmalls.begin() + 14);
	}

	return *smallFilm().get(tile);
}

// Java: private void updateFarSmallLayer( float scale, float shift )
// (:631-684)
void TitleBackground::updateFarSmallLayer(float scale, float shift) {
	float bottom = 0;
	float lastX = 0;

	for (const spd::Ref<Image>& small : smallFars) {
		small->y -= shift;
		if (small->y + small->heightScaled() < -20) {
			toMove.push_back(small);
		} else if (small->y + small->heightScaled() > bottom) {
			bottom = small->y + small->heightScaled();
			lastX = small->x;
		}
	}

	if (!toMove.empty()) {
		for (const spd::Ref<Image>& small : toMove) {
			small->frame(getSmallFrame());
			small->scale.set(scale * Random::Float(0.75f, 1.25f));
			float flex = 0;
			do {
				small->x = Random::Float(
				    small->widthScaled() / 3.0f,
				    width_ - 4 * small->widthScaled() / 3.0f);
				flex += 1;
			} while (std::abs(small->x - lastX) <
			         density * (small->widthScaled() - flex));
			small->y = bottom - small->heightScaled() / 2.0f +
			           Random::Float(small->heightScaled() / 2.0f,
			                         small->heightScaled()) /
			               density;
			small->angle = Random::Float(-20, 20);
			bottom = small->y + small->heightScaled();
			lastX = small->x;
		}
		toMove.clear();
	}

	// Smalls are ~115 tall, add a bit for safety.
	const float padding = 150 - (150 / 2.0f / density);
	while (bottom < (height_ + padding)) {
		spd::Ref<Image> small = spd::makeRef<Image>(smallAtlas());
		small->frame(getSmallFrame());
		small->scale.set(scale * Random::Float(0.75f, 1.25f));
		small->brightness(0.8f);

		float flex = 0;
		do {
			small->x = Random::Float(
			    small->widthScaled() / 3.0f,
			    width_ - 4 * small->widthScaled() / 3.0f);
			flex += 1;
		} while (std::abs(small->x - lastX) <
		         density * (small->widthScaled() - flex));
		small->y = bottom - small->heightScaled() / 2.0f +
		           Random::Float(small->heightScaled() / 2.0f,
		                         small->heightScaled()) /
		               density;
		small->angle = Random::Float(-20, 20);

		smallFars.push_back(small);
		smallFarLayer->add(small);

		bottom = small->y + small->heightScaled();
		lastX = small->x;
	}
}

// Java: private void updateFrontSmallLayer( float scale, float shift )
// (:686-738)
void TitleBackground::updateFrontSmallLayer(float scale, float shift) {
	float bottom = 0;
	float lastX = 0;

	for (const spd::Ref<Image>& small : smallCloses) {
		small->y -= shift;
		if (small->y + small->heightScaled() < -20) {
			toMove.push_back(small);
		} else if (small->y + small->heightScaled() > bottom) {
			bottom = small->y + small->heightScaled();
			lastX = small->x;
		}
	}

	if (!toMove.empty()) {
		for (const spd::Ref<Image>& small : toMove) {
			small->frame(getSmallFrame());
			small->scale.set(scale * Random::Float(2.0f, 2.5f));
			float flex = 0;
			do {
				small->x = Random::Float(
				    -small->widthScaled() / 3.0f,
				    width_ - 2 * small->widthScaled() / 3.0f);
				flex += 1;
			} while (std::abs(small->x - lastX) <
			         density * (small->widthScaled() - flex));
			small->y = bottom - small->heightScaled() +
			           Random::Float(small->heightScaled() / 2.0f,
			                         small->heightScaled()) /
			               density;
			small->angle = Random::Float(-20, 20);
			bottom = small->y + small->heightScaled();
			lastX = small->x;
		}
		toMove.clear();
	}

	// Smalls are ~115 tall, add a bit for safety.
	const float padding = 150 - (150 / 2.0f / density);
	while (bottom < (height_ + padding)) {
		spd::Ref<Image> small = spd::makeRef<Image>(smallAtlas());
		small->frame(getSmallFrame());
		small->scale.set(scale * Random::Float(2.0f, 2.5f));

		float flex = 0;
		do {
			small->x = Random::Float(
			    -small->widthScaled() / 3.0f,
			    width_ - 2 * small->widthScaled() / 3.0f);
			flex += 1;
		} while (std::abs(small->x - lastX) <
		         density * (small->widthScaled() - flex));
		small->y = bottom - small->heightScaled() +
		           Random::Float(small->heightScaled() / 2.0f,
		                         small->heightScaled()) /
		               density;
		small->angle = Random::Float(-20, 20);

		smallCloses.push_back(small);
		smallCloseLayer->add(small);

		bottom = small->y + small->heightScaled();
		lastX = small->x;
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
