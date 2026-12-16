// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BuffIcon.
// See BuffIcon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;

// Java: TextureCache.get( Assets.Interfaces.BUFFS_SMALL ). 128x64; the grey
// placeholder of the same size is the headless fallback.
const spd::Ref<Texture>& smallAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Interfaces::BUFFS_SMALL);
	if (atlas != nullptr) return atlas;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(128, 64, 0xFF808080u));
	return fallback;
}

// Java: TextureCache.get( Assets.Interfaces.BUFFS_LARGE ). 256x128.
const spd::Ref<Texture>& largeAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Interfaces::BUFFS_LARGE);
	if (atlas != nullptr) return atlas;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(256, 128, 0xFF808080u));
	return fallback;
}

TextureFilm& smallFilm() {
	static TextureFilm film(smallAtlas(), BuffIcon::SML_SIZE, BuffIcon::SML_SIZE);
	return film;
}

TextureFilm& largeFilm() {
	static TextureFilm film(largeAtlas(), BuffIcon::LRG_SIZE, BuffIcon::LRG_SIZE);
	return film;
}

}  // namespace

// Java: public BuffIcon( Buff buff, boolean large )
BuffIcon::BuffIcon(actors::buffs::Buff& buff, bool large)
    : watabou::noosa::Image(large ? largeAtlas() : smallAtlas()), large_(large) {
	refresh(buff);
}

// Java: public BuffIcon( int icon, boolean large )
BuffIcon::BuffIcon(int icon, bool large)
    : watabou::noosa::Image(large ? largeAtlas() : smallAtlas()), large_(large) {
	refresh(icon);
}

// Java: public void refresh( Buff buff )
void BuffIcon::refresh(actors::buffs::Buff& buff) {
	refresh(buff.icon());
	buff.tintIcon(*this);
}

// Java: public void refresh( int icon )
void BuffIcon::refresh(int icon) {
	if (large_) {
		const watabou::utils::RectF* frame = largeFilm().get(icon);
		SPD_ASSERT(frame != nullptr, "BuffIcon::refresh: no frame for icon");
		if (frame != nullptr) this->frame(*frame);
	} else {
		const watabou::utils::RectF* frame = smallFilm().get(icon);
		SPD_ASSERT(frame != nullptr, "BuffIcon::refresh: no frame for icon");
		if (frame != nullptr) this->frame(*frame);
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
