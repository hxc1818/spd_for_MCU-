// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone
// (SPN v4.0.3), implementation. Stone.h owns the port's scope and its guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Stone.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bless.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ChampionEnemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Daze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone";

const char* const kBless =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bless";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";
const char* const kDaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Daze";
const char* const kChampionEnemy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";

// Bless/Hex/Daze are only ever named by string here (their presence is all
// the factor needs), so without these never-called thunks a static library
// could drop their TUs and their SPD_REGISTER_CLASS initializers. The
// (void) reads in proc() keep the thunks. Burning.cpp's kLinkFire pattern.
spd::Ref<actors::buffs::Bless> (*volatile const kLinkBless)() = []() {
	return spd::makeRef<actors::buffs::Bless>();
};
spd::Ref<actors::buffs::Hex> (*volatile const kLinkHex)() = []() {
	return spd::makeRef<actors::buffs::Hex>();
};
spd::Ref<actors::buffs::Daze> (*volatile const kLinkDaze)() = []() {
	return spd::makeRef<actors::buffs::Daze>();
};

}  // namespace

// Java: private static boolean testing = false; (:103)
bool Stone::testing = false;

// Java (:44-101).
int Stone::proc(Armor& armor, actors::Char& attacker,
                actors::Char& defender, int damage) {
	(void)armor;
	(void)kLinkBless;
	(void)kLinkHex;
	(void)kLinkDaze;

	testing = true;
	float accuracy = static_cast<float>(attacker.attackSkill(&defender));
	float evasion = static_cast<float>(defender.defenseSkill(&attacker));
	testing = false;

	// FIXME this is duplicated here because these apply in hit(), not in
	// attack/defenseskill. The true solution is probably to refactor
	// accuracy/evasion code a little bit.
	if (attacker.buff(kBless) != nullptr) accuracy *= 1.25f;
	if (attacker.buff(kHex) != nullptr) accuracy *= 0.8f;
	if (attacker.buff(kDaze) != nullptr) accuracy *= 0.5f;
	// Java: for (ChampionEnemy buff : attacker.buffs(ChampionEnemy.class))
	//           accuracy *= buff.evasionAndAccuracyFactor();
	for (const spd::Ref<actors::buffs::Buff>& buff :
	     attacker.buffs(kChampionEnemy)) {
		accuracy *= static_cast<actors::buffs::ChampionEnemy&>(*buff)
		                .evasionAndAccuracyFactor();
	}
	// Java: accuracy *= AscensionChallenge.statModifier(attacker);
	accuracy *= actors::buffs::AscensionChallenge::statModifier(attacker);
	// Java dereferences Dungeon.hero unconditionally here.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Stone::proc: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.heroClass, Stone.java:66)");
	}
	if (Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::BLESS) &&
	    attacker.alignment == actors::Char::Alignment::ALLY) {
		// + 3%/5%
		accuracy *= 1.01f +
		            0.02f * static_cast<float>(Dungeon::hero->pointsInTalent(
		                        actors::hero::Talent::BLESS));
	}

	// end of copy-pasta (the defender half repeats it)

	if (defender.buff(kBless) != nullptr) evasion *= 1.25f;
	if (defender.buff(kHex) != nullptr) evasion *= 0.8f;
	if (defender.buff(kDaze) != nullptr) evasion *= 0.5f;
	if (!defender.buffs(kChampionEnemy).isEmpty()) {
		for (const spd::Ref<actors::buffs::Buff>& buff :
		     defender.buffs(kChampionEnemy)) {
			evasion *= static_cast<actors::buffs::ChampionEnemy&>(*buff)
			               .evasionAndAccuracyFactor();
		}
	}
	// Java: evasion *= AscensionChallenge.statModifier(defender);
	evasion *= actors::buffs::AscensionChallenge::statModifier(defender);
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Stone::proc: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.heroClass, Stone.java:79)");
	}
	if (Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::BLESS) &&
	    defender.alignment == actors::Char::Alignment::ALLY) {
		evasion *= 1.01f +
		           0.02f * static_cast<float>(Dungeon::hero->pointsInTalent(
		                       actors::hero::Talent::BLESS));
	}
	// Java: evasion *= FerretTuft.evasionMultiplier(); -- no trinket system
	// is ported, so no FerretTuft can be equipped: the factor is exactly 1.

	evasion *= genericProcChanceMultiplier(defender);

	float hitChance;
	if (evasion >= accuracy) {
		hitChance = (accuracy / evasion) / 2.0f;
	} else {
		hitChance = 1.0f - (evasion / accuracy) / 2.0f;
	}

	// 75% of dodge chance is applied as damage reduction.
	// Clamp in case accuracy or evasion were negative.
	hitChance = watabou::utils::GameMath::gate(
		0.25f, (1.0f + 3.0f * hitChance) / 4.0f, 1.0f);

	// Java: damage = (int)Math.ceil(damage * hitChance); -- int*float is a
	// float product, Math.ceil widens it to double, the cast truncates.
	const float product = static_cast<float>(damage) * hitChance;
	damage = spd::Math::toInt(
		spd::Math::ceil(static_cast<double>(product)));

	return damage;
}

// Java (:106-108).
bool Stone::testingEvasion() {
	return testing;
}

const char* Stone::javaClassName() const {
	return kName;
}

bool Stone::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* Stone::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone",
	Stone);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
