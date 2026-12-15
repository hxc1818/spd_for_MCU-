// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. AuraOfProtection (SPN v4.0.3), implementation.
// AuraOfProtection.h owns the port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/AuraOfProtection.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"AuraOfProtection";
const char* const kAuraBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"AuraOfProtection$AuraBuff";

// Java: HeroIcon.AURA_OF_PROTECTION (:44). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_AURA_OF_PROTECTION = 56;

// Java: BuffIndicator.PROT_AURA (:91). BuffIndicator's UI layer is unported,
// but the id is Java's verbatim.
constexpr int32_t BUFF_INDICATOR_PROT_AURA = 80;

AuraOfProtection& auraOfProtectionInstance() {
	static AuraOfProtection instance;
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
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

}  // namespace

AuraOfProtection& AuraOfProtection::INSTANCE = auraOfProtectionInstance();

// ---------------------------------------------------------------------------
// AuraOfProtection$AuraBuff (:79-111).
// ---------------------------------------------------------------------------

// Java's instance initializer (:85-87).
AuraOfProtection::AuraBuff::AuraBuff() {
	type = buffType::POSITIVE;
}

// Java (:89-92).
int32_t AuraOfProtection::AuraBuff::icon() {
	return BUFF_INDICATOR_PROT_AURA;
}

// Java (:106-109).
float AuraOfProtection::AuraBuff::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* AuraOfProtection::AuraBuff::javaClassName() const {
	return kAuraBuffName;
}

bool AuraOfProtection::AuraBuff::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kAuraBuffName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* AuraOfProtection::AuraBuff::messageClass()
	const {
	static const messages::MessageClass kChain{
		kAuraBuffName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:38-113).
// ---------------------------------------------------------------------------

// Java (:42-45).
int32_t AuraOfProtection::icon() {
	return HERO_ICON_AURA_OF_PROTECTION;
}

// Java (:47-52).
spd::String AuraOfProtection::desc() {
	Hero& hero = requireHero("AuraOfProtection::desc");
	const int32_t points = hero.pointsInTalent(Talent::AURA_OF_PROTECTION);
	const int32_t dmgReduction = 10 + 10 * points;
	const int32_t glyphPow = 25 + 25 * points;
	return messages::Messages::get(messageClass(), "desc", dmgReduction,
	                               glyphPow) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:54-57).
float AuraOfProtection::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:59-62).
bool AuraOfProtection::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) &&
	       hero.hasTalent(Talent::AURA_OF_PROTECTION);
}

// Java (:64-77).
void AuraOfProtection::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	buffs::Buff::affect<AuraBuff>(charRef(hero, "AuraOfProtection::onCast"),
	                              kAuraBuffName, AuraBuff::DURATION);

	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio only.

	hero.spend(1.0f);
	hero.busy();
	// hero.sprite.operate(hero.pos) -- the sprite layer.

	onSpellCast(tome, hero);
}

const messages::MessageClass* AuraOfProtection::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredAuraBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"AuraOfProtection$AuraBuff",
	AuraOfProtection::AuraBuff);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
