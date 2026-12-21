// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.ShadowBox.
// See ShadowBox.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

namespace {

// UiAtlas is the retrying form of TextureCache.get(): a lookup that ran before
// the asset loader was installed is retried on every call, so a late install
// upgrades later shadows instead of pinning the first miss.
//
// Its neutral stand-in is deliberately NOT adopted here: Java's ShadowBox keeps
// Assets.Interfaces.SHADOW as-is, which is a null texture headlessly (the
// contract tests/ui/test_wave63_effects_sweep.cpp pins), and an empty shadow
// draws nothing instead of a grey block. The explicit-texture constructor used
// by Window passes the UiAtlas stand-in directly when it wants one.
const spd::Ref<watabou::noosa::Texture>& retryingShadow() {
	const spd::Ref<watabou::noosa::Texture>& tx =
	    ui::uiAtlas(Assets::Interfaces::SHADOW);
	static const spd::Ref<watabou::noosa::Texture> kUnavailable;
	return ui::uiAtlasIsFallback(Assets::Interfaces::SHADOW, tx)
	           ? kUnavailable
	           : tx;
}

}  // namespace

// Java: public ShadowBox() (:31-41)
ShadowBox::ShadowBox() : ShadowBox(retryingShadow()) {}

// Host/test seam: Java's constructor body over an explicit texture.
ShadowBox::ShadowBox(const spd::Ref<watabou::noosa::Texture>& shadow)
    : watabou::noosa::NinePatch(shadow, 1) {
	// Java (:35-37):
	//   //If this is the first time the texture is generated, set the filtering
	//   if (texture.id == -1)
	//       texture.filter( SmartTexture.LINEAR, SmartTexture.LINEAR );
	// TextureCache.get() hands out ONE shared SmartTexture per asset, and
	// ShadowBox is interfaces/shadow.png's only user, so Java's GL id is
	// always -1 on the first ShadowBox; the filter then stays LINEAR for every
	// later one. The software Texture has no GL id -- its filter is a plain
	// persistent flag -- so setting LINEAR here is the same observable state.
	// (The only Java case that would keep another filter is a shadow texture
	// already uploaded before any ShadowBox existed, which cannot happen.)
	if (shadow != nullptr) {
		shadow->filter(watabou::noosa::Texture::Filter::LINEAR);
	}

	scale.set(SIZE, SIZE);
}

// Java: @Override public void size(float width, float height) (:43-46)
void ShadowBox::size(float width, float height) {
	NinePatch::size(width / SIZE, height / SIZE);
}

// Java: public void boxRect( float x, float y, float width, float height )
// (:48-53)
void ShadowBox::boxRect(float x, float y, float width, float height) {
	this->x = x - SIZE;
	this->y = y - SIZE;
	size(width + SIZE * 2, height + SIZE * 2);
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
