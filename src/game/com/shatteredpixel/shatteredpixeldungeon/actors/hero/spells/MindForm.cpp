// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. MindForm (SPN v4.0.3), implementation. MindForm.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.MindForm";

// Java: HeroIcon.MIND_FORM (:53). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_MIND_FORM = 62;

MindForm& mindFormInstance() {
	static MindForm instance;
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

MindForm& MindForm::INSTANCE = mindFormInstance();

// ---------------------------------------------------------------------------
// MindForm$targetSelector (:86-174).
// ---------------------------------------------------------------------------

// Java (:90-92).
void MindForm::targetSelector::setEffect(spd::Ref<spd::Bundlable> effect) {
	effect_ = effect;
}

spd::Ref<spd::Bundlable> MindForm::targetSelector::effect() const {
	return effect_;
}

// Java (:115-164).
void MindForm::targetSelector::onSelect(std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	// The body needs wand()/thrown(), i.e. instanceof over Wand and
	// MissileWeapon, Trinity.trinityChargeUsePerEffect and the wand zap flow.
	unportedMethod("MindForm$targetSelector::onSelect",
	               "Wand/MissileWeapon dispatch and Trinity");
}

// Java (:166-173).
spd::String MindForm::targetSelector::prompt() {
	unportedMethod("MindForm$targetSelector::prompt", "Wand/Item prompt text");
}

// ---------------------------------------------------------------------------
// The spell (:47-176).
// ---------------------------------------------------------------------------

// Java (:51-54).
int32_t MindForm::icon() {
	return HERO_ICON_MIND_FORM;
}

// Java (:56-59).
spd::String MindForm::desc() {
	Hero& hero = requireHero("MindForm::desc");
	return messages::Messages::get(messageClass(), "desc", itemLevel()) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:61-64).
float MindForm::chargeUse(Hero& hero) {
	(void)hero;
	return 3.0f;
}

// Java (:66-69).
bool MindForm::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::MIND_FORM);
}

// Java (:71-73).
int32_t MindForm::effectLevel() {
	return 2 + requireHero("MindForm::effectLevel")
	               .pointsInTalent(Talent::MIND_FORM);
}

// Java (:75-80).
void MindForm::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	(void)tome;
	(void)hero;
	// Java: GameScene.show(new Trinity.WndItemtypeSelect(tome, this));
	// Trinity and its window are unported. Headless there is no scene to show
	// it on; with a real scene the window is the missing piece.
	if (scenes::GameScene::scene != nullptr) {
		unportedMethod("MindForm::onCast", "Trinity$WndItemtypeSelect");
	}
}

// Java (:82-84).
int32_t MindForm::itemLevel() {
	return 2 + requireHero("MindForm::itemLevel")
	               .pointsInTalent(Talent::MIND_FORM);
}

const messages::MessageClass* MindForm::messageClass() const {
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
