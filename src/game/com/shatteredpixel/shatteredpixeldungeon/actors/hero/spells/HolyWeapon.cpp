// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HolyWeapon (SPN v4.0.3), implementation. HolyWeapon.h owns the
// port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWeapon";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWeapon$HolyWepBuff";

// Java: HeroIcon.HOLY_WEAPON (:44). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_HOLY_WEAPON = 41;
// Java: BuffIndicator.HOLY_WEAPON (:85). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_HOLY_WEAPON = 73;

HolyWeapon& holyWeaponInstance() {
	static HolyWeapon instance;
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

HolyWeapon& HolyWeapon::INSTANCE = holyWeaponInstance();

// ---------------------------------------------------------------------------
// HolyWeapon$HolyWepBuff (:75-115).
// ---------------------------------------------------------------------------

// Java's instance initializer (:79-82).
HolyWeapon::HolyWepBuff::HolyWepBuff() {
	type = buffType::POSITIVE;
}

// Java (:83-86).
int32_t HolyWeapon::HolyWepBuff::icon() {
	return BUFF_INDICATOR_HOLY_WEAPON;
}

// Java (:88-91).
float HolyWeapon::HolyWepBuff::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:93-100).
spd::String HolyWeapon::HolyWepBuff::desc() {
	if (requireHero("HolyWeapon$HolyWepBuff::desc").subClass ==
	    HeroSubClass::PALADIN) {
		return messages::Messages::get(messageClass(), "desc_paladin",
		                               dispTurns());
	}
	return messages::Messages::get(messageClass(), "desc", dispTurns());
}

// Java (:102-106).
void HolyWeapon::HolyWepBuff::detach() {
	buffs::Buff::detach();
	items::Item::updateQuickslot();
}

// Java (:108-114).
void HolyWeapon::HolyWepBuff::extend(float extension) {
	if (cooldown() + extension <= 2 * DURATION) {
		spend(extension);
	} else {
		postpone(2 * DURATION);
	}
}

const char* HolyWeapon::HolyWepBuff::javaClassName() const {
	return kBuffName;
}

bool HolyWeapon::HolyWepBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* HolyWeapon::HolyWepBuff::messageClass() const {
	static const messages::MessageClass kChain{
		kBuffName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:38-117).
// ---------------------------------------------------------------------------

// Java (:42-45).
int32_t HolyWeapon::icon() {
	return HERO_ICON_HOLY_WEAPON;
}

// Java (:47-50).
float HolyWeapon::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:52-64).
void HolyWeapon::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	buffs::Buff::affect<HolyWepBuff>(charRef(hero, "HolyWeapon::onCast"),
	                                 kBuffName, HolyWepBuff::DURATION);
	items::Item::updateQuickslot();

	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio only.

	// hero.sprite.operate(hero.pos) -- the sprite layer.
	if (hero.belongings.weapon() != nullptr) {
		// Enchanting.show(hero, hero.belongings.weapon()) -- VFX only, and
		// Enchanting is unported.
	}

	onSpellCast(tome, hero);
}

// Java (:66-73).
spd::String HolyWeapon::desc() {
	Hero& hero = requireHero("HolyWeapon::desc");
	spd::String desc = messages::Messages::get(messageClass(), "desc");
	if (hero.subClass == HeroSubClass::PALADIN) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_paladin");
	}
	return desc + "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* HolyWeapon::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredHolyWepBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWeapon$HolyWepBuff",
	HolyWeapon::HolyWepBuff);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
