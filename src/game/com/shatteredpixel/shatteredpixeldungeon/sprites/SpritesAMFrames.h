// SPD C++17 port -- headless sprite-frame helpers for the wave 34B A-M batch.
//
// WHY THIS EXISTS
//   Every Java mob sprite builds its animations from a TextureFilm sliced out
//   of a texture in Assets.Sprites.*. Neither Assets nor TextureCache exists in
//   this build, so a sprite cannot obtain a texture. What IS portable is the
//   animation data: frame rate, looping, and the exact frame ids each
//   animation lists. These helpers keep those ids and their frame geometry,
//   slicing a synthetic texture instead of the real atlas.
//
// WHAT IS EXACT / WHAT IS A PLACEHOLDER
//   * exact: the frame ids of every animation, the frame width/height of each
//     film, the fps and the loop flag;
//   * placeholder: the texture dimensions, and therefore the normalized UV
//     rectangle each id resolves to. Tests pin the ids through the film, never
//     the absolute UVs.
//
// This is NOT an Assets stub: nothing here pretends to be a texture, and no
// sprite calls it as one. When Assets lands, each call site gets its real
// `new TextureFilm(texture, w, h)` back and this header goes away.
#pragma once

#include <initializer_list>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {
namespace headless {

// Number of placeholder columns/rows. Larger than any frame id the batch uses
// (the largest is ImpSprite's 53), so every id resolves.
constexpr int SHEET_CELLS = 128;

// Java: new TextureFilm( texture, frameWidth, frameHeight ).
inline watabou::noosa::TextureFilm film(int frameWidth, int frameHeight) {
	return watabou::noosa::TextureFilm(frameWidth * SHEET_CELLS,
	                                   frameHeight * SHEET_CELLS, frameWidth,
	                                   frameHeight);
}

// Java: new TextureFilm( texture, texture.width, frameHeight ) for
// HeroSprite.tiers(): one full-width band per armor tier. Without a texture
// width, a single column of full-width bands is the closest exact
// representation: id n is band n.
inline watabou::noosa::TextureFilm tiersFilm(int frameWidth, int frameHeight) {
	return watabou::noosa::TextureFilm(frameWidth * SHEET_CELLS,
	                                   frameHeight * SHEET_CELLS,
	                                   frameWidth * SHEET_CELLS, frameHeight);
}

// Java: animation.frames( film, ids... ).
inline spd::Ref<watabou::noosa::MovieClip::Animation> animation(
    int fps, bool looped, const watabou::noosa::TextureFilm& frames,
    std::initializer_list<int> ids) {
	spd::Ref<watabou::noosa::MovieClip::Animation> anim =
	    spd::makeRef<watabou::noosa::MovieClip::Animation>(fps, looped);
	std::vector<watabou::utils::RectF> rects;
	rects.reserve(ids.size());
	for (int id : ids) {
		const watabou::utils::RectF* rect = frames.get(id);
		rects.push_back(rect != nullptr ? *rect : watabou::utils::RectF());
	}
	anim->setFrames(rects);
	return anim;
}

// Java: zap = attack.clone() -- a distinct Animation object with the same
// delay, loop flag and frames.
inline spd::Ref<watabou::noosa::MovieClip::Animation> clone(
    const spd::Ref<watabou::noosa::MovieClip::Animation>& anim) {
	return spd::makeRef<watabou::noosa::MovieClip::Animation>(anim->clone());
}

}  // namespace headless
}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
