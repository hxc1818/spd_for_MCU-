// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SpectralWallParticle. See SpectralWallParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SpectralWallParticle.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {
namespace particles {

using watabou::noosa::Gizmo;
using watabou::noosa::particles::Emitter;
using watabou::utils::ColorMath;
using watabou::utils::GameMath;
using watabou::utils::Random;

namespace {

// Java's anonymous Emitter.Factory (:30-57). It pre-filters spawns by depth
// so the wall density matches the brick size of each region.
class SpectralWallFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		// scale frequency roughly to the size of the bricks used
		int type = 1 + (Dungeon::depth - 1) / 5;
		type = static_cast<int>(GameMath::gate(1, type, 5));

		// some regions use fewer particles because they are bigger
		switch (type) {
		case 2:
			// 3/5 chance for a particle in prison
			if (Random::Int(5) >= 3) return;
			break;
		case 5:
			// 2/5 chance for a particle in halls
			if (Random::Int(5) >= 2) return;
			break;
		default:
			break;
		}

		spd::Ref<Gizmo> member = emitter.recycle();
		SpectralWallParticle* particle = nullptr;
		if (member) {
			particle = static_cast<SpectralWallParticle*>(member.get());
		} else {
			spd::Ref<SpectralWallParticle> fresh =
			    spd::makeRef<SpectralWallParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}

	bool lightMode() const override { return false; }
};

}  // namespace

Emitter::Factory* SpectralWallParticle::FACTORY = new SpectralWallFactory();

// Java: public SpectralWallParticle() (:62-66)
SpectralWallParticle::SpectralWallParticle() {
	lifespan = 3.0f;

	am = 0.6f;
}

// Java: public void reset( float x, float y ) (:68-117)
void SpectralWallParticle::reset(float x, float y) {
	revive();

	type = 1 + (Dungeon::depth - 1) / 5;
	type = static_cast<int>(GameMath::gate(1, type, 5));

	this->x = x;
	this->y = y;

	left = lifespan;

	switch (type) {
	case 1:
		this->x = static_cast<float>(std::lround(x / 7)) * 7;
		this->y = static_cast<float>(std::lround(y / 4)) * 4 - 6;
		this->x += static_cast<float>(std::lround(std::fmod(this->y, 8))) / 4.0f - 1;
		color(ColorMath::random(0xD4D4D4, 0xABABAB));
		xScale = 6;
		yScale = 3;
		break;
	case 2:
		this->x = static_cast<float>(std::lround(x / 7)) * 7;
		this->y = static_cast<float>(std::lround(y / 6)) * 6 - 6;
		this->x += static_cast<float>(std::lround(std::fmod(this->y, 8))) / 4.0f - 1;
		color(ColorMath::random(0xc4be9c, 0x9c927d));
		xScale = 6;
		yScale = 5;
		break;
	case 3: {
		this->y -= 6;
		float colorScale = std::fmod(this->x, 16) / 16 + std::fmod(this->y, 16) / 16;
		if (colorScale > 1.0f) colorScale = 2.0f - colorScale;
		color(ColorMath::interpolate(0xb7b0a5, 0x6a6662, colorScale));
		xScale = 5;
		yScale = 5;
		break;
	}
	case 4:
		this->x = static_cast<float>(std::lround(x / 5)) * 5;
		this->y = static_cast<float>(std::lround(y / 5)) * 5 - 6;
		this->x += static_cast<float>(std::lround(std::fmod(this->y, 16))) / 5.0f - 2;
		// Java: ColorMath.interpolate(0xd0bca3, 0xa38d81) -- two ints bind to
		// the varargs overload with p = 0xd0bca3 (>= 1) and colors = {0xa38d81},
		// which returns the last colour. Spelled out because C++ deletes the
		// two-int form (ColorMath.h) to catch the reversed-argument mistake.
		color(ColorMath::interpolate(static_cast<float>(0xd0bca3), {0xa38d81}));
		xScale = 4;
		yScale = 4;
		break;
	case 5:
		this->x = static_cast<float>(std::lround(x / 4)) * 4;
		this->y = static_cast<float>(std::lround((y + 8) / 16)) * 16 - 14;
		// Java: ColorMath.interpolate(0xa2947d, 0x594847) -- see case 4.
		color(ColorMath::interpolate(static_cast<float>(0xa2947d), {0x594847}));
		xScale = 4;
		yScale = 20;
		break;
	default:
		break;
	}
}

// Java: public void update() (:119-123)
void SpectralWallParticle::update() {
	PixelParticle::update();
	scale.set((left / lifespan) * xScale, (left / lifespan) * yScale);
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
