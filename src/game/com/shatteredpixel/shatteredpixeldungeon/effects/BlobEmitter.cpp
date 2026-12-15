// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.BlobEmitter.
// See BlobEmitter.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::blobs::Blob;
using levels::Level;
using tiles::DungeonTilemap;
using watabou::utils::Random;

// Java: public BlobEmitter( Blob blob ) (:30-36)
BlobEmitter::BlobEmitter(Blob* blob) : blob(blob) {
	blob->use(this);
}

// Java: @Override protected void emit( int index ) (:40-68)
void BlobEmitter::emit(int index) {
	if (blob->volume <= 0) {
		return;
	}

	if (blob->area.isEmpty()) blob->setupArea();

	const std::vector<int32_t>& map = blob->cur;
	float size = DungeonTilemap::SIZE;

	SPD_ASSERT(Dungeon::level != nullptr, "BlobEmitter::emit: no Dungeon.level");
	if (Dungeon::level == nullptr) {
		return;
	}

	for (int i = blob->area.left; i < blob->area.right; i++) {
		for (int j = blob->area.top; j < blob->area.bottom; j++) {
			int cell = i + j * Dungeon::level->width();
			bool visible = cell < static_cast<int>(Dungeon::level->heroFOV.size()) &&
			               Dungeon::level->heroFOV[static_cast<size_t>(cell)] != 0;
			if (blob->alwaysVisible && cell < Dungeon::level->length()) {
				visible = visible ||
				          Dungeon::level->mapped[static_cast<size_t>(cell)] != 0 ||
				          Dungeon::level->visited[static_cast<size_t>(cell)] != 0;
			}
			if (visible && cell < static_cast<int>(map.size()) && map[static_cast<size_t>(cell)] > 0) {
				float x = (static_cast<float>(i) +
				           Random::Float(bound.left, bound.right)) *
				          size;
				float y = (static_cast<float>(j) +
				           Random::Float(bound.top, bound.bottom)) *
				          size;
				factory->emit(*this, index, x, y);
			}
		}
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
