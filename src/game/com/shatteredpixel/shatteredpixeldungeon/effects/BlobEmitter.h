// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.BlobEmitter
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   BlobEmitter.java
//
// WHAT THIS IS: the particle emitter a gas/blob uses. Instead of a rectangular
// spawn window it walks the blob's active area and emits one particle per
// visible, non-empty cell, with a sub-cell random offset bounded by `bound`.
//
// OWNERSHIP: the Blob reference is non-owning (Java reference). Blob::use()
// stores the emitter non-owningly too (Blob.h), so there is no cycle: the
// scene owns the emitter, the blob only points at it.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class BlobEmitter : public watabou::noosa::particles::Emitter {
public:
	// Java: public BlobEmitter( Blob blob ) (:30-36)
	explicit BlobEmitter(actors::blobs::Blob* blob);

	// Java: public RectF bound = new RectF(0, 0, 1, 1); (:38)
	watabou::utils::RectF bound{0, 0, 1, 1};

protected:
	// Java: @Override protected void emit( int index ) (:40-68)
	void emit(int index) override;

private:
	// Java: private Blob blob; (:27)
	actors::blobs::Blob* blob = nullptr;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
