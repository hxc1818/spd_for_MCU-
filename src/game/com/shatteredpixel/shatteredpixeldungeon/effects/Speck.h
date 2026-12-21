// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Speck
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Speck.java (563 lines)
//
// WHAT THIS IS: the core particle type. A Speck is a 7x7 frame of the effects
// sheet that moves like a Visual and fades/scales according to its type id.
// The small ids (0..15) are real film frames; the special ids (>= 101) map onto
// an existing frame in reset() (LIGHT, STAR, STEAM, ...). factory(id) hands an
// Emitter a Factory that recycles dead Speck children and re-initialises them,
// exactly like Java's anonymous Emitter.Factory.
//
// PORT NOTES
//   * The effects sheet resolves through Texture::get( Assets.Effects.SPECKS )
//     (or is pre-injected through the constructor / setTexture() by a host
//     that owns the texture) and is remembered so factory() can construct
//     fresh particles. The static film is built once from the first available
//     texture, exactly like Java's `if (film == null)`; a later texture does
//     not rebuild it. While the sheet is still missing the lookup is retried
//     on every construction/reset and in film(), so installing the asset
//     loader late upgrades already-recycled particles instead of pinning a
//     null sheet (the UiAtlas late-loading rule).
//   * `factories` is a SparseArray of spd::Ref<Emitter::Factory> (the C++
//     Factory is abstract, so it cannot be stored by value). The anonymous
//     factory class becomes the private nested SpeckFactory. Each id registers
//     once; a later factory(id, lightMode) call with a different lightMode
//     returns the first instance, as in Java.
//   * Emitter::recycle() has no Class filter in the port (Group::recycle()
//     returns the first dead child). SpeckFactory casts that child to Speck,
//     the same contract Java's recycle( Speck.class ) enforces with a
//     ClassCastException: an emitter driven by Speck factories only ever holds
//     Specks.
//   * `type`, `lifespan` and `left` are private in Java; `type_`, `lifespan_`
//     and `left_` here because `reset( ..., int type )` takes a parameter named
//     `type` (C++ would otherwise shadow the member).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class Speck : public watabou::noosa::Image {
public:
	// Java: public static final int HEALING = 0; ... DOWN = 15; (:37-52)
	static constexpr int HEALING = 0;
	static constexpr int STAR = 1;
	static constexpr int LIGHT = 2;
	static constexpr int QUESTION = 3;
	static constexpr int UP = 4;
	static constexpr int SCREAM = 5;
	static constexpr int BONE = 6;
	static constexpr int WOOL = 7;
	static constexpr int ROCK = 8;
	static constexpr int NOTE = 9;
	static constexpr int CHANGE = 10;
	static constexpr int HEART = 11;
	static constexpr int BUBBLE = 12;
	static constexpr int STEAM = 13;
	static constexpr int COIN = 14;
	static constexpr int DOWN = 15;

	// Java: public static final int DISCOVER = 101; ... BLUE_LIGHT = 121;
	// (:54-74)
	static constexpr int DISCOVER = 101;
	static constexpr int EVOKE = 102;
	static constexpr int MASK = 103;
	static constexpr int CROWN = 104;
	static constexpr int RATTLE = 105;
	static constexpr int JET = 106;
	static constexpr int TOXIC = 107;
	static constexpr int CORROSION = 108;
	static constexpr int PARALYSIS = 109;
	static constexpr int DUST = 110;
	static constexpr int STENCH = 111;
	static constexpr int FORGE = 112;
	static constexpr int CONFUSION = 113;
	static constexpr int RED_LIGHT = 114;
	static constexpr int CALM = 115;
	static constexpr int SMOKE = 116;
	static constexpr int STORM = 117;
	static constexpr int INFERNO = 118;
	static constexpr int BLIZZARD = 119;
	static constexpr int YELLOW_LIGHT = 120;
	static constexpr int BLUE_LIGHT = 121;

	// Java: public Speck() -- texture( Assets.Effects.SPECKS ). An explicit
	// texture still wins (host seam); null resolves the real sheet through
	// Texture::get and leaves the Speck textureless when it is unavailable.
	explicit Speck(const spd::Ref<watabou::noosa::Texture>& tx = nullptr);

	// Java: public Speck image( int type ) (:97-111)
	Speck& image(int type);

	// Java: public void reset( int index, float x, float y, int type )
	// (:113-411). `index` is the emitter's spawn counter; x/y are the spawn
	// point. Java's x/y parameters shadow Visual.x/y, so they are posX/posY.
	void reset(int index, float posX, float posY, int type);

	// Java: @Override public void update() (:413-536)
	void update() override;

	// Java: public static Emitter.Factory factory( int type ) (:538-540)
	static watabou::noosa::particles::Emitter::Factory* factory(int type);

	// Java: public static Emitter.Factory factory( int type, boolean lightMode )
	// (:542-562)
	static watabou::noosa::particles::Emitter::Factory* factory(int type,
	                                                             bool lightMode);

	// Host seam: remembers the sheet every Speck/factory uses. Java calls
	// texture( Assets.Effects.SPECKS ) in every constructor instead.
	static void setTexture(const spd::Ref<watabou::noosa::Texture>& tx);

	// The lazily-built film (frame id -> UV rect), or nullptr before the first
	// Speck. Java keeps the field private; exposed for tests and hosts.
	// Retries the sheet lookup while it is still missing, so a late asset
	// install upgrades this accessor too (the UiAtlas late-loading rule).
	static const watabou::noosa::TextureFilm* film();

private:
	// Java's anonymous Emitter.Factory (:547-557).
	class SpeckFactory;

	// Retrying resolution shared by the constructor and reset(): resolves the
	// effects sheet through Texture::get while it is missing and builds the
	// film from it. A lookup that ran before the asset loader was installed
	// must never pin a null sheet forever (a recycled Speck used to stay
	// textureless; see Speck.cpp).
	void resolveSheet(const spd::Ref<watabou::noosa::Texture>& tx);

	// Java: private int type;
	int type_ = 0;
	// Java: private float lifespan;
	float lifespan_ = 0;
	// Java: private float left;
	float left_ = 0;

	// Java: private static TextureFilm film;
	inline static spd::Ref<watabou::noosa::TextureFilm> film_;
	// Java: private static SparseArray<Emitter.Factory> factories;
	inline static watabou::utils::SparseArray<
	    spd::Ref<watabou::noosa::particles::Emitter::Factory>>
	    factories_;
	// Asset seam: the injected effects sheet.
	inline static spd::Ref<watabou::noosa::Texture> assetTexture_;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
