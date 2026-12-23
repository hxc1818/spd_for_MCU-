// SPD-MCU -- port of ...actors.mobs.TormentedSpirit. See TormentedSpirit.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/TormentedSpirit.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShaftParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit";

// Dungeon.level for a direct dereference: Java NPEs, the port refuses loudly.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit",
	TormentedSpirit);

}  // namespace

// Java's instance initializer (:40-42).
TormentedSpirit::TormentedSpirit() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites."
		"TormentedSpiritSprite";
}

const char* TormentedSpirit::javaClassName() const {
	return kName;
}

// Java: @Override public int damageRoll() (:45-48)
//   Random.NormalIntRange( 1 + Math.round(1.5f*level)/2,
//                          2 + Math.round(1.5f*level) );
int32_t TormentedSpirit::damageRoll() {
	const int32_t scaled = Math::round(1.5f * static_cast<float>(level));
	return Random::NormalIntRange(1 + scaled / 2, 2 + scaled);
}

// Java: @Override public int attackSkill( Char target ) (:51-54)
int32_t TormentedSpirit::attackSkill(Char* target) {
	(void)target;
	return 10 + Math::round(1.5f * static_cast<float>(level));
}

// Java: public void cleanse() (:56-84)
void TormentedSpirit::cleanse() {
	// Java (:57-58):
	//   Sample.INSTANCE.play( Assets.Sounds.GHOST );
	//   yell(Messages.get(this, "thank_you"));
	// Audio and the game log have no headless sink; commented out exactly
	// like Goo.cpp's yell lines.

	// 50/50 between weapon or armor, always uncursed & enchanted, 50% chance
	// to be +1 if level 0
	spd::Ref<items::Item> prize;
	if (Random::Int(2) == 0) {
		prize = items::Generator::randomWeapon(true);
		if (prize == nullptr) {
			// Java NPEs at the cast; refuse instead.
			spd::throwJavaException(
				"NullPointerException",
				"TormentedSpirit::cleanse(): Generator returned null "
				"(TormentedSpirit.java:63)");
		}
		// Java: ((Weapon)prize).enchant(); -- the blind cast is Java's own;
		// Generator guarantees the family.
		static_cast<items::weapon::Weapon*>(prize.get())->enchant();
	} else {
		prize = items::Generator::randomArmor();
		if (prize == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TormentedSpirit::cleanse(): Generator returned null "
				"(TormentedSpirit.java:66)");
		}
		static_cast<items::armor::Armor*>(prize.get())->inscribe();
	}
	prize->cursed = false;
	prize->cursedKnown = true;

	if (prize->level() == 0 && Random::Int(2) == 0) {
		prize->upgrade();
	}

	levels::Level& mapLevel = levelOrThrow("TormentedSpirit::cleanse()");
	const spd::Ref<items::Heap> heap = mapLevel.drop(prize, pos);
	if (heap == nullptr) {
		// Java would NPE at heap.sprite; refuse instead.
		spd::throwJavaException(
			"NullPointerException",
			"TormentedSpirit::cleanse(): Level::drop returned null "
			"(TormentedSpirit.java:76)");
	}
	if (heap->sprite != nullptr) {
		// Java: .sprite.drop()
		heap->sprite->drop();
	}

	destroy();

	if (static_cast<Char&>(*this).sprite != nullptr) {
		// Java: sprite.die(); sprite.tint(1,1,1,1);
		//       sprite.emitter().start( ShaftParticle.FACTORY, 0.3f, 4 );
		//       sprite.emitter().start( Speck.factory( Speck.LIGHT ),
		//                               0.2f, 3 );
		sprites::CharSprite* const selfSprite =
			static_cast<Char&>(*this).sprite;
		selfSprite->die();
		selfSprite->tint(1, 1, 1, 1);
		selfSprite->emitter()->start(
			effects::particles::ShaftParticle::FACTORY, 0.3f, 4);
		selfSprite->emitter()->start(
			effects::Speck::factory(effects::Speck::LIGHT), 0.2f, 3);
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
