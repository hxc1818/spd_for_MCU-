// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.quest.CeremonialCandle
// (SPN v4.0.3), implementation. CeremonialCandle.h owns the port's scope and
// the stub policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CeremonialCandle.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Elemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CeremonialCandle";
const char* const kRitualSiteRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest."
	"RitualSiteRoom";
const char* const kPrisonLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel";

}  // namespace

// Java: public static int ritualPos; (:44)
int32_t CeremonialCandle::ritualPos = 0;

// Java's instance initializer (:45-55). image is an unported asset id.
CeremonialCandle::CeremonialCandle() {
	image_ = sprites::ItemSpriteSheet::CANDLE;
	defaultAction_ = spd::String(AC_THROW);
	unique = true;
	stackable = true;
}

// Java (:58-61).
bool CeremonialCandle::isUpgradable() {
	return false;
}

// Java (:63-66).
bool CeremonialCandle::isIdentified() {
	return true;
}

// Java (:68-73).
// Item::doDrop is the headless loud stub (Belongings and Level::drop are
// unported); the Java tail below keeps Java's order for when it lands.
void CeremonialCandle::doDrop(actors::hero::Hero* hero) {
	Item::doDrop(hero);
	aflame = false;
	checkCandles();
}

// Java (:75-80).
void CeremonialCandle::onThrow(int32_t cell) {
	Item::onThrow(cell);
	aflame = false;
	checkCandles();
}

// Java (:82-88).
// Item::doPickUp is the headless loud stub (Belongings is unported); the
// Java tail below keeps Java's order for when it lands.
bool CeremonialCandle::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (Item::doPickUp(hero, pos)) {
		aflame = false;
		return true;
	}
	return false;
}

// Java (:92-104).
void CeremonialCandle::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putBool(AFLAME, aflame);
}

void CeremonialCandle::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	aflame = bundle.getBoolean(AFLAME);
}

// Java (:112-120).
watabou::noosa::particles::Emitter* CeremonialCandle::emitter() {
	if (aflame) {
		watabou::noosa::particles::Emitter* const emitter =
			new watabou::noosa::particles::Emitter();
		emitter->pos(6, 0);
		emitter->fillTarget = false;
		emitter->pour(effects::particles::ElmoParticle::FACTORY, 0.25f);
		return emitter;
	}
	return Item::emitter();
}

// Java: private static void checkCandles() (:113-190).
void CeremonialCandle::checkCandles() {
	// Java: if (!(Dungeon.level instanceof RegularLevel)) return;
	// A null level is also "not a RegularLevel" in Java.
	if (!Dungeon::level) {
		return;
	}
	levels::Level* const level = Dungeon::level.get();
	levels::RegularLevel* const regular = level->asRegularLevel();
	if (regular == nullptr) {
		return;
	}

	// Java: if (!(((RegularLevel) Dungeon.level).room(ritualPos)
	//              instanceof RitualSiteRoom)) return;
	// RitualSiteRoom is unported: the name check is the -fno-rtti form of
	// instanceof, and no room instance can carry that name yet.
	const spd::Ref<levels::rooms::Room> ritualRoom = regular->room(ritualPos);
	if (!ritualRoom ||
	    std::strcmp(ritualRoom->javaClassName(), kRitualSiteRoom) != 0) {
		return;
	}

	// Java (:125-128): the four orthogonal neighbours of the ritual cell.
	spd::Ref<Heap> candleHeaps[4];
	candleHeaps[0] = level->heaps.get(ritualPos - level->width());
	candleHeaps[1] = level->heaps.get(ritualPos + 1);
	candleHeaps[2] = level->heaps.get(ritualPos + level->width());
	candleHeaps[3] = level->heaps.get(ritualPos - 1);

	// Java (:130-148).
	bool allCandles = true;
	for (const spd::Ref<Heap>& heap : candleHeaps) {
		if (heap != nullptr && heap->type == Heap::Type::HEAP) {
			bool foundCandle = false;
			for (const spd::Ref<Item>& item : heap->items) {
				if (item->isInstanceOf(kName)) {
					CeremonialCandle* const candle =
						static_cast<CeremonialCandle*>(item.get());
					if (!candle->aflame) {
						candle->aflame = true;
						// Java: h.sprite.view(h).place(h.pos); -- heap
						// sprite refresh, rendering only.
					}
					foundCandle = true;
				}
			}
			if (!foundCandle) {
				allCandles = false;
			}
		} else {
			allCandles = false;
		}
	}

	if (!allCandles) {
		return;
	}

	// Java (:152-158): remove every candle from the four heaps.
	for (const spd::Ref<Heap>& heap : candleHeaps) {
		for (const spd::Ref<Item>& item : heap->items.toArray()) {
			if (item->isInstanceOf(kName)) {
				heap->remove(item);
			}
		}
	}

	// Java (:160-179): where the newborn elemental appears.
	spd::Ref<actors::mobs::Elemental::NewbornFireElemental> elemental =
		spd::makeRef<actors::mobs::Elemental::NewbornFireElemental>();
	actors::Char* const ch = actors::Actor::findChar(ritualPos);
	if (ch != nullptr) {
		std::vector<int32_t> candidates;
		for (const int32_t n : PathFinder::NEIGHBOURS8) {
			const int32_t cell = ritualPos + n;
			if ((level->passable[static_cast<std::size_t>(cell)] ||
			     level->avoid[static_cast<std::size_t>(cell)]) &&
			    actors::Actor::findChar(cell) == nullptr) {
				candidates.push_back(cell);
			}
		}
		if (!candidates.empty()) {
			elemental->pos = *Random::element(candidates);
		} else {
			elemental->pos = ritualPos;
		}
	} else {
		elemental->pos = ritualPos;
	}
	elemental->state = elemental->HUNTING;

	// Java: GameScene.add(elemental, 1); -- the level and scheduler halves
	// (the mob sprite is rendering only). The headless build has no scene,
	// so the scheduler insert runs unconditionally here.
	level->mobs.add(elemental);
	actors::Actor::addDelayed(elemental, 1.0f);
	elemental->spendToWhole();

	// Java (:181-183): the prison's quest music.
	if (std::strcmp(level->javaClassName(), kPrisonLevel) == 0) {
		static_cast<levels::PrisonLevel*>(level)->updateWandmakerQuestMusic();
	}

	// Java (:185-188): CellEmitter bursts and the burning sound are
	// rendering/audio only.
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CeremonialCandle::javaClassName() const {
	return kName;
}

const messages::MessageClass* CeremonialCandle::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kCeremonialCandleClass{
		kName, &kItemClass};
	return &kCeremonialCandleClass;
}

const messages::MessageClass* CeremonialCandle::messageClass() const {
	return staticMessageClass();
}

bool CeremonialCandle::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredCeremonialCandle = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CeremonialCandle",
	CeremonialCandle);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
