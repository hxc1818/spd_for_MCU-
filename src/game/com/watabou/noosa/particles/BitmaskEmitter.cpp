// SPD C++17 port -- com.watabou.noosa.particles.BitmaskEmitter. See
// BitmaskEmitter.h.
#include "game/com/watabou/noosa/particles/BitmaskEmitter.h"

#include "compat/compat.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace particles {

BitmaskEmitter::BitmaskEmitter(Image* image) {
	// Java: this.target = target; map = target.texture;
	// Java would NPE on a null image or a null texture, and throw
	// IndexOutOfBounds sampling an empty bitmap; the port asserts instead
	// (exceptions are disabled -- see compat.h).
	SPD_ASSERT(image != nullptr, "BitmaskEmitter: target image is null");

	target = image;

	map = image->texture;
	SPD_ASSERT(map != nullptr, "BitmaskEmitter: target image has no texture");

	mapW = map->width();
	mapH = map->height();
	SPD_ASSERT(mapW > 0 && mapH > 0, "BitmaskEmitter: empty mask texture");
}

void BitmaskEmitter::emit(int index) {
	// Java: RectF frame = ( (Image)target ).frame();
	// No RTTI: the downcast is unchecked, exactly like Java's cast minus the
	// ClassCastException. The constructor established that target is an Image;
	// repointing the emitter with pos( Visual* ) afterwards is the caller's
	// responsibility (Java would throw if it is not an Image).
	Image* image = static_cast<Image*>(target);
	const utils::RectF frame = image->frame();

	const float ofsX = frame.left * static_cast<float>(mapW);
	const float ofsY = frame.top * static_cast<float>(mapH);

	float texX = 0;
	float texY = 0;
	// Java: do { x = Random.Float( frame.width() ) * mapW; ... }
	//       while ( ( map.bitmap.getPixel( (int)(x + ofsX), (int)(y + ofsY) )
	//                 & 0x000000FF ) == 0 );
	// The draw-then-multiply order matters for determinism and is preserved.
	// The alpha test is the port's ARGB form of Java's RGBA8888 mask; see the
	// ALPHA-CHANNEL NOTE in the header.
	do {
		texX = utils::Random::Float(frame.width()) * static_cast<float>(mapW);
		texY = utils::Random::Float(frame.height()) * static_cast<float>(mapH);
	} while (((map->bitmap().get(static_cast<int>(texX + ofsX),
	                             static_cast<int>(texY + ofsY)) >> 24) &
	          0xFF) == 0);

	// Java: factory.emit( this, index, target.x + x * target.scale.x,
	//                     target.y + y * target.scale.y );
	factory->emit(*this, index,
	              target->x + texX * target->scale.x,
	              target->y + texY * target->scale.y);
}

}  // namespace particles
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
