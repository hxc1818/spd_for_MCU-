// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. DivineSense (SPN v4.0.3), implementation. DivineSense.h owns the
// port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineSense.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.DivineSense";
const char* const kTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"DivineSense$DivineSenseTracker";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";

// Java: HeroIcon.DIVINE_SENSE (:46). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_DIVINE_SENSE = 47;
// Java: BuffIndicator.HOLY_SIGHT (:93). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_HOLY_SIGHT = 77;

DivineSense& divineSenseInstance() {
	static DivineSense instance;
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

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199). PowerOfMany
// is unported, but its whole body is this scan for its PowerBuff, which is a
// Buff and can be queried by name.
spd::Ref<Char> poweredAlly() {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, "DivineSense::onCast(PowerOfMany)");
		}
	}
	return nullptr;
}

}  // namespace

DivineSense& DivineSense::INSTANCE = divineSenseInstance();

// ---------------------------------------------------------------------------
// DivineSense$DivineSenseTracker (:83-107).
// ---------------------------------------------------------------------------

// Java's instance initializer (:87-89).
DivineSense::DivineSenseTracker::DivineSenseTracker() {
	type = buffType::POSITIVE;
}

// Java (:91-94).
int32_t DivineSense::DivineSenseTracker::icon() {
	return BUFF_INDICATOR_HOLY_SIGHT;
}

// Java (:96-99).
float DivineSense::DivineSenseTracker::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:101-106).
void DivineSense::DivineSenseTracker::detach() {
	buffs::Buff::detach();
	Dungeon::observe();
	// GameScene.updateFog() -- rendering only, not ported.
}

const char* DivineSense::DivineSenseTracker::javaClassName() const {
	return kTrackerName;
}

bool DivineSense::DivineSenseTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTrackerName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DivineSense::DivineSenseTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kTrackerName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:40-109).
// ---------------------------------------------------------------------------

// Java (:44-47).
int32_t DivineSense::icon() {
	return HERO_ICON_DIVINE_SENSE;
}

// Java (:49-52).
float DivineSense::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:54-57).
bool DivineSense::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) &&
	       hero.hasTalent(Talent::DIVINE_SENSE);
}

// Java (:59-77).
void DivineSense::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	buffs::Buff::prolong<DivineSenseTracker>(
		charRef(hero, "DivineSense::onCast"), kTrackerName,
		DivineSenseTracker::DURATION);
	Dungeon::observe();

	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio only.

	// SpellSprite.show(hero, SpellSprite.VISION) -- VFX only.
	// hero.sprite.operate(hero.pos) -- the sprite layer.
	hero.next();

	const spd::Ref<Char> ally = poweredAlly();
	if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr) {
		buffs::Buff::prolong<DivineSenseTracker>(ally, kTrackerName,
		                                        DivineSenseTracker::DURATION);
		// SpellSprite.show(ally, SpellSprite.VISION) -- VFX only.
	}

	onSpellCast(tome, hero);
}

// Java (:79-81).
spd::String DivineSense::desc() {
	Hero& hero = requireHero("DivineSense::desc");
	return messages::Messages::get(
		       messageClass(), "desc",
		       4 + 4 * hero.pointsInTalent(Talent::DIVINE_SENSE)) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* DivineSense::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"DivineSense$DivineSenseTracker",
	DivineSense::DivineSenseTracker);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
