// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RitualRoom
// (SPN v4.0.3). See RitualRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RitualRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Generator;

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
RitualRoom::RitualRoom() : PatchRoom(PatchRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 9); }
// (:34-37)
int RitualRoom::minWidth() const {
	return spd::Math::max(PatchRoom::minWidth(), 9);
}

// Java: @Override public int minHeight() (:39-42)
int RitualRoom::minHeight() const {
	return spd::Math::max(PatchRoom::minHeight(), 9);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{6, 3, 1}; }
// (:44-47)
std::array<float, 3> RitualRoom::sizeCatProbs() const {
	return {6.0f, 3.0f, 1.0f};
}

// Java: @Override protected float fill() (:49-58)
//
// fill scales from ~30% at 4x4, to ~60% at 18x18:
//   normal ~30% to ~40%, large ~40% to ~50%, giant ~50% to ~60%.
// However, the inner 7x7 is overridden, so overall fill is much lower.
float RitualRoom::fill() const {
	int scale = spd::Math::min(width() * height(), 18 * 18);
	return 0.30f + static_cast<float>(scale) / 1024.0f;
}

// Java: @Override protected int clustering() { return 0; } (:60-63)
int RitualRoom::clustering() const {
	return 0;
}

// Java: @Override protected boolean ensurePath() (:65-68)
bool RitualRoom::ensurePath() const {
	return connected.size() > 0;
}

// Java: @Override protected boolean cleanEdges() { return true; } (:70-73)
bool RitualRoom::cleanEdges() const {
	return true;
}

// Java: @Override public void paint(Level level) (:75-103)
void RitualRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Point c = this->center();

	setupPatch(level);
	fillPatch(level, Terrain::REGION_DECO);

	Painter::fill(level, c.x - 3, c.y - 3, 7, 7, Terrain::EMPTY);

	Painter::set(level, c.x - 2, c.y - 1, Terrain::STATUE);
	Painter::set(level, c.x - 1, c.y - 2, Terrain::STATUE);
	Painter::set(level, c.x + 2, c.y - 1, Terrain::STATUE);
	Painter::set(level, c.x + 1, c.y - 2, Terrain::STATUE);
	Painter::set(level, c.x - 2, c.y + 1, Terrain::STATUE);
	Painter::set(level, c.x - 1, c.y + 2, Terrain::STATUE);
	Painter::set(level, c.x + 2, c.y + 1, Terrain::STATUE);
	Painter::set(level, c.x + 1, c.y + 2, Terrain::STATUE);
	Painter::fill(level, c.x - 1, c.y - 1, 3, 3, Terrain::EMBERS);
	Painter::set(level, c, Terrain::PEDESTAL);

	placeloot(level, c);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RitualRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

// Java: protected void placeloot(Level level, Point p) (:105-113)
void RitualRoom::placeloot(Level& level, const Point& p) {
	// Java: Item prize = Random.Int(2) == 0 ? level.findPrizeItem() : null;
	// The ternary only evaluates one branch; keep that with an if.
	spd::Ref<items::Item> prize;
	if (Random::Int(2) == 0) {
		prize = level.findPrizeItem();
	}

	if (prize == nullptr) {
		// Java: Generator.random(Random.oneOf(Generator.Category.POTION,
		//                                    Generator.Category.SCROLL));
		const Generator::Category categories[2] = {
			Generator::Category::POTION, Generator::Category::SCROLL};
		prize = Generator::random(Random::oneOf(categories, 2));
	}

	// Level::drop is a loud stub at this commit (see the header).
	level.drop(prize, level.pointToCell(p));
}

const char* RitualRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RitualRoom",
	RitualRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
