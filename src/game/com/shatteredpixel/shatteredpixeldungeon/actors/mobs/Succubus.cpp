// SPD-MCU -- port of ...actors.mobs.Succubus. See Succubus.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Succubus.h"

#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Succubus";

// The buffs/items the Java bodies name: Buff::affect/prolong take the dotted
// class name in the registry-based port.
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kScrollOfIdentify =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify";
const char* const kScrollOfUpgrade =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade";

// Java: private static final String BLINK_CD = "blink_cd"; (:186)
const char* const BLINK_CD = "blink_cd";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Succubus",
	Succubus);

// Charm and Barrier are named here only as strings (Buff::affect takes the
// dotted name) and through template arguments, so this TU would otherwise
// reference no out-of-line symbol of theirs. A static library then drops
// Charm.cpp.obj / Barrier.cpp.obj and their SPD_REGISTER_CLASS initializers
// never run, which is exactly the ClassNotFoundException the registry lookup
// throws. These never-called thunks supply the missing references:
// constructing the buff names its constructor. The volatile reads in
// attackProc() stop the optimiser from discarding them -- [[maybe_unused]]
// alone, or even `(void)kLinkCharm`, is dropped at -O2 (GrippingTrap.cpp's
// kLinkCripple, verified with clang -O2).
spd::Ref<buffs::Charm> (*volatile const kLinkCharm)() = []() {
	return spd::makeRef<buffs::Charm>();
};
spd::Ref<buffs::Barrier> (*volatile const kLinkBarrier)() = []() {
	return spd::makeRef<buffs::Barrier>();
};

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A null enemy is
// Java's null target (the factory in Buff.h refuses it with a
// NullPointerException, exactly where Java NPE'd); a char without a shared
// owner cannot yield a Ref (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Shaman/Warlock convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Succubus::attackProc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char> (Succubus.java:98)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// The headless-observable subset of
//   ScrollOfTeleportation.appear( Char ch, int pos )   (ScrollOfTeleportation
//                                                       .java:292-323)
// ScrollOfTeleportation is unported. Its only gameplay line is
// `ch.move( pos, false )` (Char.move itself calls Level.occupyCell); the rest is
// sprite motion/placement, an AlphaTweener, Speck emitters, camera follow and a
// teleport sound. With the headless null sprite those branches are unreachable,
// so the move is reproduced and a non-null sprite (which would reach them)
// refuses instead of silently dropping the VFX (the Golem.cpp precedent).
void appear(Char& ch, int dest) {
	// Java: ch.sprite.interruptMotion(); (:294)
	if (ch.sprite != nullptr) {
		unportedMethod("ScrollOfTeleportation::appear",
		               "CharSprite::interruptMotion (ScrollOfTeleportation.java:"
		               "294)");
	}

	// Java: the heroFOV sound/emitter checks (:296-302) are audio/visual only.
	ch.move(dest, false);

	// Java (:305-322): sprite placement, the AlphaTweener, the emitter or
	// Camera.main.panFollow. All of them are sprite-side; the null sprite
	// skips them.
	if (ch.sprite != nullptr) {
		unportedMethod("ScrollOfTeleportation::appear",
		               "CharSprite::place/alpha/emitter and Camera "
		               "(ScrollOfTeleportation.java:305-322)");
	}
}

// Java's Reflection.newInstance over a Generator.Category class list. The
// registry is the -fno-rtti replacement; an unported class refuses loudly
// instead of being silently skipped (Generator::instantiateSelected's policy).
spd::Ref<items::Item> instantiateItem(const char* javaClassName) {
	spd::Class* const cls = spd::findClass(javaClassName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Succubus::createLoot(): the selected scroll %s is not ported yet "
			"(Succubus.java:179)",
			javaClassName);
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Succubus::createLoot(): registry factory for %s returned null",
			javaClassName);
	}
	if (std::strcmp(raw->javaClassName(), javaClassName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"Succubus::createLoot(): registry entry %s constructed %s",
			javaClassName, raw->javaClassName());
	}
	return spd::Ref<items::Item>(static_cast<items::Item*>(raw));
}

}  // namespace

// Java's instance initializer (:55-69) and the immunity block (:182-184).
Succubus::Succubus() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SuccubusSprite";

	HP = HT = 80;
	defenseSkill_ = 25;
	// Java: viewDistance = Light.DISTANCE; -- Light.h is delivered by Wave 22A.
	viewDistance = buffs::Light::DISTANCE;

	EXP = 12;
	maxLvl = 25;

	// Java: loot = Generator.Category.SCROLL;
	lootCategory = items::Generator::Category::SCROLL;
	lootChance_ = 0.33f;

	properties_.add(Char::Property::DEMONIC);

	// Java: { immunities.add( Charm.class ); } (:182-184)
	immunities.add(spd::String(kCharm));
}

const char* Succubus::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 25, 30 ); (:73)
int32_t Succubus::damageRoll() {
	return Random::NormalIntRange(25, 30);
}

// Java: @Override public int attackProc( Char enemy, int damage ) (:76-108)
//   damage = super.attackProc( enemy, damage );
//   if (enemy.buff(Charm.class) != null){
//       int shield = (HP - HT) + (5 + damage);
//       if (shield > 0){
//           HP = HT;
//           if (shield < 5) sprite.showStatusWithIcon(..., 5-shield, HEALING);
//           Buff.affect(this, Barrier.class).setShield(shield);
//           sprite.showStatusWithIcon(..., shield, SHIELDING);
//       } else {
//           HP += 5 + damage;
//           sprite.showStatusWithIcon(..., "5", HEALING);
//       }
//       if (Dungeon.level.heroFOV[pos]) Sample...;
//   } else if (Random.Int( 3 ) == 0) {
//       Charm c = Buff.affect( enemy, Charm.class, Charm.DURATION/2f );
//       c.object = id();
//       c.ignoreNextHit = true;
//       if (Dungeon.level.heroFOV[enemy.pos]) { enemy.sprite...; Sample...; }
//   }
//   return damage;
int32_t Succubus::attackProc(Char* enemy, int32_t damage) {
	// Mob does not override attackProc(), so super.attackProc() is Char's.
	damage = Mob::attackProc(enemy, damage);

	// Java NPEs at enemy.buff(...); refuse instead of dereferencing.
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Succubus::attackProc(): enemy is null (Succubus.java:80)");
	}

	if (enemy->buff(kCharm) != nullptr) {

		const int32_t shield = (HP - HT) + (5 + damage);
		if (shield > 0) {
			HP = HT;
			if (shield < 5 && static_cast<Char&>(*this).sprite != nullptr) {
				// Mob::sprite() hides Char's `sprite` field, so the field is
				// read through the base. The status text is VFX only.
				unportedMethod(
					"Succubus::attackProc()",
					"CharSprite::showStatusWithIcon and FloatingText::HEALING "
					"(Succubus.java:85)");
			}

			if (weak_from_this().expired()) {
				spd::throwJavaException(
					"IllegalStateException",
					"Succubus::attackProc(): this Succubus has no shared "
					"owner; construct it with spd::makeRef or the class "
					"registry");
			}
			buffs::Buff::affect<buffs::Barrier>(shared_from_this(), kBarrier)
				->setShield(shield);
			// Linker anchor, not a call: see kLinkBarrier.
			(void)kLinkBarrier;

			if (static_cast<Char&>(*this).sprite != nullptr) {
				unportedMethod(
					"Succubus::attackProc()",
					"CharSprite::showStatusWithIcon and FloatingText::"
					"SHIELDING (Succubus.java:89)");
			}
		} else {
			HP += 5 + damage;
			if (static_cast<Char&>(*this).sprite != nullptr) {
				unportedMethod(
					"Succubus::attackProc()",
					"CharSprite::showStatusWithIcon and FloatingText::HEALING "
					"(Succubus.java:92)");
			}
		}

		// Java: if (Dungeon.level.heroFOV[pos]) Sample.INSTANCE.play(...).
		// Sample/Assets are unported and audio only, so the sound (and the
		// heroFOV read that gates it) is skipped: no gameplay state depends
		// on it.

	} else if (Random::Int(3) == 0) {

		const spd::Ref<buffs::Charm> c = buffs::Buff::affect<buffs::Charm>(
			refOf(enemy), kCharm, buffs::Charm::DURATION / 2.0f);
		c->object = id();
		// so that the -5 duration from the succubus hit is ignored
		c->ignoreNextHit = true;
		// Linker anchor, not a call: see kLinkCharm.
		(void)kLinkCharm;

		// Java: if (Dungeon.level.heroFOV[enemy.pos]) {
		//           enemy.sprite.centerEmitter().start(...HEART...);
		//           Sample.INSTANCE.play(Assets.Sounds.CHARMS);
		//       } (:101-104)
		// The emitter and the sound are sprite/audio only. The headless
		// sprite is null; a real sprite would need CharSprite, which is not
		// ported.
		if (enemy->sprite != nullptr) {
			unportedMethod(
				"Succubus::attackProc()",
				"CharSprite::centerEmitter, Speck::HEART and Sample "
				"(Succubus.java:102-103)");
		}
	}

	return damage;
}

// Java: @Override public int attackSkill( Char target ) (:163-165)
//   return 40;
int32_t Succubus::attackSkill(Char* target) {
	(void)target;
	return 40;
}

// Java: @Override public int drRoll() (:168-170)
//   return super.drRoll() + Random.NormalIntRange(0, 10);
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right. Mob does
// not override drRoll(), so super.drRoll() is Char's.
int32_t Succubus::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 10);
}

// Java: @Override protected boolean getCloser( int target ) (:110-127)
//   if (fieldOfView[target] && Dungeon.level.distance( pos, target ) > 2
//           && blinkCooldown <= 0 && !rooted) {
//       if (blink( target )) { spend(-1 / speed()); return true; }
//       else return false;
//   } else {
//       blinkCooldown--;
//       return super.getCloser( target );
//   }
//
// C++ SHADOW: see Succubus.h.
bool Succubus::getCloser(int target) {
	// Java reads fieldOfView[target] first: a null array NPEs, an index past
	// its length throws AIOOBE. Refuse loudly instead of reading UB.
	if (fieldOfView.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"Succubus::getCloser(): fieldOfView is null (Succubus.java:112)");
	}
	if (target < 0 || static_cast<size_t>(target) >= fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Succubus::getCloser(): target %d is outside fieldOfView[%d] "
			"(Succubus.java:112)",
			target, static_cast<int>(fieldOfView.size()));
	}

	const bool inFov = fieldOfView[static_cast<size_t>(target)] != 0;
	// Java's && short-circuits: Dungeon.level is read only when the FOV test
	// passed.
	if (inFov && !Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Succubus::getCloser(): Dungeon.level is null "
			"(Succubus.java:112)");
	}

	if (inFov && Dungeon::level->distance(pos, target) > 2 &&
	    blinkCooldown <= 0 && !rooted) {
		if (blink(target)) {
			// Java: spend(-1 / speed()); -- the int -1 widens to float.
			spend(-1.0f / speed());
			return true;
		}
		return false;
	}

	blinkCooldown--;
	return Mob::getCloser(target);
}

// Java: private boolean blink( int target ) (:129-160)
bool Succubus::blink(int target) {
	mechanics::Ballistica route(pos, target,
	                            mechanics::Ballistica::PROJECTILE);
	if (!route.collisionPos.has_value()) {
		// Java unboxes the nullable Integer; the constructor always assigns
		// one, so an empty optional is a port invariant violation.
		spd::throwJavaException(
			"NullPointerException",
			"Succubus::blink(): Ballistica.collisionPos is null "
			"(Succubus.java:132)");
	}
	int cell = *route.collisionPos;

	// can't occupy the same cell as another char, so move back one.
	if (Actor::findChar(cell) != nullptr && cell != pos) {
		cell = route.path.get(route.dist - 1);
	}

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Succubus::blink(): Dungeon.level is null (Succubus.java:138)");
	}
	levels::Level& level = *Dungeon::level;

	// Java indexes the level arrays unchecked and throws AIOOBE at the map
	// edge. Refuse loudly for the collision cell (the Golem policy skips
	// out-of-range neighbours below).
	if (cell < 0 || cell >= level.length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Succubus::blink(): cell %d is outside the level "
			"(Succubus.java:138)",
			cell);
	}

	if (level.avoid[static_cast<size_t>(cell)] ||
	    (properties().contains(Char::Property::LARGE) &&
	     !level.openSpace[static_cast<size_t>(cell)])) {

		std::vector<int32_t> candidates;
		for (const int32_t n : PathFinder::NEIGHBOURS8) {
			cell = *route.collisionPos + n;
			// Java indexes unchecked and throws AIOOBE at the edge; the port
			// follows PathFinder.h's documented policy and treats an
			// out-of-range neighbour as "no such cell" (Golem.cpp).
			if (cell < 0 || cell >= level.length()) {
				continue;
			}
			const size_t at = static_cast<size_t>(cell);
			if (level.passable[at] && Actor::findChar(cell) == nullptr &&
			    (!properties().contains(Char::Property::LARGE) ||
			     level.openSpace[at])) {
				candidates.push_back(cell);
			}
		}
		if (!candidates.empty()) {
			cell = *Random::element(candidates);
		} else {
			blinkCooldown = Random::IntRange(4, 6);
			return false;
		}
	}

	appear(*this, cell);

	blinkCooldown = Random::IntRange(4, 6);
	return true;
}

// Java: @Override public Item createLoot() (:172-180)
//   Class<?extends Scroll> loot;
//   do {
//       loot = (Class<? extends Scroll>) Random.oneOf(Generator.Category.SCROLL.classes);
//   } while (loot == ScrollOfIdentify.class || loot == ScrollOfUpgrade.class);
//   return Reflection.newInstance(loot);
spd::Ref<items::Item> Succubus::createLoot() {
	const std::vector<const char*>& classes =
		items::Generator::info(items::Generator::Category::SCROLL).classes;

	const char* lootClass = nullptr;
	do {
		const char* const* const chosen = Random::element(classes);
		if (chosen == nullptr) {
			// Java's Random.oneOf throws on an empty array; the SCROLL table is
			// never empty.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Succubus::createLoot(): Generator.Category.SCROLL.classes "
				"is empty (Succubus.java:176)");
		}
		lootClass = *chosen;
	} while (std::strcmp(lootClass, kScrollOfIdentify) == 0 ||
	         std::strcmp(lootClass, kScrollOfUpgrade) == 0);

	return instantiateItem(lootClass);
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:188-192)
void Succubus::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(BLINK_CD, blinkCooldown);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:194-198)
void Succubus::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	blinkCooldown = bundle.getInt(BLINK_CD);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
