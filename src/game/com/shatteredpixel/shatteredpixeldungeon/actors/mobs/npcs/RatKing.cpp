// SPD-MCU -- port of ...actors.mobs.npcs.RatKing (SPN v4.0.3),
// implementation. RatKing.h owns the scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/RatKing.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing";
const char* const kKingsCrown =
	"com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown";
const char* const kRatmogrify =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify";

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// The Messages class chain RatKing.java walks: RatKing -> NPC -> Mob -> Char
// -> Actor -> java.lang.Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
const messages::MessageClass kMobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob", &kCharClass};
const messages::MessageClass kNpcClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
	&kMobClass};
const messages::MessageClass kRatKingClass{kName, &kNpcClass};

}  // namespace

// Java's instance initializer (:43-47).
RatKing::RatKing() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.RatKingSprite";

	state = SLEEPING;
}

// Java: @Override public int defenseSkill( Char enemy ) (:49-52)
int32_t RatKing::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public float speed() (:54-57)
float RatKing::speed() {
	return 2.0f;
}

// Java: @Override protected Char chooseEnemy() (:59-62) -- return null;
Char* RatKing::chooseEnemy() {
	return nullptr;
}

// Java: @Override public void damage( int dmg, Object src ) (:64-67)
void RatKing::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
	// do nothing
}

// Java: @Override public boolean add( Buff buff ) (:69-72)
bool RatKing::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:74-77)
bool RatKing::reset() {
	return true;
}

// Java: @Override protected void onAdd() (:81-87). Verbatim: Mob::onAdd()
// clears firstAdded, so the yell condition is dead code in Java too.
void RatKing::onAdd() {
	Mob::onAdd();
	if (firstAdded && Dungeon::depth != 5) {
		// Java: yell( Messages.get(this, "confused") ); -- Mob::yell refuses
		// (GLog unported). Unreachable, but kept verbatim.
		unportedMethod("RatKing::onAdd()",
		               "GLog (yell) (RatKing.java:85)");
	}
}

// Java: @Override public Notes.Landmark landmark() (:89-92)
const char* RatKing::landmark() {
	return Dungeon::depth == 5
	           ? "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	             "Landmark.RAT_KING"
	           : nullptr;
}

// Java: @Override protected boolean act() (:94-112).
bool RatKing::act() {
	levels::Level& level = [&]() -> levels::Level& {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"RatKing::act(): Dungeon.level is null");
		}
		return *Dungeon::level;
	}();

	if (Dungeon::depth < 5) {
		if (pos == level.exit()) {
			destroy();
			// Java: sprite.killAndErase(); -- CharSprite unported.
			if (static_cast<Char&>(*this).sprite != nullptr) {
				unportedMethod("RatKing::act()",
				               "CharSprite::killAndErase (RatKing.java:99)");
			}
		} else {
			target = level.exit();
		}
	} else if (Dungeon::depth > 5) {
		if (pos == level.entrance()) {
			destroy();
			// Java: sprite.killAndErase(); -- CharSprite unported.
			if (static_cast<Char&>(*this).sprite != nullptr) {
				unportedMethod("RatKing::act()",
				               "CharSprite::killAndErase (RatKing.java:106)");
			}
		} else {
			target = level.entrance();
		}
	}
	return NPC::act();
}

// Java: @Override public boolean interact(Char c) (:116-168).
bool RatKing::interact(Char* c) {
	// Java: sprite.turnTo( pos, c.pos ); -- VFX only.
	if (static_cast<Char&>(*this).sprite != nullptr) {
		unportedMethod("RatKing::interact()",
		               "CharSprite::turnTo (RatKing.java:118)");
	}

	if (c != Dungeon::hero.get()) {
		return NPC::interact(c);
	}

	const spd::Ref<items::Item> crown =
		Dungeon::hero->belongings.getItem(kKingsCrown);
	if (state == SLEEPING) {
		notice();
		// Java: yell( Messages.get(this, "not_sleeping") ); -- yell refuses.
		unportedMethod("RatKing::interact()", "GLog (yell) (RatKing.java:127)");
	} else if (crown != nullptr) {
		if (Dungeon::hero->belongings.armor() == nullptr) {
			// Java: yell( Messages.get(RatKing.class, "crown_clothes") );
			unportedMethod("RatKing::interact()",
			               "GLog (yell) (RatKing.java:131)");
		} else {
			// Java: Badges.validateRatmogrify();
			//       GameScene.show(new WndOptions(... crown upgrade ...));
			unportedMethod("RatKing::interact()",
			               "Badges and the crown WndOptions/"
			               "WndInfoArmorAbility (RatKing.java:133-160)");
		}
	} else if (Dungeon::hero->armorAbility != nullptr &&
	           std::strcmp(Dungeon::hero->armorAbility->javaClassName(),
	                       kRatmogrify) == 0) {
		// Java: yell( Messages.get(RatKing.class, "crown_after") );
		unportedMethod("RatKing::interact()",
		               "GLog (yell) (RatKing.java:163)");
	} else {
		// Java: yell( Messages.get(this, "what_is_it") );
		unportedMethod("RatKing::interact()",
		               "GLog (yell) (RatKing.java:165)");
	}
}

// Java: @Override public String description() (:170-181).
spd::String RatKing::description() {
	if (Dungeon::hero != nullptr && Dungeon::hero->armorAbility != nullptr &&
	    std::strcmp(Dungeon::hero->armorAbility->javaClassName(), kRatmogrify) ==
	        0) {
		return messages::Messages::get(&kRatKingClass, "desc_crown");
	}
	// Java: else if (Holiday.getCurrentHoliday() == Holiday.APRIL_FOOLS) ...
	//       else if (... WINTER_HOLIDAYS) ...
	//       else return super.description();
	// Holiday is unported; super.description() is itself a loud refusal
	// (Mob.cpp), so there is no representable path past this point.
	unportedMethod("RatKing::description()", "Holiday (RatKing.java:174-177)");
}

const char* RatKing::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing", RatKing);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
