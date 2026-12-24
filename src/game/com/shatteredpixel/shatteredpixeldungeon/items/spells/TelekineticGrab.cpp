// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// TelekineticGrab (SPN v4.0.3), implementation. TelekineticGrab.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/TelekineticGrab.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.TelekineticGrab";
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const kDwarfKing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";

// Java: Messages.get(hero, ...) resolves against the Hero class. Hero declares
// no messageClass() seam, so the descriptor is repeated here (the
// WndWandmaker pattern); you_now_have lives under actors.hero.hero.
const messages::MessageClass HERO_MESSAGES = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", nullptr};

bool solidAt(const levels::Level& level, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.solid.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: solid[%d] is out of range (size %d)", where, pos,
			static_cast<int>(level.solid.size()));
	}
	return level.solid[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java's instance initializer (:35-41).
TelekineticGrab::TelekineticGrab() {
	image_ = sprites::ItemSpriteSheet::TELE_GRAB;
	// Recipe.OUT_QUANTITY -- the nested Recipe is unported; its constant is 8.
	talentChance = 1.0f / 8.0f;
}

// Java (:44-51). The BEACON colour is a VFX difference only.
void TelekineticGrab::fx(mechanics::Ballistica& bolt) {
	TargetedSpell::fx(bolt);
}

// Java (:54-57).
float TelekineticGrab::timeToCast() {
	// Time is processed in the spell's logic, as it relates to items picked
	// up.
	return 0.0f;
}

// Java (:60-117).
void TelekineticGrab::affectTarget(mechanics::Ballistica& bolt,
                                  actors::hero::Hero& hero) {
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException("NullPointerException",
		                        "TelekineticGrab::affectTarget: collisionPos "
		                        "is null (Java would unbox null)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TelekineticGrab::affectTarget: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.solid, TelekineticGrab.java:66)");
	}
	levels::Level& level = *Dungeon::level;

	actors::Char* ch = actors::Actor::findChar(*bolt.collisionPos);

	// Special logic for DK when he is on his throne.
	if (ch == nullptr && bolt.path.size() > bolt.dist + 1) {
		ch = actors::Actor::findChar(bolt.path.get(bolt.dist + 1));
		if (!(ch != nullptr &&
		      std::strcmp(ch->javaClassName(), kDwarfKing) == 0 &&
		      solidAt(level, ch->pos, "TelekineticGrab::affectTarget"))) {
			ch = nullptr;
		}
	}

	float totalpickupTime = 0.0f;

	if (ch != nullptr && ch->buff(kPinCushion) != nullptr) {
		while (ch->buff(kPinCushion) != nullptr) {
			const spd::Ref<actors::buffs::PinCushion> pin =
				std::static_pointer_cast<actors::buffs::PinCushion>(
					ch->buff(kPinCushion));
			const spd::Ref<Item> item = pin->grabOne();

			if (item->doPickUp(&hero, ch->pos)) {
				totalpickupTime += item->pickupDelay();
				utils::GLog::i(messages::Messages::capitalize(
					messages::Messages::get(&HERO_MESSAGES, "you_now_have",
					                        item->name())));
			} else {
				utils::GLog::w(
					messages::Messages::get(messageClass(), "cant_grab"));
				level.drop(item, ch->pos);
				if (level.heaps.find(ch->pos) != nullptr) {
					const spd::Ref<Heap> h = *level.heaps.find(ch->pos);
					if (h->sprite != nullptr) h->sprite->drop();
				}
				break;
			}
		}

		// Casting the spell takes at most 1 turn.
		if (totalpickupTime > 1.0f) {
			hero.spend(-(totalpickupTime - 1.0f));
		}

	} else if (level.heaps.find(*bolt.collisionPos) != nullptr) {
		const spd::Ref<Heap>& h = *level.heaps.find(*bolt.collisionPos);

		if (h->type != Heap::Type::HEAP) {
			utils::GLog::w(
				messages::Messages::get(messageClass(), "cant_grab"));
			hero.spend(actors::Actor::TICK);
			if (h->sprite != nullptr) {
				h->sprite->drop();
			}
		} else {
			while (!h->isEmpty()) {
				const spd::Ref<Item> item = h->peek();
				if (item->doPickUp(&hero, h->pos)) {
					h->pickUp();
					totalpickupTime += item->pickupDelay();
					utils::GLog::i(messages::Messages::capitalize(
						messages::Messages::get(&HERO_MESSAGES,
						                        "you_now_have",
						                        item->name())));
				} else {
					utils::GLog::w(messages::Messages::get(messageClass(),
					                                      "cant_grab"));
					if (h->sprite != nullptr) {
						h->sprite->drop();
					}
					break;
				}
			}

			// Casting the spell takes at most 1 turn.
			if (totalpickupTime > 1.0f) {
				hero.spend(-(totalpickupTime - 1.0f));
			}
		}

	} else {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_target"));
		hero.spend(actors::Actor::TICK);
	}

	onSpellused();
}

// Java (:119-123).
int TelekineticGrab::value() {
	return static_cast<int>(50 * (quantity() / 8.0f));
}

// Java (:125-127).
int TelekineticGrab::energyVal() {
	return static_cast<int>(10 * (quantity() / 8.0f));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TelekineticGrab::javaClassName() const {
	return kName;
}

const messages::MessageClass* TelekineticGrab::staticMessageClass() {
	static const messages::MessageClass kTelekineticGrabClass{
		kName, TargetedSpell::staticMessageClass()};
	return &kTelekineticGrabClass;
}

const messages::MessageClass* TelekineticGrab::messageClass() const {
	return staticMessageClass();
}

bool TelekineticGrab::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TargetedSpell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredTelekineticGrab = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.TelekineticGrab",
	TelekineticGrab);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
