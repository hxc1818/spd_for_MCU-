// SPD-MCU -- port of ...items.armor.curses.Overgrowth. See Overgrowth.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Overgrowth.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/generated_plants.generated.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Overgrowth";

// Linker anchor, not a call: Generator::randomUsingDefaults(SEED) reaches the
// plant seeds through the registry (dotted strings), so the generated plant
// translation unit (and its SPD_REGISTER_CLASS initialisers) must be kept in
// the link. Any one class from that unit anchors all of them.
spd::Ref<plants::BlandfruitBush::Seed> (*volatile const kLinkPlantSeed)() =
	[]() { return spd::makeRef<plants::BlandfruitBush::Seed>(); };

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:39-62).
int Overgrowth::proc(Armor& armor, actors::Char& attacker,
                     actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;

	// Java: float procChance = 1/20f * procChanceMultiplier(defender);
	const float procChance = (1.0f / 20.0f) *
	                         support::procChanceMultiplier(defender);
	if (Random::Float() < procChance) {
		// Java: Plant p = ((Plant.Seed) Generator.randomUsingDefaults(
		//           Generator.Category.SEED)).couch(defender.pos, null);
		const spd::Ref<items::Item> seed =
			items::Generator::randomUsingDefaults(
				items::Generator::Category::SEED);
		if (seed == nullptr || !seed->isInstanceOf(
		                            "com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed")) {
			// Java's cast would throw ClassCastException (or NPE on null).
			spd::throwJavaException(
				"ClassCastException",
				"Overgrowth::proc: Generator did not return a Plant$Seed");
		}
		const spd::Ref<plants::Plant> p =
			static_cast<plants::Plant::Seed&>(*seed).couch(defender.pos,
			                                              nullptr);

		// Java: if (defender instanceof Hero &&
		//           ((Hero) defender).subClass == HeroSubClass.WARDEN){
		//           ... subClass = NONE; p.activate(defender);
		//           ... subClass = WARDEN; }
		//       else p.activate(defender);
		// momentatily revoke warden benefits, otherwise this curse would be
		// incredibly powerful (Java's comment).
		actors::hero::Hero* const hero = defender.asHero();
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			hero->subClass = actors::hero::HeroSubClass::NONE;
			p->activate(&defender);
			hero->subClass = actors::hero::HeroSubClass::WARDEN;
		} else {
			p->activate(&defender);
		}

		// Java: CellEmitter.get(defender.pos).burst(LeafParticle..., 10);
		// CellEmitter/LeafParticle are unported rendering.
	}

	// Linker anchor, not a call: see kLinkPlantSeed.
	(void)kLinkPlantSeed;

	return damage;
}

// Java: @Override public boolean curse() (:69-72).
bool Overgrowth::curse() {
	return true;
}

const char* Overgrowth::javaClassName() const {
	return kName;
}

const messages::MessageClass* Overgrowth::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* Overgrowth::messageClass() const {
	return staticMessageClass();
}

bool Overgrowth::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Overgrowth",
	Overgrowth);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
