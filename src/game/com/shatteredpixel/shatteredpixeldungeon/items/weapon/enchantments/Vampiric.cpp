// SPD-MCU -- port of ...items.weapon.enchantments.Vampiric, implementation.
// Vampiric.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GoldenMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Vampiric";
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";

// Static-archive linkage anchors (GrippingTrap.cpp's kLinkCripple pattern):
// the Mimic family is referenced by dotted name only here, so each registry
// entry would be dropped with its object file.
spd::Ref<actors::mobs::Mimic> (*volatile const kLinkMimic)() = []() {
	return spd::makeRef<actors::mobs::Mimic>();
};
spd::Ref<actors::mobs::GoldenMimic> (*volatile const kLinkGoldenMimic)() =
	[]() { return spd::makeRef<actors::mobs::GoldenMimic>(); };
spd::Ref<actors::mobs::CrystalMimic> (*volatile const kLinkCrystalMimic)() =
	[]() { return spd::makeRef<actors::mobs::CrystalMimic>(); };

// Java: `defender instanceof Mimic`. Mimic, GoldenMimic and CrystalMimic are
// the ported Mimic subclasses (EbonyMimic is not ported); Char has no
// isInstanceOf seam, so the binary class names are compared, exactly like
// WandOfTransfusion::isMimic.
bool isMimic(actors::Char& ch) {
	const char* const name = ch.javaClassName();
	return std::strcmp(name, kMimic) == 0 ||
	       std::strcmp(name, kGoldenMimic) == 0 ||
	       std::strcmp(name, kCrystalMimic) == 0;
}

}  // namespace

// Java (:39-64).
int Vampiric::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	(void)weapon;  // no level scaling: the chance is missing-HP based

	// chance to heal scales from 5%-30% based on missing HP (:42-44)
	const float missingPercent =
		static_cast<float>(attacker.HT - attacker.HP) /
		static_cast<float>(attacker.HT);
	float healChance = 0.05f + 0.25f * missingPercent;

	healChance *= procChanceMultiplier(attacker);

	if (Random::Float() < healChance &&
	    attacker.alignment != defender.alignment &&
	    (defender.alignment != actors::Char::Alignment::NEUTRAL ||
	     isMimic(defender))) {
		const float powerMulti = spd::Math::max(1.0f, healChance);

		// heals for 50% of damage dealt (:53-55)
		int healAmt = spd::Math::round(damage * 0.5f * powerMulti);
		healAmt = spd::Math::min(healAmt, attacker.HT - attacker.HP);

		if (healAmt > 0 && attacker.isAlive()) {
			attacker.HP += healAmt;
			if (attacker.sprite != nullptr) {
				attacker.sprite->showStatusWithIcon(
					actors::sprites::CharSprite::POSITIVE,
					std::to_string(healAmt).c_str(),
					effects::FloatingText::HEALING);
			}
		}

		// Linker anchors, not calls: see kLinkMimic.
		(void)kLinkMimic;
		(void)kLinkGoldenMimic;
		(void)kLinkCrystalMimic;
	}

	return damage;
}

// Java (:46).
float Vampiric::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

const char* Vampiric::javaClassName() const {
	return kName;
}

bool Vampiric::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Vampiric::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Vampiric",
	Vampiric);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
