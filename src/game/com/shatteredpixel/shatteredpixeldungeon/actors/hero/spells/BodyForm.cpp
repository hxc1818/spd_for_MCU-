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
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemtypeSelect.h"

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
// The nested family bases (-fno-rtti: Java's instanceof targets).
const char* const kEnchantmentName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon$Enchantment";
const char* const kGlyphName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor$Glyph";

BodyForm& bodyFormInstance() {
	static BodyForm instance;
	return instance;
}

// Java's `cls` is a concrete member of Catalog.ENCHANTMENTS / Catalog.GLYPHS;
// the C++ equivalent is the registry entry with that binary name. Membership
// is the family test the no-RTTI tree uses (WndItemtypeSelect's assignability
// rule), because Bundlable has no isInstanceOf to ask the stored object.
bool inCatalog(journal::Catalog::Type category, const char* javaName) {
	for (const spd::Class* const cls : journal::Catalog::items(category)) {
		if (cls != nullptr && std::strcmp(cls->name, javaName) == 0) {
			return true;
		}
	}
	return false;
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
	return ui::BuffIndicator::TRINITY_FORM;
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

// Java (:102-107): `effect instanceof Weapon.Enchantment`. See the header's
// -fno-rtti note: Catalog.ENCHANTMENTS is the family, then the base's own
// isInstanceOf chain validates the downcast.
items::weapon::Weapon::Enchantment* BodyForm::BodyFormBuff::enchant() {
	if (effect == nullptr) {
		return nullptr;
	}
	const char* const name = effect->javaClassName();
	if (!inCatalog(journal::Catalog::Type::ENCHANTMENTS, name)) {
		return nullptr;
	}
	items::weapon::Weapon::Enchantment* const ench =
		static_cast<items::weapon::Weapon::Enchantment*>(effect.get());
	if (!ench->isInstanceOf(kEnchantmentName)) {
		return nullptr;
	}
	return ench;
}

// Java (:109-114): `effect instanceof Armor.Glyph`, the glyph half of the same
// catalog seam.
items::armor::Armor::Glyph* BodyForm::BodyFormBuff::glyph() {
	if (effect == nullptr) {
		return nullptr;
	}
	const char* const name = effect->javaClassName();
	if (!inCatalog(journal::Catalog::Type::GLYPHS, name)) {
		return nullptr;
	}
	items::armor::Armor::Glyph* const gl =
		static_cast<items::armor::Armor::Glyph*>(effect.get());
	if (!gl->isInstanceOf(kGlyphName)) {
		return nullptr;
	}
	return gl;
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
	return ui::HeroIcon::BODY_FORM;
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
	(void)hero;
	// Java: GameScene.show(new Trinity.WndItemtypeSelect(tome, this));
	scenes::GameScene::show(
		spd::makeRef<windows::WndItemtypeSelect>(tome, *this));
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
