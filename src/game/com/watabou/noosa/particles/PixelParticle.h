// SPD C++17 port -- com.watabou.noosa.particles.PixelParticle (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/particles/PixelParticle.java
//
// A PseudoPixel with a lifespan: reset() revives it with a position, colour,
// size and lifetime, update() counts the lifetime down by Game.elapsed and
// kills the particle when it runs out. The nested Shrinking variant scales
// the size linearly with the remaining life.
//
// NAME NOTE: Java has both a `size` field and a `size(...)` method (inherited
// from PseudoPixel). C++ cannot have both, so the field is `size_`; the
// method keeps Java's name. `lifespan` and `left` keep theirs, matching the
// protected fields future subclasses will read.
#pragma once

#include "game/com/watabou/noosa/PseudoPixel.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace particles {

class PixelParticle : public PseudoPixel {
public:
	PixelParticle();

	void reset(float posX, float posY, int colorValue, float particleSize, float lifeSpan);

	void update() override;

	// Java: public static class Shrinking extends PixelParticle
	// C++ cannot define a nested class that derives from its still-incomplete
	// enclosing class, so it is declared here and defined below.
	class Shrinking;

protected:
	// Java: protected float size;
	float size_ = 0;

	// Java: protected float lifespan; protected float left;
	float lifespan = 0;
	float left = 0;
};

class PixelParticle::Shrinking : public PixelParticle {
public:
	void update() override;
};

}  // namespace particles
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
