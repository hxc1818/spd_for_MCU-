// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Judgement (SPN v4.0.3), implementation. Judgement.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Judgement.h"

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/AscendedForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Judgement";
const char* const kAscendBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";

// Java: HeroIcon.JUDGEMENT (:47). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_JUDGEMENT = 59;

Judgement& judgementInstance() {
	static Judgement instance;
	return instance;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

spd::Ref<Char> charRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Java: hero.buff(AscendedForm.AscendBuff.class) -- null is Java's NPE at the
// call site, so every reader checks first.
spd::Ref<abilities::cleric::AscendBuff> ascendBuffOf(
	Hero& hero) {
	if (hero.buff(kAscendBuff) == nullptr) {
		return nullptr;
	}
	return std::static_pointer_cast<
		abilities::cleric::AscendBuff>(hero.buff(kAscendBuff));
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
	// Java: hero.sprite.attack(hero.pos, callback) queues the animation and
	// then hero.busy() runs; the callback body is the real effect and runs
	// inline here, in that same order. GameScene.flash(0x80FFFFFF) and
	// Sample.INSTANCE.play(Assets.Sounds.BLAST) are visual/audio only.
	hero.busy();

	int32_t damageBase = 5 + 5 * hero.pointsInTalent(Talent::JUDGEMENT);

	// Java: hero.buff(AscendedForm.AscendBuff.class).spellCasts -- a missing
	// buff is Java's NPE.
	const spd::Ref<abilities::cleric::AscendBuff> ascendBuff =
		ascendBuffOf(hero);
	if (ascendBuff == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Judgement::onCast: hero has no AscendedForm$AscendBuff (Java "
			"NPE'd at Judgement.java:72)");
	}
	damageBase += Math::round(static_cast<float>(damageBase) *
	                          static_cast<float>(ascendBuff->spellCasts) /
	                          3.0f);

	levels::Level& level = requireLevel("Judgement::onCast");
	for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
		Char* const ch = actorRef->asChar();
		if (ch != nullptr && ch->alignment != hero.alignment &&
		    boolAt(level.heroFOV, ch->pos, "Judgement::onCast(heroFOV)")) {
			ch->damage(Hero::heroDamageIntRange(damageBase, 2 * damageBase),
			           Char::DamageSource(kName));
			if (hero.subClass == HeroSubClass::PRIEST) {
				buffs::Buff::affect<GuidingLight::Illuminated>(
					charRef(*ch, "Judgement::onCast(Illuminated)"),
					kIlluminated);
			}
		}
	}

	hero.spendAndNext(1.0f);
	onSpellCast(tome, hero);

	// Java: hero.buff(AscendedForm.AscendBuff.class).spellCasts = 0;
	ascendBuff->spellCasts = 0;
}

// Java (:94-103).
spd::String Judgement::desc() {
	Hero& hero = requireHero("Judgement::desc");
	const int32_t baseDmg = 5 + 5 * hero.pointsInTalent(Talent::JUDGEMENT);
	int32_t totalBaseDmg = baseDmg;
	const spd::Ref<abilities::cleric::AscendBuff> ascendBuff =
		ascendBuffOf(hero);
	if (ascendBuff != nullptr) {
		totalBaseDmg += Math::round(static_cast<float>(baseDmg) *
		                            static_cast<float>(ascendBuff->spellCasts) /
		                            3.0f);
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
