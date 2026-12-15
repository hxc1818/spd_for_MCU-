// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. LifeLinkSpell (SPN v4.0.3), implementation. LifeLinkSpell.h owns the
// port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/LifeLinkSpell.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LifeLink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLink =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";

// Java: HeroIcon.LIFE_LINK (:48). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_LIFE_LINK = 65;
// Java: BuffIndicator.HOLY_ARMOR (:112). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_HOLY_ARMOR = 74;

LifeLinkSpell& lifeLinkSpellInstance() {
	static LifeLinkSpell instance;
	return instance;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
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

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly(const char* where) {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, where);
		}
	}
	return nullptr;
}

}  // namespace

LifeLinkSpell& LifeLinkSpell::INSTANCE = lifeLinkSpellInstance();

// ---------------------------------------------------------------------------
// LifeLinkSpell$LifeLinkSpellBuff (:104-120).
// ---------------------------------------------------------------------------

// Java's instance initializer (:106-108).
LifeLinkSpell::LifeLinkSpellBuff::LifeLinkSpellBuff() {
	type = buffType::POSITIVE;
}

// Java (:110-113).
int32_t LifeLinkSpell::LifeLinkSpellBuff::icon() {
	return BUFF_INDICATOR_HOLY_ARMOR;
}

// Java (:115-119).
float LifeLinkSpell::LifeLinkSpellBuff::iconFadePercent() {
	Hero& hero = requireHero("LifeLinkSpell$LifeLinkSpellBuff::iconFadePercent");
	const int32_t duration =
		spd::Math::round(6.67f + 3.33f * static_cast<float>(
		                                   hero.pointsInTalent(Talent::LIFE_LINK)));
	return spd::Math::max(
		0.0f, (static_cast<float>(duration) - visualcooldown()) /
		          static_cast<float>(duration));
}

const char* LifeLinkSpell::LifeLinkSpellBuff::javaClassName() const {
	return kBuffName;
}

bool LifeLinkSpell::LifeLinkSpellBuff::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LifeLinkSpell::LifeLinkSpellBuff::messageClass()
	const {
	static const messages::MessageClass kChain{
		kBuffName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:42-121).
// ---------------------------------------------------------------------------

// Java (:46-49).
int32_t LifeLinkSpell::icon() {
	return HERO_ICON_LIFE_LINK;
}

// Java (:51-54).
spd::String LifeLinkSpell::desc() {
	Hero& hero = requireHero("LifeLinkSpell::desc");
	const int32_t points = hero.pointsInTalent(Talent::LIFE_LINK);
	return messages::Messages::get(messageClass(), "desc", 4 + 2 * points,
	                               30 + 5 * points) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:56-61).
bool LifeLinkSpell::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::LIFE_LINK) &&
	       (poweredAlly("LifeLinkSpell::canCast(PowerOfMany)") != nullptr ||
	        Stasis::getStasisAlly() != nullptr);
}

// Java (:63-66).
float LifeLinkSpell::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:68-102).
void LifeLinkSpell::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	const int32_t duration =
		spd::Math::round(6.67f + 3.33f * static_cast<float>(
		                                   hero.pointsInTalent(Talent::LIFE_LINK)));

	const spd::Ref<Char> powered =
		poweredAlly("LifeLinkSpell::onCast(PowerOfMany)");
	Char* stasisAlly = nullptr;

	if (powered != nullptr) {
		// hero.sprite.zap(ally.pos); Beam.HealthRay -- VFX.
		// Sample.INSTANCE.play(Assets.Sounds.RAY) -- audio only.
		buffs::Buff::prolong<buffs::LifeLink>(
			charRef(hero, "LifeLinkSpell::onCast"), kLifeLink,
			static_cast<float>(duration))
			->object = powered->id();
	} else {
		stasisAlly = Stasis::getStasisAlly();
		// hero.sprite.operate(hero.pos); Beam.HealthRay -- VFX.
		// Sample.INSTANCE.play(Assets.Sounds.RAY) -- audio only.
		if (stasisAlly == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"LifeLinkSpell::onCast: no powered ally and no stasis ally "
				"(Java NPE'd at Buff.prolong(ally, ...), LifeLinkSpell.java:90)");
		}
	}

	Char& ally = powered != nullptr ? *powered : *stasisAlly;
	buffs::Buff::prolong<buffs::LifeLink>(charRef(ally, "LifeLinkSpell::onCast"),
	                                     kLifeLink,
	                                     static_cast<float>(duration))
		->object = hero.id();
	buffs::Buff::prolong<LifeLinkSpellBuff>(
		charRef(ally, "LifeLinkSpell::onCast"), kBuffName,
		static_cast<float>(duration));

	// Java (:93-96): the Stasis ally's two timers start now.
	if (stasisAlly != nullptr && &ally == stasisAlly) {
		std::static_pointer_cast<buffs::LifeLink>(ally.buff(kLifeLink))
			->clearTime();
		std::static_pointer_cast<LifeLinkSpellBuff>(ally.buff(kBuffName))
			->clearTime();
	}

	hero.spendAndNext(Actor::TICK);

	onSpellCast(tome, hero);
}

const messages::MessageClass* LifeLinkSpell::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredLifeLinkSpellBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff",
	LifeLinkSpell::LifeLinkSpellBuff);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
