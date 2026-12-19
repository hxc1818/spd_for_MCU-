// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalSpireSprite.
// See CrystalSpireSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalSpireSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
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

// Java: public CrystalSpireSprite() (:28-42)
CrystalSpireSprite::CrystalSpireSprite(int texOffset) {
	// Java: texture( Assets.Sprites.CRYSTAL_SPIRE );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::CRYSTAL_SPIRE, 29, 40);

	const int c = texOffset;

	idle_ = headless::animation(1, true, frames, {0 + c});

	run_ = headless::clone(idle_);
	attack_ = headless::clone(idle_);
	zap_ = headless::clone(idle_);

	die_ = headless::animation(1, false, frames, {4 + c});

	play(idle_);
}

// Java: public void updateIdle() (:44-64)
void CrystalSpireSprite::updateIdle() {
	float hpPercent = 1.0f;
	if (ch != nullptr) {
		hpPercent = ch->HP / static_cast<float>(ch->HT);
	}

	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::CRYSTAL_SPIRE, 29, 40);

	if (hpPercent > 0.9f) {
		idle_ = headless::animation(1, true, frames, {0 + texOffset()});
	} else if (hpPercent > 0.67f) {
		idle_ = headless::animation(1, true, frames, {1 + texOffset()});
	} else if (hpPercent > 0.33f) {
		idle_ = headless::animation(1, true, frames, {2 + texOffset()});
	} else {
		idle_ = headless::animation(1, true, frames, {3 + texOffset()});
	}
	// Java: play(idle, true) -- MovieClip's force overload.
	watabou::noosa::MovieClip::play(idle_, true);
	run_ = headless::clone(idle_);
	attack_ = headless::clone(idle_);
	zap_ = headless::clone(idle_);
}

// Java: @Override public void link(Char ch) (:66-70)
void CrystalSpireSprite::link(Char& ch) {
	CharSprite::link(ch);
	updateIdle();
}

// Java: @Override public void update() (:74-92)
void CrystalSpireSprite::update() {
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

// Java: @Override public void die() (:94-104)
void CrystalSpireSprite::die() {
	MobSprite::die();
	// Java: Splash.around(this, blood(), 100);
	effects::Splash::around(this, blood(), 100);
	if (ch != nullptr && visible) {
		tiles::DungeonWallsTilemap::skipCells.remove(
		    ch->pos - 2 * Dungeon::level->width());
		tiles::DungeonWallsTilemap::skipCells.remove(
		    ch->pos - Dungeon::level->width());
		scenes::GameScene::updateMap(ch->pos - 2 * Dungeon::level->width());
		scenes::GameScene::updateMap(ch->pos - Dungeon::level->width());
	}
}

// Java: @Override public void turnTo(int from, int to) (:106-109)
void CrystalSpireSprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
}

// Java: public static class Blue (:113-121)
CrystalSpireSprite::Blue::Blue() : CrystalSpireSprite(0) {}

int CrystalSpireSprite::Blue::texOffset() {
	return 0;
}

int CrystalSpireSprite::Blue::blood() {
	return 0xFF8EE3FF;
}

// Java: public static class Green (:123-131)
CrystalSpireSprite::Green::Green() : CrystalSpireSprite(8) {}

int CrystalSpireSprite::Green::texOffset() {
	return 8;
}

int CrystalSpireSprite::Green::blood() {
	return 0xFF85FFC8;
}

// Java: public static class Red (:133-141)
CrystalSpireSprite::Red::Red() : CrystalSpireSprite(16) {}

int CrystalSpireSprite::Red::texOffset() {
	return 16;
}

int CrystalSpireSprite::Red::blood() {
	return 0xFFFFBB33;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
