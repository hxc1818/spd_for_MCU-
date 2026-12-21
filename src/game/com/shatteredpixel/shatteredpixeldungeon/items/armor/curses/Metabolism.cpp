// SPD-MCU -- port of ...items.armor.curses.Metabolism. See Metabolism.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Metabolism.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace curses {

using Random = spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Metabolism";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:40-65).
int Metabolism::proc(Armor& armor, actors::Char& attacker,
                     actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;

	// Java: float procChance = 1/6f * procChanceMultiplier(defender);
	const float procChance = (1.0f / 6.0f) *
	                         support::procChanceMultiplier(defender);
	// Java: defender instanceof Hero -- Hero has no subclasses, so the
	// asHero() seam is the exact test.
	if (Random::Float() < procChance && defender.asHero() != nullptr) {
		// Java: int healing = Math.min((int)Hunger.STARVING/100,
		//                              defender.HT - defender.HP);
		const int healing = spd::Math::min(
			static_cast<int>(actors::buffs::Hunger::STARVING) / 100,
			defender.HT - defender.HP);

		if (healing > 0) {
			// Java: Hunger hunger = Buff.affect(defender, Hunger.class);
			const spd::Ref<actors::buffs::Hunger> hunger =
				actors::buffs::Buff::affect<actors::buffs::Hunger>(
					support::refOf(defender, "Metabolism::proc"), kHunger);

			if (!hunger->isStarving()) {
				// Java: hunger.affectHunger( healing * -10 );
				hunger->affectHunger(static_cast<float>(healing) * -10.0f);

				// Java: defender.HP += healing;
				defender.HP += healing;
				// Java: defender.sprite.showStatusWithIcon( CharSprite.POSITIVE,
				//     Integer.toString( healing ), FloatingText.HEALING );
				if (defender.sprite != nullptr) {
					defender.sprite->showStatusWithIcon(
						actors::sprites::CharSprite::POSITIVE,
						spd::String(std::to_string(healing).c_str()),
						effects::FloatingText::HEALING);
				}
			}
		}
	}

	return damage;
}

// Java: @Override public boolean curse() (:72-75).
bool Metabolism::curse() {
	return true;
}

const char* Metabolism::javaClassName() const {
	return kName;
}

const messages::MessageClass* Metabolism::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* Metabolism::messageClass() const {
	return staticMessageClass();
}

bool Metabolism::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Metabolism",
	Metabolism);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
