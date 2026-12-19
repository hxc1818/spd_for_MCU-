// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GnollTricksterSprite.
// See GnollTricksterSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollTricksterSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ParalyticDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MissileSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java's anonymous Callback in attack(): ch.onAttackComplete().
class TricksterAttackCallback : public watabou::utils::Callback {
public:
	explicit TricksterAttackCallback(Char* ch) : ch_(ch) {}

	void call() override {
		if (ch_ != nullptr) {
			ch_->onAttackComplete();
		}
	}

private:
	Char* ch_;
};

}  // namespace

// Java: public GnollTricksterSprite() (:30-51)
GnollTricksterSprite::GnollTricksterSprite() {
	// Java: texture( Assets.Sprites.GNOLL );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GNOLL, 12, 15);

	const int c = 42;

	idle_ = headless::animation(2, true, frames,
	                            {0 + c, 0 + c, 0 + c, 1 + c, 0 + c, 0 + c,
	                             1 + c, 1 + c});

	run_ = headless::animation(12, true, frames, {4 + c, 5 + c, 6 + c, 7 + c});

	attack_ = headless::animation(12, false, frames, {2 + c, 3 + c, 0 + c});

	cast_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {8 + c, 9 + c, 10 + c});

	play(idle_);
}

// Java: @Override public void attack(int cell) (:53-67)
void GnollTricksterSprite::attack(int cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "GnollTricksterSprite::attack(): Dungeon.level is null (Java "
		    "NPE'd at Dungeon.level.adjacent, GnollTricksterSprite.java:63)");
	}
	if (!Dungeon::level->adjacent(cell, ch->pos)) {
		// Java: ((MissileSprite)parent.recycle(MissileSprite.class)).reset(
		//     this, cell, new ParalyticDart(), callback {
		//         ch.onAttackComplete(); });
		if (parent == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "GnollTricksterSprite::attack(): parent is null (Java NPE'd "
			    "at parent.recycle, GnollTricksterSprite.java:65)");
		}
		const spd::Ref<items::weapon::missiles::darts::ParalyticDart> dart =
		    spd::makeRef<items::weapon::missiles::darts::ParalyticDart>();
		MissileSprite& missile = MissileSprite::obtain(*parent);
		missile.reset(this, cell, dart.get(),
		              spd::makeRef<TricksterAttackCallback>(ch));
		play(cast_);
		turnTo(ch->pos, cell);
	} else {
		MobSprite::attack(cell);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
