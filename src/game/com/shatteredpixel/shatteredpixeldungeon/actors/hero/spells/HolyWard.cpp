// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HolyWard (SPN v4.0.3), implementation. HolyWard.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWard.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWard";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWard$HolyArmBuff";

// Java: HeroIcon.HOLY_WARD (:44). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_HOLY_WARD = 42;
// Java: BuffIndicator.HOLY_ARMOR (:80). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_HOLY_ARMOR = 74;

HolyWard& holyWardInstance() {
	static HolyWard instance;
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

HolyWard& HolyWard::INSTANCE = holyWardInstance();

// ---------------------------------------------------------------------------
// HolyWard$HolyArmBuff (:70-110).
// ---------------------------------------------------------------------------

// Java's instance initializer (:74-77).
HolyWard::HolyArmBuff::HolyArmBuff() {
	type = buffType::POSITIVE;
}

// Java (:78-81).
int32_t HolyWard::HolyArmBuff::icon() {
	return BUFF_INDICATOR_HOLY_ARMOR;
}

// Java (:83-86).
float HolyWard::HolyArmBuff::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:88-95).
spd::String HolyWard::HolyArmBuff::desc() {
	if (requireHero("HolyWard$HolyArmBuff::desc").subClass ==
	    HeroSubClass::PALADIN) {
		return messages::Messages::get(messageClass(), "desc_paladin",
		                               dispTurns());
	}
	return messages::Messages::get(messageClass(), "desc", dispTurns());
}

// Java (:97-101).
void HolyWard::HolyArmBuff::detach() {
	buffs::Buff::detach();
	items::Item::updateQuickslot();
}

// Java (:103-109).
void HolyWard::HolyArmBuff::extend(float extension) {
	if (cooldown() + extension <= 2 * DURATION) {
		spend(extension);
	} else {
		postpone(2 * DURATION);
	}
}

const char* HolyWard::HolyArmBuff::javaClassName() const {
	return kBuffName;
}

bool HolyWard::HolyArmBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* HolyWard::HolyArmBuff::messageClass() const {
	static const messages::MessageClass kChain{
		kBuffName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:38-112).
// ---------------------------------------------------------------------------

// Java (:42-45).
int32_t HolyWard::icon() {
	return HERO_ICON_HOLY_WARD;
}

// Java (:47-59).
void HolyWard::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	buffs::Buff::affect<HolyArmBuff>(charRef(hero, "HolyWard::onCast"),
	                                 kBuffName, HolyArmBuff::DURATION);
	items::Item::updateQuickslot();

	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio only.

	// hero.sprite.operate(hero.pos) -- the sprite layer.
	if (hero.belongings.armor() != nullptr) {
		// Enchanting.show(hero, hero.belongings.armor()) -- VFX only, and
		// Enchanting is unported.
	}

	onSpellCast(tome, hero);
}

// Java (:61-68).
spd::String HolyWard::desc() {
	Hero& hero = requireHero("HolyWard::desc");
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

const messages::MessageClass* HolyWard::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredHolyArmBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWard$HolyArmBuff",
	HolyWard::HolyArmBuff);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
