// SPD C++17 port -- com.watabou.noosa.particles.PixelParticle. See PixelParticle.h.
#include "game/com/watabou/noosa/particles/PixelParticle.h"

#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace particles {

PixelParticle::PixelParticle() {
	origin.set(+0.5f);
}

void PixelParticle::reset(float posX, float posY, int colorValue, float particleSize,
                          float lifeSpan) {
	revive();

	x = posX;
	y = posY;

	color(colorValue);
	size_ = particleSize;
	PseudoPixel::size(size_);

	left = lifespan = lifeSpan;
}

void PixelParticle::update() {
	PseudoPixel::update();

	// Java: if ((left -= Game.elapsed) <= 0) kill();
	left -= Game::elapsed;
	if (left <= 0) {
		kill();
	}
}

void PixelParticle::Shrinking::update() {
	PixelParticle::update();
	// Java: size( size * left / lifespan );
	PseudoPixel::size(size_ * left / lifespan);
}

}  // namespace particles
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
