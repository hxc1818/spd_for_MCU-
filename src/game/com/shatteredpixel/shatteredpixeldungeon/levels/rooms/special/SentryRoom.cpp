// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SentryRoom
// (SPN v4.0.3). See SentryRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SentryRoom.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SentrySprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

using items::Generator;
using items::Heap;
using items::Item;

namespace {

const char* const kSentryName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SentryRoom$Sentry";
const char* const kEmptyRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.EmptyRoom";

// Java: private static final String INITIAL_DELAY = "initial_delay"; etc.
// (:342-344). The spellings are the save format.
const char* const kInitialDelay = "initial_delay";
const char* const kCurDelay = "cur_delay";
const char* const kRoom = "room";

// Dungeon.level for Java's direct dereference.
Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes arrays unchecked; a bad index is an exception, never UB.
int32_t& mapAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: map index %d, map %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

bool heroFovAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

bool boolAt(const spd::game::com::watabou::utils::BoolArray& array, int index,
            const char* where) {
	if (index < 0 || static_cast<size_t>(index) >= array.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, index,
		                        static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(index)] != 0;
}

// Java's checked `(Weapon) prize` cast, with the -fno-rtti type test so a
// wrong type raises ClassCastException instead of undefined behaviour.
items::weapon::Weapon& weaponOf(const spd::Ref<Item>& item) {
	if (item == nullptr ||
	    !item->isInstanceOf(
		    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon")) {
		spd::throwJavaException("ClassCastException",
		                        "SentryRoom: prize is not a Weapon");
	}
	return static_cast<items::weapon::Weapon&>(*item);
}

// Java's checked `(Armor) prize` cast.
items::armor::Armor& armorOf(const spd::Ref<Item>& item) {
	if (item == nullptr ||
	    !item->isInstanceOf(
		    "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor")) {
		spd::throwJavaException("ClassCastException",
		                        "SentryRoom: prize is not an Armor");
	}
	return static_cast<items::armor::Armor&>(*item);
}

// Java: private static Item prize(Level level ) (:166-207)
spd::Ref<Item> prize(Level& level) {
	spd::Ref<Item> prizeItem;

	// 50% chance for prize item
	if (Random::Int(2) == 0) {
		prizeItem = level.findPrizeItem();
		if (prizeItem != nullptr) {
			return prizeItem;
		}
	}

	// 1 floor set higher in probability, never cursed
	switch (Random::Int(5)) {
	case 0:
	case 1:
	default:
		prizeItem = Generator::randomWeapon((Dungeon::depth / 5) + 1);
		if (weaponOf(prizeItem).hasCurseEnchant()) {
			weaponOf(prizeItem).enchant(nullptr);
		}
		break;
	case 2:
		prizeItem = Generator::randomMissile((Dungeon::depth / 5) + 1);
		if (weaponOf(prizeItem).hasCurseEnchant()) {
			weaponOf(prizeItem).enchant(nullptr);
		}
		break;
	case 3:
	case 4:
		prizeItem = Generator::randomArmor((Dungeon::depth / 5) + 1);
		if (armorOf(prizeItem).hasCurseGlyph()) {
			armorOf(prizeItem).inscribe(nullptr);
		}
		break;
	}
	prizeItem->cursed = false;
	prizeItem->cursedKnown = true;

	// 33% chance for an extra update.
	if (Random::Int(3) == 0) {
		prizeItem->upgrade();
	}

	return prizeItem;
}

// Java: room.inside(...) -- a null room is an NPE there.
bool roomInside(const spd::Ref<standard::EmptyRoom>& room, const Point& p) {
	if (room == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Sentry: room is null");
	}
	return room->inside(p);
}

// Char's message chain (Object -> Actor -> Char) for Messages.get(Char.class,
// ...). Char.cpp keeps the same local record; it is private there.
const messages::MessageClass* charMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	return &kCharClass;
}

}  // namespace

// Java: @Override public int minWidth() { return 7; } (:52-53)
int SentryRoom::minWidth() const {
	return 7;
}

// Java: public int minHeight() { return 7; } (:54)
int SentryRoom::minHeight() const {
	return 7;
}

// Java: @Override public void paint(Level level) (:56-164)
void SentryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java: entrance.x on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "SentryRoom::paint(): no entrance Door");
	}

	Point centerPoint;
	do {
		// Point has no copy assignment in the port (-Wdeprecated-copy), so
		// Java's `center = center()` is spelled set(center()).
		centerPoint.set(center());
	} while (centerPoint.x == entranceDoor->x ||
	         centerPoint.y == entranceDoor->y);

	Point sentryPos;
	Point treasurePos;

	// length of dangerous path from entrance to treasure and back
	int dangerDist = 0;

	// determine position of sentry, treasure, and paint safe tiles / statues
	if (entranceDoor->x == left) {
		sentryPos.set(right - 1, centerPoint.y);
		Painter::fill(level, left + 1, top + 1, 1, height() - 2,
		              Terrain::EMPTY);
		if (entranceDoor->y > centerPoint.y) {
			treasurePos.set(left + 1, (top + 1 + centerPoint.y) / 2);
			Painter::fill(level, left + 1, top + 1, 2,
			              centerPoint.y - top - 1, Terrain::EMPTY);
		} else {
			treasurePos.set(left + 1, (bottom + centerPoint.y) / 2);
			Painter::fill(level, left + 1, centerPoint.y + 1, 2,
			              bottom - centerPoint.y - 1, Terrain::EMPTY);
		}
		for (int x = right - 3; x > left; x--) {
			if (mapAt(level, x + (centerPoint.y * level.width()),
			          "SentryRoom::paint") == Terrain::EMPTY_SP) {
				Painter::set(level, x, centerPoint.y, Terrain::STATUE_SP);
			} else {
				Painter::set(level, x, centerPoint.y, Terrain::STATUE);
			}
		}
		dangerDist = 2 * (width() - 5);
	} else if (entranceDoor->x == right) {
		sentryPos.set(left + 1, centerPoint.y);
		Painter::fill(level, right - 1, top + 1, 1, height() - 2,
		              Terrain::EMPTY);
		if (entranceDoor->y > centerPoint.y) {
			treasurePos.set(right - 1, (top + 1 + centerPoint.y) / 2);
			Painter::fill(level, right - 2, top + 1, 2,
			              centerPoint.y - top - 1, Terrain::EMPTY);
		} else {
			treasurePos.set(right - 1, (bottom + 1 + centerPoint.y) / 2);
			Painter::fill(level, right - 2, centerPoint.y + 1, 2,
			              bottom - centerPoint.y - 1, Terrain::EMPTY);
		}
		for (int x = left + 3; x < right; x++) {
			if (mapAt(level, x + (centerPoint.y * level.width()),
			          "SentryRoom::paint") == Terrain::EMPTY_SP) {
				Painter::set(level, x, centerPoint.y, Terrain::STATUE_SP);
			} else {
				Painter::set(level, x, centerPoint.y, Terrain::STATUE);
			}
		}
		dangerDist = 2 * (width() - 5);
	} else if (entranceDoor->y == top) {
		sentryPos.set(centerPoint.x, bottom - 1);
		Painter::fill(level, left + 1, top + 1, width() - 2, 1,
		              Terrain::EMPTY);
		if (entranceDoor->x > centerPoint.x) {
			treasurePos.set((left + 1 + centerPoint.x) / 2, top + 1);
			Painter::fill(level, left + 1, top + 1,
			              centerPoint.x - left - 1, 2, Terrain::EMPTY);
		} else {
			treasurePos.set((right + centerPoint.x) / 2, top + 1);
			Painter::fill(level, centerPoint.x + 1, top + 1,
			              right - centerPoint.x - 1, 2, Terrain::EMPTY);
		}
		for (int y = bottom - 3; y > top; y--) {
			if (mapAt(level, centerPoint.x + (y * level.width()),
			          "SentryRoom::paint") == Terrain::EMPTY_SP) {
				Painter::set(level, centerPoint.x, y, Terrain::STATUE_SP);
			} else {
				Painter::set(level, centerPoint.x, y, Terrain::STATUE);
			}
		}
		dangerDist = 2 * (height() - 5);
	} else if (entranceDoor->y == bottom) {
		sentryPos.set(centerPoint.x, top + 1);
		Painter::fill(level, left + 1, bottom - 1, width() - 2, 1,
		              Terrain::EMPTY);
		if (entranceDoor->x > centerPoint.x) {
			treasurePos.set((left + 1 + centerPoint.x) / 2, bottom - 1);
			Painter::fill(level, left + 1, bottom - 2,
			              centerPoint.x - left - 1, 2, Terrain::EMPTY);
		} else {
			treasurePos.set((right + centerPoint.x) / 2, bottom - 1);
			Painter::fill(level, centerPoint.x + 1, bottom - 2,
			              right - centerPoint.x - 1, 2, Terrain::EMPTY);
		}
		for (int y = top + 3; y < bottom; y++) {
			if (mapAt(level, centerPoint.x + (y * level.width()),
			          "SentryRoom::paint") == Terrain::EMPTY_SP) {
				Painter::set(level, centerPoint.x, y, Terrain::STATUE_SP);
			} else {
				Painter::set(level, centerPoint.x, y, Terrain::STATUE);
			}
		}
		dangerDist = 2 * (height() - 5);
	}

	Painter::set(level, sentryPos, Terrain::PEDESTAL);
	spd::Ref<Sentry> sentry = spd::makeRef<Sentry>();
	sentry->pos = level.pointToCell(sentryPos);
	sentry->room = spd::makeRef<standard::EmptyRoom>();
	sentry->room->set(static_cast<const Rect&>(*this));
	sentry->initialChargeDelay = sentry->curChargeDelay =
		dangerDist / 3.0f + 0.1f;
	level.mobs.add(sentry);

	Painter::set(level, treasurePos, Terrain::PEDESTAL);
	// Java: level.drop( prize( level ), level.pointToCell(treasurePos) ).type
	//       = Heap.Type.CHEST;
	spd::Ref<Heap> heap = level.drop(prize(level), level.pointToCell(treasurePos));
	if (heap == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SentryRoom::paint(): Level::drop returned null");
	}
	heap->type = Heap::Type::CHEST;

	level.addItemToSpawn(spd::makeRef<items::potions::PotionOfHaste>());

	entranceDoor->set(Door::Type::REGULAR);
}

// Java: @Override public boolean canConnect(Point p) (:209-222)
bool SentryRoom::canConnect(const Point& p) const {
	if (!Room::canConnect(p)) {
		return false;
	}
	// don't place door in the exact center, if that exists
	if (width() % 2 == 1 && p.x == center().x) {
		return false;
	}
	if (height() % 2 == 1 && p.y == center().y) {
		return false;
	}
	return true;
}

const char* SentryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool SentryRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Sentry (:224-361)
// ---------------------------------------------------------------------------

// Java's instance initializer (:226-230):
//   spriteClass = SentrySprite.Red.class; properties.add(Property.IMMOVABLE);
SentryRoom::Sentry::Sentry() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SentrySprite$Red";
	properties_.add(Char::Property::IMMOVABLE);
}

const char* SentryRoom::Sentry::javaClassName() const {
	return kSentryName;
}

// Java: @Override protected boolean act() (:237-288)
bool SentryRoom::Sentry::act() {
	Level& level = levelOrThrow("Sentry::act()");
	if (heroFovAt(level, pos, "Sentry::act()")) {
		// Java: Bestiary.setSeen(getClass()); -- the registered class entry.
		journal::Bestiary::setSeen(spd::findClass(kSentryName));
	}

	if (fieldOfView.empty() ||
	    fieldOfView.size() != static_cast<size_t>(level.length())) {
		fieldOfView.assign(static_cast<size_t>(level.length()), 0);
	}
	level.updateFieldOfView(*this, fieldOfView);

	if (properties().contains(Char::Property::IMMOVABLE)) {
		// Java: throwItems(); -- ported now. A sentry carries no belongings,
		// so the Java loop body would be empty, but the real method runs.
		throwItems();
	}

	if (Dungeon::hero != nullptr) {
		const int heroPos = Dungeon::hero->pos;
		if (boolAt(fieldOfView, heroPos, "Sentry::act()") &&
		    mapAt(level, heroPos, "Sentry::act()") == Terrain::EMPTY_SP &&
		    roomInside(room, level.cellToPoint(heroPos)) &&
		    !Dungeon::hero->belongings.lostInventory()) {
			if (curChargeDelay > 0.001f) {  // helps prevent rounding errors
				if (curChargeDelay == initialChargeDelay) {
					// Java: ((SentrySprite) sprite).charge();
					// A sentry's spriteClass is SentrySprite, so the
					// downcast is Java's cast; headless has no sprite.
					if (static_cast<Char&>(*this).sprite != nullptr) {
						static_cast<actors::sprites::SentrySprite*>(
						    static_cast<Char&>(*this).sprite)
						    ->charge();
					}
				}
				curChargeDelay -= Dungeon::hero->cooldown();
				// pity mechanic so mistaps don't get people instakilled
				if (Dungeon::hero->cooldown() >= 0.34f) {
					Dungeon::hero->interrupt();
				}
			}

			if (curChargeDelay <= 0.001f) {
				curChargeDelay = 1.0f;
				// Java: sprite.zap(Dungeon.hero.pos);
				if (static_cast<Char&>(*this).sprite != nullptr) {
					static_cast<actors::sprites::SentrySprite*>(
					    static_cast<Char&>(*this).sprite)
					    ->zap(Dungeon::hero->pos);
				}
				// Java: ((SentrySprite) sprite).charge();
				if (static_cast<Char&>(*this).sprite != nullptr) {
					static_cast<actors::sprites::SentrySprite*>(
					    static_cast<Char&>(*this).sprite)
					    ->charge();
				}
			}

			spend(Dungeon::hero->cooldown());
			return true;
		} else {
			curChargeDelay = initialChargeDelay;
			// Java: sprite.idle();
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->idle();
			}
		}

		spend(Dungeon::hero->cooldown());
	} else {
		spend(1.0f);
	}
	return true;
}

// Java: public void onZapComplete() (:290-301)
void SentryRoom::Sentry::onZapComplete() {
	if (Dungeon::hero == nullptr) {
		// Java dereferences Dungeon.hero here.
		spd::throwJavaException(
			"NullPointerException",
			"Sentry::onZapComplete(): Dungeon.hero is null");
	}
	if (Char::hit(this, Dungeon::hero.get(), true)) {
		// Java: Dungeon.hero.damage(Random.NormalIntRange(2 + Dungeon.depth/2,
		//       4 + Dungeon.depth), new Eye.DeathGaze());
		// The nested DeathGaze buff is not ported; its dotted Java name is the
		// -fno-rtti damage source.
		Dungeon::hero->damage(
			Random::NormalIntRange(2 + Dungeon::depth / 2, 4 + Dungeon::depth),
			Char::DamageSource(
				"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
				"Eye$DeathGaze"));
		if (!Dungeon::hero->isAlive()) {
			// Java: Badges.validateDeathFromEnemyMagic();
			//       Dungeon.fail(this);
			//       GLog.n( Messages.capitalize(Messages.get(Char.class,
			//           "kill", name())) );
			Badges::validateDeathFromEnemyMagic();
			Dungeon::fail(spd::findClass(kSentryName));
			utils::GLog::n(messages::Messages::capitalize(
			    messages::Messages::get(charMessageClass(), "kill",
			                            name())));
		}
	} else {
		// Java: Dungeon.hero.sprite.showStatus( CharSprite.NEUTRAL,
		//       Dungeon.hero.defenseVerb() );
		actors::sprites::CharSprite* heroSprite =
		    static_cast<Char&>(*Dungeon::hero).sprite;
		if (heroSprite != nullptr) {
			heroSprite->showStatus(actors::sprites::CharSprite::NEUTRAL,
			                       Dungeon::hero->defenseVerb());
		}
	}
}

// Java: @Override public CharSprite sprite() (:303-310)
actors::sprites::CharSprite* SentryRoom::Sentry::sprite() {
	// Java: SentrySprite sprite = (SentrySprite) super.sprite();
	//       if (curChargeDelay != initialChargeDelay) sprite.charge();
	//       return sprite;
	// A sentry's spriteClass is SentrySprite::Red, so the downcast is Java's
	// cast. Mob::sprite() refuses loudly when no sprite can be built.
	actors::sprites::SentrySprite* sentrySprite =
		static_cast<actors::sprites::SentrySprite*>(Mob::sprite());
	if (curChargeDelay != initialChargeDelay) {
		sentrySprite->charge();
	}
	return sentrySprite;
}

// Java: @Override public int attackSkill(Char target) (:312-315)
int32_t SentryRoom::Sentry::attackSkill(Char* target) {
	(void)target;
	return 20 + Dungeon::depth * 2;
}

// Java: @Override public int defenseSkill( Char enemy ) (:317-320)
int32_t SentryRoom::Sentry::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public void damage( int dmg, Object src ) (:322-325) -- do
// nothing.
void SentryRoom::Sentry::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
}

// Java: @Override public boolean add( Buff buff ) (:327-330)
bool SentryRoom::Sentry::add(const spd::Ref<actors::buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:332-335)
bool SentryRoom::Sentry::reset() {
	return true;
}

// Java: @Override public boolean interact(Char c) (:337-340)
bool SentryRoom::Sentry::interact(Char* c) {
	(void)c;
	return true;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:346-352)
void SentryRoom::Sentry::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putFloat(kInitialDelay, initialChargeDelay);
	bundle.putFloat(kCurDelay, curChargeDelay);
	bundle.putBundlable(kRoom, room.get());
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:354-360)
void SentryRoom::Sentry::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	initialChargeDelay = bundle.getFloat(kInitialDelay);
	curChargeDelay = bundle.getFloat(kCurDelay);
	// Java: room = (EmptyRoom) bundle.get(ROOM);
	// The port's Bundle::get aborts on a missing key while Java returns null,
	// so the contains() guard keeps Java's null case.
	if (!bundle.contains(kRoom)) {
		room = nullptr;
		return;
	}
	std::unique_ptr<spd::Bundlable> restored(bundle.get(kRoom));
	// Java's checked cast. EmptyRoom has no subclasses in the reference tree,
	// so the exact runtime name is the whole cast.
	if (std::strcmp(restored->javaClassName(), kEmptyRoomName) != 0) {
		spd::throwJavaException("ClassCastException",
		                        "Sentry::restoreFromBundle: room is not an "
		                        "EmptyRoom");
	}
	room = spd::Ref<standard::EmptyRoom>(
		static_cast<standard::EmptyRoom*>(restored.release()));
}

// The generated registry drops its unportedClass() stub for these names when
// these registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredSentryRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SentryRoom",
	SentryRoom);

const bool kRegisteredSentry = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"SentryRoom$Sentry",
	SentryRoom::Sentry);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
