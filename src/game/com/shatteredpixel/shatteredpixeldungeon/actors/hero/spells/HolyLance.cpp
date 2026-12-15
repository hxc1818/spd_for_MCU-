// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HolyLance (SPN v4.0.3), implementation. HolyLance.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyLance.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyLance";
const char* const kVfxName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyLance$HolyLanceVFX";
const char* const kCooldownName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyLance$LanceCooldown";

// Java: HeroIcon.HOLY_LANCE (:58). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_HOLY_LANCE = 51;

HolyLance& holyLanceInstance() {
	static HolyLance instance;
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

int32_t collisionCell(const mechanics::Ballistica& aim, const char* where) {
	if (!aim.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: collisionPos is null (Java unboxed null)", where);
	}
	return *aim.collisionPos;
}

// Java: Hero.heroDamageIntRange(min, max) (Hero.java:713-719). The
// ThirteenLeafClover branch is unported, but alterHeroDamageChance() is 0
// without the trinket, so the Random.Float() draw is kept and the branch is
// unreachable in this build.
int32_t heroDamageIntRange(int32_t min, int32_t max) {
	const float roll = wu::Random::Float();
	if (roll < 0.0f) {
		unportedMethod("HolyLance::onTargetSelected(damage)",
		               "ThirteenLeafClover");
	}
	return wu::Random::NormalIntRange(min, max);
}

}  // namespace

HolyLance& HolyLance::INSTANCE = holyLanceInstance();

// ---------------------------------------------------------------------------
// HolyLance$HolyLanceVFX (:156-175).
// ---------------------------------------------------------------------------

HolyLance::HolyLanceVFX::HolyLanceVFX() {
	// image = ItemSpriteSheet.THROWING_SPIKE -- an asset id, omitted like every
	// other image in the headless port.
}

const char* HolyLance::HolyLanceVFX::javaClassName() const {
	return kVfxName;
}

bool HolyLance::HolyLanceVFX::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kVfxName) == 0 ||
	       items::Item::isInstanceOf(javaClassName);
}

const messages::MessageClass* HolyLance::HolyLanceVFX::messageClass() const {
	static const messages::MessageClass kChain{
		kVfxName, items::Item::staticMessageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// HolyLance$LanceCooldown (:177-190).
// ---------------------------------------------------------------------------

// Java (:179-182).
int32_t HolyLance::LanceCooldown::icon() {
	return ui::BuffIndicator::TIME;
}

// Java (:184-187).
void HolyLance::LanceCooldown::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.67f, 0.67f, 0.0f);
}

// Java (:189).
float HolyLance::LanceCooldown::iconFadePercent() {
	return spd::Math::max(0.0f, visualcooldown() / 30.0f);
}

const char* HolyLance::LanceCooldown::javaClassName() const {
	return kCooldownName;
}

bool HolyLance::LanceCooldown::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kCooldownName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* HolyLance::LanceCooldown::messageClass() const {
	static const messages::MessageClass kChain{
		kCooldownName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:52-191).
// ---------------------------------------------------------------------------

// Java (:56-59).
int32_t HolyLance::icon() {
	return HERO_ICON_HOLY_LANCE;
}

// Java (:61-66).
spd::String HolyLance::desc() {
	Hero& hero = requireHero("HolyLance::desc");
	const int32_t points = hero.pointsInTalent(Talent::HOLY_LANCE);
	const int32_t min = 15 + 15 * points;
	const int32_t max =
		spd::Math::round(27.5f + 27.5f * static_cast<float>(points));
	return messages::Messages::get(messageClass(), "desc", min, max) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:68-73).
bool HolyLance::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::HOLY_LANCE) &&
	       hero.buff(kCooldownName) == nullptr;
}

// Java (:75-78).
float HolyLance::chargeUse(Hero& hero) {
	(void)hero;
	return 3.0f;
}

// Java (:80-83).
int32_t HolyLance::targetingFlags() {
	return mechanics::Ballistica::PROJECTILE;
}

// Java (:85-154).
void HolyLance::onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
                                 std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}

	const mechanics::Ballistica aim(hero.pos, *target, targetingFlags());
	const int32_t aimCell = collisionCell(aim, "HolyLance::onTargetSelected");

	if (Actor::findChar(aimCell) == &hero) {
		// GLog.i(Messages.get(Wand.class, "self_target")) -- the message log.
		return;
	}

	// QuickSlotButton.target(...) -- UI-only.

	// hero.sprite.zap(target) -- the sprite layer.
	hero.busy();

	// Sample.INSTANCE.play(Assets.Sounds.ZAP) -- audio only.

	Char* const enemy = Actor::findChar(aimCell);
	if (enemy != nullptr) {
		// MissileSprite reset(...) is VFX; its callback body runs here.
		Hero& currentHero = requireHero("HolyLance::onTargetSelected");
		const int32_t points =
			currentHero.pointsInTalent(Talent::HOLY_LANCE);
		int32_t min = 15 + 15 * points;
		int32_t max =
			spd::Math::round(27.5f + 27.5f * static_cast<float>(points));
		if (Char::hasProp(enemy, Char::Property::UNDEAD) ||
		    Char::hasProp(enemy, Char::Property::DEMONIC)) {
			min = max;
		}
		enemy->damage(heroDamageIntRange(min, max),
		              Char::DamageSource(kName));
		// Two Sample pitch arguments are RNG draws; the audio is skipped but
		// the draws are kept so the stream stays aligned.
		(void)wu::Random::Float(0.8f, 1.0f);
		(void)wu::Random::Float(0.8f, 1.0f);

		if (enemy->isActive()) {
			buffs::Buff::affect<GuidingLight::Illuminated>(
				charRef(*enemy, "HolyLance::onTargetSelected"),
				"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
				"GuidingLight$Illuminated");
		}

		// enemy.sprite.burst(...) -- VFX only.
		hero.spendAndNext(1.0f);
		onSpellCast(tome, hero);
		buffs::Buff::affect<LanceCooldown>(
			charRef(hero, "HolyLance::onTargetSelected"), kCooldownName,
			30.0f);
	} else {
		// Splash.at(target, ...) -- VFX only.
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HolyLance::onTargetSelected: Dungeon.level is null (Java "
				"NPE'd at Dungeon.level.pressCell, HolyLance.java:146)");
		}
		Dungeon::level->pressCell(aimCell);
		hero.spendAndNext(1.0f);
		onSpellCast(tome, hero);
		buffs::Buff::affect<LanceCooldown>(
			charRef(hero, "HolyLance::onTargetSelected"), kCooldownName,
			30.0f);
	}
}

const messages::MessageClass* HolyLance::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredHolyLanceVFX = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyLance$HolyLanceVFX",
	HolyLance::HolyLanceVFX);
const bool kRegisteredLanceCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyLance$LanceCooldown",
	HolyLance::LanceCooldown);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
