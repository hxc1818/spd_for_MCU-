// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.effects
// .CellEmitter (SPN v4.0.3). See CellEmitter.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

namespace {

using watabou::noosa::particles::Emitter;
using watabou::utils::PointF;

constexpr float kTileSize = static_cast<float>(
    spd::game::com::shatteredpixel::shatteredpixeldungeon::tiles::
        DungeonTilemap::SIZE);

}  // namespace

Emitter* CellEmitter::floor(int cell) {
	const PointF p = tiles::DungeonTilemap::tileToWorld(cell);

	Emitter* emitter = scenes::GameScene::floorEmitter();
	if (emitter == nullptr) {
		return nullptr;
	}
	emitter->pos(p.x, p.y, kTileSize, kTileSize);

	return emitter;
}

Emitter* CellEmitter::get(int cell) {
	const PointF p = tiles::DungeonTilemap::tileToWorld(cell);

	Emitter* emitter = scenes::GameScene::emitter();
	if (emitter == nullptr) {
		return nullptr;
	}
	emitter->pos(p.x, p.y, kTileSize, kTileSize);

	return emitter;
}

Emitter* CellEmitter::center(int cell) {
	const PointF p = tiles::DungeonTilemap::tileToWorld(cell);

	Emitter* emitter = scenes::GameScene::emitter();
	if (emitter == nullptr) {
		return nullptr;
	}
	emitter->pos(p.x + kTileSize / 2.0f, p.y + kTileSize / 2.0f);

	return emitter;
}

Emitter* CellEmitter::bottom(int cell) {
	const PointF p = tiles::DungeonTilemap::tileToWorld(cell);

	Emitter* emitter = scenes::GameScene::emitter();
	if (emitter == nullptr) {
		return nullptr;
	}
	emitter->pos(p.x, p.y + kTileSize, kTileSize, 0.0f);

	return emitter;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
