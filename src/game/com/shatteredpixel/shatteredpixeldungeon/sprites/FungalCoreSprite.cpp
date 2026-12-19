// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.FungalCoreSprite.
// See FungalCoreSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FungalCoreSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonWallsTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/RaisedTerrainTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public FungalCoreSprite() (:26-46)
FungalCoreSprite::FungalCoreSprite() {
	// Java: texture( Assets.Sprites.FUNGAL_CORE );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::FUNGAL_CORE, 27, 27);

	idle_ = headless::animation(0, true, frames, {0});

	run_ = headless::animation(0, true, frames, {0});

	attack_ = headless::animation(24, false, frames, {0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {0});

	play(idle_);
}

// Java: @Override public void update() (:50-70)
void FungalCoreSprite::update() {
	MobSprite::update();
	if (curAnim != die_ && ch != nullptr && visible != wasVisible) {
		if (visible) {
			tiles::DungeonWallsTilemap::skipCells.add(
			    ch->pos - 2 * Dungeon::level->width());
			tiles::DungeonWallsTilemap::skipCells.add(
			    ch->pos - Dungeon::level->width());
			tiles::RaisedTerrainTilemap::skipCells.add(
			    ch->pos - 2 * Dungeon::level->width());
			tiles::RaisedTerrainTilemap::skipCells.add(
			    ch->pos - Dungeon::level->width());
		} else {
			tiles::DungeonWallsTilemap::skipCells.remove(
			    ch->pos - 2 * Dungeon::level->width());
			tiles::DungeonWallsTilemap::skipCells.remove(
			    ch->pos - Dungeon::level->width());
			tiles::RaisedTerrainTilemap::skipCells.remove(
			    ch->pos - 2 * Dungeon::level->width());
			tiles::RaisedTerrainTilemap::skipCells.remove(
			    ch->pos - Dungeon::level->width());
		}
		scenes::GameScene::updateMap(ch->pos - 2 * Dungeon::level->width());
		scenes::GameScene::updateMap(ch->pos - Dungeon::level->width());
		wasVisible = visible;
	}
}

// Java: @Override public void die() (:72-82)
void FungalCoreSprite::die() {
	MobSprite::die();
	if (ch != nullptr && visible) {
		tiles::DungeonWallsTilemap::skipCells.remove(
		    ch->pos - 2 * Dungeon::level->width());
		tiles::DungeonWallsTilemap::skipCells.remove(
		    ch->pos - Dungeon::level->width());
		tiles::RaisedTerrainTilemap::skipCells.remove(
		    ch->pos - 2 * Dungeon::level->width());
		tiles::RaisedTerrainTilemap::skipCells.remove(
		    ch->pos - Dungeon::level->width());
		scenes::GameScene::updateMap(ch->pos - 2 * Dungeon::level->width());
		scenes::GameScene::updateMap(ch->pos - Dungeon::level->width());
	}
}

// Java: @Override public void turnTo(int from, int to) (:84-87) -- do nothing.
void FungalCoreSprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
}

// Java: @Override public int blood() (:89-92)
int FungalCoreSprite::blood() {
	return 0xFF88CC44;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
