// SPD-MCU -- port of ...actors.mobs.Thief. See Thief.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"

#include <cmath>
#include <cstddef>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief";

// Java: private static final String ITEM = "item"; (:61)
const char* const ITEM = "item";

// -fno-rtti: exact dotted class names stand in for Java's instanceof.
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kHoneypot =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot";
const char* const kShatteredPot =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot";
// Every Item lives under this package; used as the pre-cast sanity check in
// restoreFromBundle (see there).
const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief", Thief);

}  // namespace

// Java's instance initializer (:43-59).
Thief::Thief() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ThiefSprite";

	HP = HT = 20;
	defenseSkill_ = 12;

	EXP = 5;
	maxLvl = 11;

	// Java: loot = Random.oneOf(Generator.Category.RING,
	//                            Generator.Category.ARTIFACT); (:52)
	// The port's single typed loot slot cannot hold two possibilities, so the
	// draw happens once here, with Java's varargs array order (RING first),
	// and the chosen category is stored in lootCategory. This is the
	// constructor's one RNG draw: tests that pin a later draw must seed
	// before constructing.
	items::Generator::Category categories[2] = {
		items::Generator::Category::RING,
		items::Generator::Category::ARTIFACT};
	lootCategory = Random::oneOf(categories, 2);

	lootChance_ = 0.03f;  // initially, see lootChance()

	WANDERING = spd::makeRef<Wandering>(*this);
	FLEEING = spd::makeRef<Fleeing>(*this);

	properties_.add(Char::Property::UNDEAD);
}

// Java: WANDERING = new Wandering(); FLEEING = new Fleeing(); (:55-56)
// Out-of-line so the Thief-to-Mob reference conversion sees a complete Thief.
Thief::Wandering::Wandering(Thief& t) : Mob::Wandering(t), thief_(t) {}

Thief::Fleeing::Fleeing(Thief& t) : Mob::Fleeing(t), thief_(t) {}

const char* Thief::javaClassName() const {
	return kName;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:63-67)
//   super.storeInBundle(bundle);
//   bundle.put(ITEM, item);
void Thief::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	// Java's put(key, null) writes nothing, which putBundlable reproduces.
	bundle.putBundlable(ITEM, item.get());
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:69-73)
//   super.restoreFromBundle(bundle);
//   item = (Item)bundle.get(ITEM);
void Thief::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);

	spd::Bundlable* const raw = bundle.get(ITEM);
	if (raw == nullptr) {
		// A missing key is Java's null.
		item = nullptr;
		return;
	}

	// -fno-rtti has no runtime hierarchy table, so Java's blind (Item) cast is
	// the port's established blind Bundlable downcast (Char::restoreFromBundle
	// does the same for buffs, Char.cpp:1667-1672). The package check rejects
	// the common corrupt case (a buff, level or actor) before the cast, and
	// isInstanceOf(Item) then checks Item's class contract before the Ref is
	// adopted. A non-Item Bundlable that happens to live in the items package
	// would still slip past the name check, exactly like Java's unchecked
	// cast; a valid save only ever holds an Item here.
	if (std::strncmp(raw->javaClassName(), kItemsPrefix,
	                 std::strlen(kItemsPrefix)) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"Thief::restoreFromBundle(): %s cannot be cast to Item",
			raw->javaClassName());
	}
	items::Item* const asItem = static_cast<items::Item*>(raw);
	if (!asItem->isInstanceOf(kItemName)) {
		spd::throwJavaException(
			"ClassCastException",
			"Thief::restoreFromBundle(): %s cannot be cast to Item",
			raw->javaClassName());
	}
	item = spd::Ref<items::Item>(asItem);
}

// Java: @Override public float speed() (:75-79)
//   if (item != null) return (5*super.speed())/6;
//   else return super.speed();
// Java is float*int/int, left to right; the literals keep float arithmetic.
float Thief::speed() {
	if (item != nullptr) return (5.0f * Mob::speed()) / 6.0f;
	return Mob::speed();
}

// Java: return Random.NormalIntRange( 1, 10 ); (:83)
int32_t Thief::damageRoll() {
	return Random::NormalIntRange(1, 10);
}

// Java: return super.attackDelay()*0.5f; (:88)
float Thief::attackDelay() {
	return Mob::attackDelay() * 0.5f;
}

// Java: @Override public float lootChance() (:91-96)
//   // each drop makes future drops 1/3 as likely
//   // so loot chance looks like: 1/33, 1/100, 1/300, 1/900, etc.
//   return super.lootChance()
//       * (float)Math.pow(1/3f, Dungeon.LimitedDrops.THEIF_MISC.count);
// 1/3f is float division (0.33333334f) widened to double for Math.pow; the
// result is cast back to float. Reproduced exactly.
float Thief::lootChance() {
	return Mob::lootChance() *
	       static_cast<float>(std::pow(
	           static_cast<double>(1.0f / 3.0f),
	           static_cast<double>(Dungeon::LimitedDrops::THEIF_MISC.count)));
}

// Java: @Override public void rollToDropLoot() (:98-107)
//   if (item != null) {
//       Dungeon.level.drop( item, pos ).sprite.drop();
//       // updates position
//       if (item instanceof Honeypot.ShatteredPot)
//           ((Honeypot.ShatteredPot)item).dropPot( this, pos );
//       item = null;
//   }
//   super.rollToDropLoot();
void Thief::rollToDropLoot() {
	if (item != nullptr) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Thief::rollToDropLoot(): Dungeon.level is null "
				"(Thief.java:100)");
		}
		const spd::Ref<items::Heap> heap =
			Dungeon::level->drop(item, pos);
		if (heap->sprite != nullptr) {
			heap->sprite->drop();
		}
		// updates position
		if (item->isInstanceOf(kShatteredPot)) {
			static_cast<items::Honeypot::ShatteredPot*>(item.get())
				->dropPot(this, pos);
		}
		item = nullptr;
	}
	Mob::rollToDropLoot();
}

// Java: @Override public Item createLoot() (:109-113)
//   Dungeon.LimitedDrops.THEIF_MISC.count++;
//   return super.createLoot();
spd::Ref<items::Item> Thief::createLoot() {
	Dungeon::LimitedDrops::THEIF_MISC.count++;
	return Mob::createLoot();
}

// Java: return 12; (:117)
int32_t Thief::attackSkill(Char* target) {
	(void)target;
	return 12;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 3); (:122)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right. super.drRoll() is
// Char's (Mob does not override it).
int32_t Thief::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 3);
}

// Java: @Override public int attackProc(Char enemy, int damage) (:125-135)
//   damage = super.attackProc( enemy, damage );
//   if (alignment == Alignment.ENEMY && item == null
//           && enemy instanceof Hero && steal( (Hero)enemy )) {
//       state = FLEEING;
//   }
//   return damage;
int32_t Thief::attackProc(Char* enemy, int32_t damage) {
	damage = Char::attackProc(enemy, damage);

	// -fno-rtti: `enemy instanceof Hero` is asHero() != null, kept in Java's
	// short-circuit position (a null enemy is not a Hero).
	if (alignment == Alignment::ENEMY && item == nullptr && enemy != nullptr) {
		hero::Hero* const hero = enemy->asHero();
		if (hero != nullptr && steal(*hero)) {
			state = FLEEING;
		}
	}

	return damage;
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:137-144)
//   if (state == FLEEING) {
//       Dungeon.level.drop( new Gold(), pos ).sprite.drop();
//   }
//   return super.defenseProc(enemy, damage);
int32_t Thief::defenseProc(Char* enemy, int32_t damage) {
	if (state == FLEEING) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Thief::defenseProc(): Dungeon.level is null "
				"(Thief.java:140)");
		}
		const spd::Ref<items::Heap> heap =
			Dungeon::level->drop(spd::makeRef<items::Gold>(), pos);
		if (heap->sprite != nullptr) {
			heap->sprite->drop();
		}
	}
	return Mob::defenseProc(enemy, damage);
}

// Java: protected boolean steal( Hero hero ) (:146-169)
//   Item toSteal = hero.belongings.randomUnequipped();
//   if (toSteal != null && !toSteal.unique && toSteal.level() < 1) {
//       GLog.w( Messages.get(Thief.class, "stole", toSteal.name()) );
//       if (!toSteal.stackable)
//           Dungeon.quickslot.convertToPlaceholder(toSteal);
//       Item.updateQuickslot();
//       item = toSteal.detach( hero.belongings.backpack );
//       if (item instanceof Honeypot){
//           item = ((Honeypot)item).shatter(this, this.pos);
//       } else if (item instanceof Honeypot.ShatteredPot) {
//           ((Honeypot.ShatteredPot)item).pickupPot(this);
//       }
//       return true;
//   } else {
//       return false;
//   }
bool Thief::steal(actors::hero::Hero& hero) {
	const spd::Ref<items::Item> toSteal =
		hero.belongings.randomUnequipped();
	if (toSteal != nullptr && !toSteal->unique && toSteal->level() < 1) {
		utils::GLog::w(messages::Messages::get(messageClass(), "stole",
		                                     toSteal->name()));
		if (!toSteal->stackable) {
			Dungeon::quickslot.convertToPlaceholder(toSteal);
		}
		items::Item::updateQuickslot();
		item = toSteal->detach(&hero.belongings.backpack);
		// Java: `item instanceof ...` is false for null.
		if (item != nullptr && item->isInstanceOf(kHoneypot)) {
			item = static_cast<items::Honeypot*>(item.get())
			           ->shatter(this, pos);
		} else if (item != nullptr && item->isInstanceOf(kShatteredPot)) {
			static_cast<items::Honeypot::ShatteredPot*>(item.get())
				->pickupPot(this);
		}
		return true;
	} else {
		return false;
	}
}

// Java: @Override public String description() (:171-180)
//   String desc = super.description();
//   if (item != null) {
//       desc += Messages.get(this, "carries", item.name() );
//   }
//   return desc;
spd::String Thief::description() {
	spd::String desc = Mob::description();
	if (item != nullptr) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "carries",
		                               item->name());
	}
	return desc;
}

// Java: private class Wandering extends Mob.Wandering (:182-195)
//   public boolean act(boolean enemyInFOV, boolean justAlerted) {
//       super.act(enemyInFOV, justAlerted);
//       // if an enemy is just noticed and the thief possesses an item,
//       // run, don't fight.
//       if (state == HUNTING && item != null){
//           state = FLEEING;
//       }
//       return true;
//   }
bool Thief::Wandering::act(bool enemyInFOV, bool justAlerted) {
	// Java ignores super's result.
	Mob::Wandering::act(enemyInFOV, justAlerted);

	if (thief_.state == thief_.HUNTING && thief_.item != nullptr) {
		thief_.state = thief_.FLEEING;
	}

	return true;
}

// Java: private class Fleeing extends Mob.Fleeing (:197-229)
//   protected void escaped() {
//       if (item != null
//               && !Dungeon.level.heroFOV[pos]
//               && Dungeon.level.distance(Dungeon.hero.pos, pos) >= 6) {
//           int count = 32;
//           int newPos;
//           do {
//               newPos = Dungeon.level.randomRespawnCell( Thief.this );
//               if (count-- <= 0) break;
//           } while (newPos == -1 || Dungeon.level.heroFOV[newPos]
//                   || Dungeon.level.distance(newPos, pos) < (count/3));
//           if (newPos != -1) {
//               pos = newPos;
//               sprite.place( pos );
//               sprite.visible = Dungeon.level.heroFOV[pos];
//               if (Dungeon.level.heroFOV[pos])
//                   CellEmitter.get(pos).burst(Speck.factory(Speck.WOOL), 6);
//           }
//           if (item != null)
//               GLog.n( Messages.get(Thief.class, "escapes", item.name()));
//           item = null;
//           state = WANDERING;
//       } else {
//           state = WANDERING;
//       }
//   }
// The condition is read in full before refusing, so every false case takes
// Java's else exactly. The true branch needs randomRespawnCell, the sprite,
// CellEmitter/Speck and GLog.
void Thief::Fleeing::escaped() {
	if (thief_.item != nullptr) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Thief::Fleeing::escaped(): Dungeon.level is null");
		}
		levels::Level& level = *Dungeon::level;
		const int pos = thief_.pos;
		if (pos < 0 || static_cast<std::size_t>(pos) >= level.heroFOV.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Thief::Fleeing::escaped(): pos %d outside heroFOV", pos);
		}
		// Java: !Dungeon.level.heroFOV[pos]
		if (!level.heroFOV[static_cast<std::size_t>(pos)]) {
			Char* const hero = Dungeon::heroChar();
			if (hero == nullptr) {
				// Java: Dungeon.hero.pos, an NPE when there is no hero.
				spd::throwJavaException(
					"NullPointerException",
					"Thief::Fleeing::escaped(): Dungeon.hero is null");
			}
			// Java: Dungeon.level.distance(Dungeon.hero.pos, pos) >= 6
			if (level.distance(hero->pos, pos) >= 6) {
				int count = 32;
				int newPos;
				do {
					newPos = level.randomRespawnCell(&thief_);
					if (count-- <= 0) break;
				} while (newPos == -1 ||
				         level.heroFOV[static_cast<std::size_t>(newPos)] ||
				         level.distance(newPos, pos) < (count / 3));
				if (newPos != -1) {
					thief_.pos = newPos;
					if (static_cast<Char&>(thief_).sprite != nullptr) {
						static_cast<Char&>(thief_).sprite->place(newPos);
						static_cast<Char&>(thief_).sprite->visible =
							level.heroFOV[static_cast<std::size_t>(newPos)];
						if (level.heroFOV[static_cast<std::size_t>(
							    newPos)]) {
							if (watabou::noosa::particles::Emitter*
							        const emitter =
							            effects::CellEmitter::get(
							                newPos)) {
								emitter->burst(
									effects::Speck::factory(
										effects::Speck::WOOL),
									6);
							}
						}
					}
				}
				if (thief_.item != nullptr) {
					utils::GLog::n(messages::Messages::get(
						thief_.messageClass(), "escapes",
						thief_.item->name()));
				}
				thief_.item = nullptr;
			}
		}
	}
	thief_.state = thief_.WANDERING;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
