// SPD-MCU -- port of ...items.stones.StoneOfAggression. See
// StoneOfAggression.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfAggression.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAggression";

const char* const kAggressionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfAggression$Aggression";

// Java: `target instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this is
// exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam (the
// FlockTrap convention).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned; a char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the Acidic/FlockTrap convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
StoneOfAggression::StoneOfAggression() {
	image_ = sprites::ItemSpriteSheet::STONE_AGGRESSION;
}

			"StoneOfAggression::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char> (StoneOfAggression.java:51)",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:44-57).
void StoneOfAggression::activate(int32_t cell) {
	actors::Char* const ch = actors::Actor::findChar(cell);

	// Java: if (ch != null && !Char.hasProp(ch, BOSS) &&
	//           !Char.hasProp(ch, MINIBOSS))
	//           Buff.prolong(ch, Aggression.class, Aggression.DURATION); (:48-52)
	if (ch != nullptr &&
	    !actors::Char::hasProp(ch, actors::Char::Property::BOSS) &&
	    !actors::Char::hasProp(ch, actors::Char::Property::MINIBOSS)) {
		actors::buffs::Buff::prolong<Aggression>(refOf(*ch), kAggressionName,
		                                         Aggression::DURATION);
	}

	// Java: CellEmitter.center(cell).start(Speck.factory(Speck.SCREAM),
	// 0.3f, 3); Sample.INSTANCE.play(Assets.Sounds.READ); (:54-55) -- VFX/audio.
}

// ---------------------------------------------------------------------------
// Aggression (:59-97)
// ---------------------------------------------------------------------------

StoneOfAggression::Aggression::Aggression() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:68-71): return BuffIndicator.TARGETED;
int32_t StoneOfAggression::Aggression::icon() {
	return ui::BuffIndicator::TARGETED;
}

// Java (:73-76): return Math.max(0, (DURATION - visualcooldown()) / DURATION);
float StoneOfAggression::Aggression::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:78-95).
void StoneOfAggression::Aggression::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Aggression::detach: target is null (Java NPE'd at target.isAlive, "
			"StoneOfAggression.java:81)");
	}

	// Java: if (target.isAlive()) { if (target.alignment == ENEMY) {
	//           for (Mob m : Dungeon.level.mobs) { ... } } }
	if (target->isAlive()) {
		if (target->alignment == actors::Char::Alignment::ENEMY) {
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"Aggression::detach: Dungeon.level is null (Java NPE'd at "
					"Dungeon.level.mobs, StoneOfAggression.java:83)");
			}
			const bool targetIsMob = isMob(*target);
			for (const spd::Ref<actors::mobs::Mob>& m :
			     Dungeon::level->mobs) {
				// Java: if (m.alignment == ENEMY && m.isTargeting(target))
				//           m.aggro(null);
				if (m->alignment == actors::Char::Alignment::ENEMY &&
				    m->isTargeting(target)) {
					m->aggro(nullptr);
				}
				// Java: if (target instanceof Mob &&
				//           ((Mob) target).isTargeting(m))
				//           ((Mob) target).aggro(null);
				if (targetIsMob &&
				    static_cast<actors::mobs::Mob*>(target)->isTargeting(
				        m.get())) {
					static_cast<actors::mobs::Mob*>(target)->aggro(nullptr);
				}
			}
		}
	}

	// Java: super.detach();
	actors::buffs::FlavourBuff::detach();
}

const char* StoneOfAggression::Aggression::javaClassName() const {
	return kAggressionName;
}

bool StoneOfAggression::Aggression::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kAggressionName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* StoneOfAggression::Aggression::messageClass() const {
	static const messages::MessageClass kAggressionClass{
		kAggressionName, actors::buffs::FlavourBuff::messageClass()};
	return &kAggressionClass;
}

// -fno-rtti / Messages seams.

const char* StoneOfAggression::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfAggression::staticMessageClass() {
	static const messages::MessageClass kStoneOfAggressionClass{
		kName, Runestone::staticMessageClass()};
	return &kStoneOfAggressionClass;
}

const messages::MessageClass* StoneOfAggression::messageClass() const {
	return staticMessageClass();
}

bool StoneOfAggression::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfAggression = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAggression",
	StoneOfAggression);

const bool kRegisteredAggression = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfAggression$Aggression",
	StoneOfAggression::Aggression);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
