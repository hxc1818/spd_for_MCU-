// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MassGraveRoom
// (SPN v4.0.3), implementation. MassGraveRoom.h owns the scope and guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/MassGraveRoom.h"

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Skeleton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CorpseDust.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using painters::Painter;

namespace {

const char* const kMassGraveRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MassGraveRoom";
const char* const kBonesName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MassGraveRoom$Bones";
const char* const kMassGraveDecoName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MassGraveRoom$MassGraveDeco";
const char* const kStatueRaisedName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MassGraveRoom$StatueRaised";

// Java: MassGraveDeco's private static byte[] render (9x9, :210-220).
const uint8_t kMassGraveRender[81] = {
	0, 0, 0, 1, 1, 1, 0, 0, 0,
	0, 0, 1, 1, 1, 1, 1, 0, 0,
	1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 0, 0, 0, 1, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 1, 1,
};

}  // namespace

// Java: @Override public int minWidth() (:49-52), maxWidth (:53), minHeight
// (:54), maxHeight (:55)
int MassGraveRoom::minWidth() const {
	return 11;
}

int MassGraveRoom::maxWidth() const {
	return 11;
}

int MassGraveRoom::minHeight() const {
	return 10;
}

int MassGraveRoom::maxHeight() const {
	return 10;
}

// Java: public void paint(Level level) (:55-124)
void MassGraveRoom::paint(Level& level) {
	const spd::Ref<Door> entranceDoor = entrance();
	if (!entranceDoor) {
		spd::throwJavaException("NullPointerException",
		                        "MassGraveRoom::paint: entrance() is null");
	}
	entranceDoor->set(Door::Type::BARRICADE);
	level.addItemToSpawn(
		spd::makeRef<items::potions::PotionOfLiquidFlame>());

	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::CUSTOM_DECO_EMPTY);

	Painter::fill(level, left + 1, top + 1, 3, 1, Terrain::WALL);
	Painter::fill(level, left + 1, top + 2, 2, 1, Terrain::WALL);
	Painter::fill(level, right - 3, top + 1, 3, 1, Terrain::WALL);
	Painter::fill(level, right - 2, top + 2, 2, 1, Terrain::WALL);
	Painter::set(level, left + 5, top, Terrain::WALL_DECO);

	Painter::set(level, left + 3, top + 2, Terrain::STATUE);
	Painter::set(level, right - 3, top + 2, Terrain::STATUE);

	const spd::Ref<MassGraveDeco> b = spd::makeRef<MassGraveDeco>();
	b->setRect(left + 1, top, width() - 2, height() - 1);
	level.customTiles.add(b);

	const spd::Ref<StatueRaised> statue = spd::makeRef<StatueRaised>();
	statue->setRect(left + 3, top + 2, 1, 1);
	level.customTerrain.add(statue);

	const spd::Ref<StatueRaised> statue2 = spd::makeRef<StatueRaised>();
	statue2->setRect(right - 3, top + 2, 1, 1);
	level.customTerrain.add(statue2);

	// 50% 1 skeleton, 50% 2 skeletons
	for (int i = 0; i <= Random::Int(2); i++) {
		const spd::Ref<actors::mobs::Skeleton> skele =
			spd::makeRef<actors::mobs::Skeleton>();

		int pos;
		Point p;
		do {
			// Java: p = random(1); -- Point::set avoids the deprecated copy
			// assignment (-Wdeprecated-copy, the port's Point rule).
			p.set(random(1));
			// pull in range for top two rows
			if (p.y <= top + 2) p.x = Random::IntRange(left + 4, right - 4);
			pos = level.pointToCell(p);
		} while (p.y > top + 3 || level.findMob(pos) != nullptr);
		skele->pos = pos;
		level.mobs.add(skele);
	}

	spd::ArrayList<spd::Ref<items::Item>> items;
	// 100% corpse dust, 2x100% 1 coin, 2x30% coins, 1x60% random item, 1x30%
	// armor
	items.add(spd::makeRef<items::quest::CorpseDust>());
	items.add(spd::makeRef<items::Gold>(1));
	items.add(spd::makeRef<items::Gold>(1));
	if (Random::Float() <= 0.3f) items.add(spd::makeRef<items::Gold>());
	if (Random::Float() <= 0.3f) items.add(spd::makeRef<items::Gold>());
	if (Random::Float() <= 0.6f) items.add(items::Generator::random());
	if (Random::Float() <= 0.3f) items.add(items::Generator::randomArmor());

	for (const spd::Ref<items::Item>& item : items) {
		int pos;
		Point p;
		do {
			// Java: p = random(1); -- Point::set avoids the deprecated copy
			// assignment (-Wdeprecated-copy, the port's Point rule).
			p.set(random(1));
			// pull in range for top two rows
			if (p.y <= top + 2) p.x = Random::IntRange(left + 4, right - 4);
			pos = level.pointToCell(p);
		} while (p.y > top + 5 || level.heaps.get(pos) != nullptr);
		const spd::Ref<items::Heap> h = level.drop(item, pos);
		h->setHauntedIfCursed();
		h->type = items::Heap::Type::SKELETON;
	}
}

// Java: @Override public boolean canConnect(int direction) (:126-129)
// C++ SHADOW of Room::canConnect(int).
bool MassGraveRoom::canConnect(int direction) const {
	return Room::canConnect(direction) && direction == BOTTOM;
}

// Java: @Override public boolean canConnect(Point p) (:131-134)
// C++ SHADOW of Room::canConnect(Point).
bool MassGraveRoom::canConnect(const Point& p) const {
	return spd::Math::abs(p.x - center().x) <= 2;
}

// Java: @Override public boolean canConnect(Room r) (:136-160)
// C++ SHADOW of Room::canConnect(Room).
bool MassGraveRoom::canConnect(Room& r) const {
	if (r.isEntrance()) {
		return false;
	}

	// must have at least 3 rooms between it and the entrance room
	for (Room* const r1 : r.connected.keySet()) {
		if (r1->isEntrance()) {
			return false;
		}
		for (Room* const r2 : r1->connected.keySet()) {
			if (r2->isEntrance()) {
				return false;
			}
			for (Room* const r3 : r2->connected.keySet()) {
				if (r3->isEntrance()) {
					return false;
				}
			}
		}
	}

	return Room::canConnect(r);
}

const char* MassGraveRoom::javaClassName() const {
	return kMassGraveRoomName;
}

// ---------------------------------------------------------------------------
// Bones (:163-199) -- pre-v4.0 save layout
// ---------------------------------------------------------------------------

// Java's instance initializer (:168-170): texture = PRISON_QUEST.
MassGraveRoom::Bones::Bones() {
	textureAsset = Assets::Environment::PRISON_QUEST;
}

// Java: @Override public Image image(int tileX, int tileY) (:184-188)
spd::Ref<spd::game::com::watabou::noosa::Image>
MassGraveRoom::Bones::image(int x, int y) {
	if (y == 0) {
		return nullptr;
	}
	return CustomTilemap::image(x, y);
}

const char* MassGraveRoom::Bones::name(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(MassGraveDeco.class, "name");
	static const messages::MessageClass kChain{kMassGraveDecoName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "name");
	return kText.c_str();
}

const char* MassGraveRoom::Bones::desc(int x, int y) {
	(void)x;
	(void)y;
	// Java: return Messages.get(MassGraveDeco.class, "desc");
	static const messages::MessageClass kChain{kMassGraveDecoName, nullptr};
	static const spd::String kText = messages::Messages::get(&kChain, "desc");
	return kText.c_str();
}

const char* MassGraveRoom::Bones::javaClassName() const {
	return kBonesName;
}

// ---------------------------------------------------------------------------
// MassGraveDeco (:201-251)
// ---------------------------------------------------------------------------

// Java's instance initializer (:203-208): texture = PRISON_QUEST;
// tileW = 9; tileH = 9.
MassGraveRoom::MassGraveDeco::MassGraveDeco() {
	textureAsset = Assets::Environment::PRISON_QUEST;
	tileW = 9;
	tileH = 9;
}

const char* MassGraveRoom::MassGraveDeco::name(int x, int y) {
	// Java: if (render[tileX + tileY*tileH] == 1) return Messages.get(this,
	// "name"); else return super.name(...).
	const int index = x + y * tileH;
	if (index < 0 || index >= static_cast<int>(sizeof(kMassGraveRender))) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "MassGraveDeco::name: render[%d]", index);
	}
	if (kMassGraveRender[index] == 1) {
		static const messages::MessageClass kChain{kMassGraveDecoName,
		                                           nullptr};
		static const spd::String kText =
			messages::Messages::get(&kChain, "name");
		return kText.c_str();
	}
	return CustomTilemap::name(x, y);
}

const char* MassGraveRoom::MassGraveDeco::desc(int x, int y) {
	// Java (:242-249), same shape as name().
	const int index = x + y * tileH;
	if (index < 0 || index >= static_cast<int>(sizeof(kMassGraveRender))) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "MassGraveDeco::desc: render[%d]", index);
	}
	if (kMassGraveRender[index] == 1) {
		static const messages::MessageClass kChain{kMassGraveDecoName,
		                                           nullptr};
		static const spd::String kText =
			messages::Messages::get(&kChain, "desc");
		return kText.c_str();
	}
	return CustomTilemap::desc(x, y);
}

const char* MassGraveRoom::MassGraveDeco::javaClassName() const {
	return kMassGraveDecoName;
}

// ---------------------------------------------------------------------------
// StatueRaised (:253-267)
// ---------------------------------------------------------------------------

// Java's instance initializer (:255-257): texture = PRISON_QUEST.
MassGraveRoom::StatueRaised::StatueRaised() {
	textureAsset = Assets::Environment::PRISON_QUEST;
}

const char* MassGraveRoom::StatueRaised::javaClassName() const {
	return kStatueRaisedName;
}

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

const bool kRegisteredMassGraveRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MassGraveRoom",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MassGraveRoom);

const bool kRegisteredMassGraveBones = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MassGraveRoom$Bones",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MassGraveRoom::Bones);

const bool kRegisteredMassGraveDeco = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MassGraveRoom$MassGraveDeco",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MassGraveRoom::MassGraveDeco);

const bool kRegisteredStatueRaised = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"MassGraveRoom$StatueRaised",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::rooms::quest::
		MassGraveRoom::StatueRaised);

}  // namespace
