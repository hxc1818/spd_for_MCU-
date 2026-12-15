// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Judgement (SPN v4.0.3), implementation. Judgement.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Judgement.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

namespace wu = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Judgement";
const char* const kAscendBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";

// Java: HeroIcon.JUDGEMENT (:47). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_JUDGEMENT = 59;

Judgement& judgementInstance() {
	static Judgement instance;
	return instance;
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

// Java: Hero.heroDamageIntRange(min, max) (Hero.java:713-719). The
// ThirteenLeafClover branch is unported, but alterHeroDamageChance() is 0
// without the trinket, so the Random.Float() draw is kept and the branch is
// unreachable in this build.
int32_t heroDamageIntRange(int32_t min, int32_t max) {
	const float roll = wu::Random::Float();
	if (roll < 0.0f) {
		unportedMethod("Judgement::onCast(damage)", "ThirteenLeafClover");
	}
	return wu::Random::NormalIntRange(min, max);
}

}  // namespace

Judgement& Judgement::INSTANCE = judgementInstance();

// Java (:45-48).
int32_t Judgement::icon() {
	return HERO_ICON_JUDGEMENT;
}

// Java (:50-53).
float Judgement::chargeUse(Hero& hero) {
	(void)hero;
	return 3.0f;
}

// Java (:55-60).
bool Judgement::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::JUDGEMENT) &&
	       hero.buff(kAscendBuff) != nullptr;
}

// Java (:62-92).
void Judgement::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	(void)tome;

	// hero.sprite.attack(hero.pos, callback) is VFX; its callback body is the
	// real effect and runs immediately here.
	// GameScene.flash(0x80FFFFFF) and Sample.INSTANCE.play(Assets.Sounds
	// .BLAST) are visual/audio only.

	int32_t damageBase = 5 + 5 * hero.pointsInTalent(Talent::JUDGEMENT);

	// Java: hero.buff(AscendedForm.AscendBuff.class).spellCasts -- the buff's
	// field is unported (see the header). A missing buff is Java's NPE.
	if (hero.buff(kAscendBuff) == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Judgement::onCast: hero has no AscendedForm$AscendBuff (Java "
			"NPE'd at Judgement.java:72)");
	}
	unportedMethod("Judgement::onCast", "AscendedForm$AscendBuff.spellCasts");

	// The untouched remainder of the callback once spellCasts is ported:
	//   damageBase += Math.round(damageBase * spellCasts / 3f);
	//   for (Char ch : Actor.chars())
	//       if (ch.alignment != hero.alignment && Dungeon.level.heroFOV[ch.pos]) {
	//           ch.damage(heroDamageIntRange(damageBase, 2*damageBase), this);
	//           if (hero.subClass == PRIEST)
	//               Buff.affect(ch, GuidingLight.Illuminated.class);
	//       }
	//   hero.spendAndNext(1f); onSpellCast(tome, hero); spellCasts = 0;
	(void)damageBase;
	(void)heroDamageIntRange;

	// Java (:90): hero.busy();
	hero.busy();
}

// Java (:94-103).
spd::String Judgement::desc() {
	Hero& hero = requireHero("Judgement::desc");
	const int32_t baseDmg = 5 + 5 * hero.pointsInTalent(Talent::JUDGEMENT);
	int32_t totalBaseDmg = baseDmg;
	if (hero.buff(kAscendBuff) != nullptr) {
		unportedMethod("Judgement::desc", "AscendedForm$AscendBuff.spellCasts");
	}
	return messages::Messages::get(messageClass(), "desc", baseDmg,
	                               2 * baseDmg, totalBaseDmg,
	                               2 * totalBaseDmg) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* Judgement::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
