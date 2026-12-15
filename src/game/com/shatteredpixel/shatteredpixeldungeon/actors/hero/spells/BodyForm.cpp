// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. BodyForm (SPN v4.0.3), implementation. BodyForm.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"BodyForm$BodyFormBuff";
const char* const kEffectKey = "effect";

// Java: HeroIcon.BODY_FORM (:46). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_BODY_FORM = 61;
// Java: BuffIndicator.TRINITY_FORM (:85). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_TRINITY_FORM = 82;

BodyForm& bodyFormInstance() {
	static BodyForm instance;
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

}  // namespace

BodyForm& BodyForm::INSTANCE = bodyFormInstance();

// ---------------------------------------------------------------------------
// BodyForm$BodyFormBuff (:75-139).
// ---------------------------------------------------------------------------

// Java's instance initializer (:77-79).
BodyForm::BodyFormBuff::BodyFormBuff() {
	type = buffType::POSITIVE;
}

// Java (:83-86).
int32_t BodyForm::BodyFormBuff::icon() {
	return BUFF_INDICATOR_TRINITY_FORM;
}

// Java (:88-91).
void BodyForm::BodyFormBuff::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.0f, 0.0f);
}

// Java (:93-96).
float BodyForm::BodyFormBuff::iconFadePercent() {
	const float dur = static_cast<float>(BodyForm::duration());
	return spd::Math::max(0.0f, (dur - visualcooldown()) / dur);
}

// Java (:98-100).
void BodyForm::BodyFormBuff::setEffect(spd::Ref<spd::Bundlable> newEffect) {
	effect = newEffect;
}

// Java (:102-107).
items::weapon::Weapon::Enchantment* BodyForm::BodyFormBuff::enchant() {
	if (effect == nullptr) {
		return nullptr;
	}
	unportedMethod("BodyForm$BodyFormBuff::enchant",
	               "the Bundlable instanceof test (Weapon$Enchantment)");
}

// Java (:109-114).
items::armor::Armor::Glyph* BodyForm::BodyFormBuff::glyph() {
	if (effect == nullptr) {
		return nullptr;
	}
	unportedMethod("BodyForm$BodyFormBuff::glyph",
	               "the Bundlable instanceof test (Armor$Glyph)");
}

// Java (:116-124).
spd::String BodyForm::BodyFormBuff::desc() {
	items::weapon::Weapon::Enchantment* const ench = enchant();
	if (ench != nullptr) {
		return messages::Messages::get(
			messageClass(), "desc",
			messages::Messages::titleCase(ench->name()), dispTurns());
	}
	items::armor::Armor::Glyph* const gl = glyph();
	if (gl != nullptr) {
		return messages::Messages::get(
			messageClass(), "desc",
			messages::Messages::titleCase(gl->name()), dispTurns());
	}
	return buffs::FlavourBuff::desc();
}

// Java (:126-132).
void BodyForm::BodyFormBuff::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putBundlable(kEffectKey, effect.get());
}

// Java (:134-138).
void BodyForm::BodyFormBuff::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	spd::Bundlable* const raw = bundle.get(kEffectKey);
	effect = raw != nullptr ? spd::Ref<spd::Bundlable>(raw) : nullptr;
}

const char* BodyForm::BodyFormBuff::javaClassName() const {
	return kBuffName;
}

bool BodyForm::BodyFormBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBuffName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* BodyForm::BodyFormBuff::messageClass() const {
	static const messages::MessageClass kChain{
		kBuffName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:40-141).
// ---------------------------------------------------------------------------

// Java (:44-47).
int32_t BodyForm::icon() {
	return HERO_ICON_BODY_FORM;
}

// Java (:49-52).
spd::String BodyForm::desc() {
	Hero& hero = requireHero("BodyForm::desc");
	return messages::Messages::get(messageClass(), "desc", duration()) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:54-57).
float BodyForm::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:59-62).
bool BodyForm::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::BODY_FORM);
}

// Java (:64-69).
void BodyForm::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	(void)tome;
	(void)hero;
	// Java: GameScene.show(new Trinity.WndItemtypeSelect(tome, this));
	// Trinity and its window are unported. Headless there is no scene to show
	// it on; with a real scene the window is the missing piece.
	if (scenes::GameScene::scene != nullptr) {
		unportedMethod("BodyForm::onCast", "Trinity$WndItemtypeSelect");
	}
}

// Java (:71-73): Math.round(13.33f + 6.67f*pointsInTalent).
int32_t BodyForm::duration() {
	Hero& hero = requireHero("BodyForm::duration");
	return spd::Math::round(13.33f + 6.67f * static_cast<float>(
	                                       hero.pointsInTalent(Talent::BODY_FORM)));
}

const messages::MessageClass* BodyForm::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredBodyFormBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"BodyForm$BodyFormBuff",
	BodyForm::BodyFormBuff);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
