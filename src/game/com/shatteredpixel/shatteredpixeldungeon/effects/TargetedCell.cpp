// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.TargetedCell.
// See TargetedCell.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TargetedCell.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/PointF.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Actor;
using tiles::DungeonTilemap;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::Texture;
using watabou::utils::PointF;

TargetedCell::~TargetedCell() {
	TargetedCell** const slot = cells.find(pos);
	if (slot != nullptr && *slot == this) {
		cells.remove(pos);
	}
}

void TargetedCell::destroy() {
	TargetedCell** const slot = cells.find(pos);
	if (slot != nullptr && *slot == this) {
		cells.remove(pos);
	}
	Image::destroy();
}

void TargetedCell::setTexture(const spd::Ref<Texture>& targetIcon) {
	targetIcon_ = targetIcon;
}

// Java: public void reset( int pos, float time ) (:36-53)
void TargetedCell::reset(int cellPos, float timeValue) {
	// Java: copy( Icons.get( Icons.TARGET ) );
	if (targetIcon_ != nullptr) {
		Image icon(targetIcon_);
		copy(icon);
	} else {
		// The icons sheet has a sized placeholder when the real atlas is
		// unavailable, so this is Java's reticle either way.
		const spd::Ref<watabou::noosa::Image> icon =
		    ui::get(ui::Icons::TARGET);
		copy(*icon);
	}
	origin.set(width / 2.0f);
	camera_ = nullptr;

	this->pos = cellPos;
	PointF p = DungeonTilemap::tileToWorld(cellPos);
	point(p);

	hardlight(0xFF0000);

	alpha_ = 1.0f;
	this->time = timeValue;

	alpha(1.0f);
	scale.set(1.0f);

	// Java: synchronized (cells) { cells.put(pos, this); }
	cells.put(pos, this);
}

// Java: @Override public void update() (:55-72)
void TargetedCell::update() {
	alpha_ -= Game::elapsed;
	if (time >= Actor::now()) {
		alpha_ = std::fmax(alpha_, 0.6f);
	}
	if (alpha_ > 0) {
		alpha(alpha_);
		scale.set(static_cast<float>(
		    std::pow(static_cast<double>(alpha_), 0.33)));
	} else {
		time = 0;
		cells.remove(pos);
		killAndErase();
	}
}

// Java: public static void fixTime(float min) (:74-80)
void TargetedCell::fixTime(float min) {
	for (TargetedCell* c : cells.valueList()) {
		if (c != nullptr) {
			c->time -= min;
		}
	}
}

// Java: private static final String POS = "pos"; COLOR = "color"; TIME = "time";
// (:82-84)
namespace {
constexpr const char* POS = "pos";
constexpr const char* COLOR = "color";
constexpr const char* TIME = "time";
}  // namespace

// Java: @Override public void storeInBundle(Bundle bundle) (:86-89)
void TargetedCell::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(POS, pos);
	bundle.putFloat(TIME, time);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:91-94)
void TargetedCell::restoreFromBundle(spd::Bundle& bundle) {
	pos = bundle.getInt(POS);
	// Java quirk preserved: stored as a float, read back as an int.
	time = static_cast<float>(bundle.getInt(TIME));
}

const char* TargetedCell::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.effects.TargetedCell";
}

// Bundlable registration, like every other ported Bundlable (Bundle.h).
const bool kTargetedCellRegistered = SPD_REGISTER_CLASS(
    "com.shatteredpixel.shatteredpixeldungeon.effects.TargetedCell",
    TargetedCell);

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
