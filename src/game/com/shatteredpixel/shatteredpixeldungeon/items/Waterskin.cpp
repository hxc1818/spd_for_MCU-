// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Waterskin
// (SPN v4.0.3), implementation. Waterskin.h owns the port's scope, the
// collectDew reduction and the stub policy; the bodies cite the Java lines
// that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"

#include <cmath>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";

// Java (:47): private static final String TXT_STATUS = "%d/%d";
const char* const TXT_STATUS = "%d/%d";

// Java (:59): private static final String VOLUME = "volume";
const char* const VOLUME = "volume";

}  // namespace

// Java (:49-55). `image` is an unported asset id (the Dagger policy).
Waterskin::Waterskin() {
	defaultAction_ = spd::String(AC_DRINK);
	unique = true;
}

// Java (:74-80).
spd::ArrayList<spd::String> Waterskin::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	if (volume > 0) {
		actions.add(spd::String(AC_DRINK));
	}
	return actions;
}

// Java (:83-136). The drop arithmetic is the Java expression; every statement
// after it needs an unported class and refuses loudly.
void Waterskin::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (!action.equals(AC_DRINK)) {
		return;
	}

	if (volume <= 0) {
		// Java: GLog.w(Messages.get(this, "empty")); -- GLog is unported and
		// this branch changes no state, so it is skipped, not faked.
		return;
	}

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Waterskin::execute(DRINK): hero is null (Java NPE'd at hero.HP, "
			"Waterskin.java:91)");
	}

	const float missingHealthPercent = 1.0f - (hero->HP / (float)hero->HT);

	// Each drop is worth 5% of total health.
	float dropsNeeded = missingHealthPercent / 0.05f;

	// Java: if (dropsNeeded > 1.01f && VialOfBlood.delayBurstHealing()).
	// VialOfBlood is a trinket and trinkets are unported, so the condition
	// cannot be evaluated.
	if (dropsNeeded > 1.01f) {
		unportedMethod("Waterskin::execute(DRINK)", "VialOfBlood");
	}

	// Java: if (hero.hasTalent(Talent.SHIELDING_DEW)) { ... Barrier ... }.
	// The talent table is ported; the Barrier buff is not.
	if (hero->hasTalent(actors::hero::Talent::SHIELDING_DEW)) {
		unportedMethod("Waterskin::execute(DRINK)", "the Barrier buff");
	}

	// Trimming off 0.01 drops helps with floating point errors.
	int32_t dropsToConsume = static_cast<int32_t>(std::ceil(dropsNeeded - 0.01f));
	dropsToConsume = static_cast<int32_t>(com::watabou::utils::GameMath::gate(
		1.0f, (float)dropsToConsume, (float)volume));
	(void)dropsToConsume;

	// Java: if (Dewdrop.consumeDew(dropsToConsume, hero, true)) { volume -=
	// dropsToConsume; Catalog.countUses(...); hero.spend(TIME_TO_DRINK);
	// hero.busy(); Sample.INSTANCE.play(...); hero.sprite.operate(...);
	// updateQuickslot(); }
	// Dewdrop is unported, and the tail is Catalog/Sample/HeroSprite.
	unportedMethod("Waterskin::execute(DRINK)",
	               "Dewdrop::consumeDew, Catalog, Sample and HeroSprite");
}

// Java (:139-153).
spd::String Waterskin::info() {
	spd::String info = Item::info();
	if (volume == 0) {
		info = info + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_water");
	} else {
		info = info + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_heal");
	}
	if (isFull()) {
		info = info + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_full");
	}
	return info;
}

// Java (:155-158).
void Waterskin::empty() {
	volume = 0;
	updateQuickslot();
}

// Java (:161-164).
bool Waterskin::isUpgradable() {
	return false;
}

// Java (:166-168).
bool Waterskin::isIdentified() {
	return true;
}

// Java (:170-172).
bool Waterskin::isFull() const {
	return volume >= MAX_VOLUME;
}

// Java (:174-184). The two GLog lines are unported; the volume arithmetic is
// Java's (including the clamp when the dewdrop overfills a nearly-full skin).
void Waterskin::collectDew(Item& dew) {
	volume += dew.quantity();
	if (volume >= MAX_VOLUME) {
		volume = MAX_VOLUME;
	}
	updateQuickslot();
}

// Java (:186-189).
void Waterskin::fill() {
	volume = MAX_VOLUME;
	updateQuickslot();
}

// Java (:191-194).
spd::String Waterskin::status() {
	return messages::Messages::format(TXT_STATUS, volume, MAX_VOLUME);
}

// ---------------------------------------------------------------------------
// Bundlable (:62-71).
// ---------------------------------------------------------------------------

void Waterskin::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putInt(VOLUME, volume);
}

void Waterskin::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	volume = bundle.getInt(VOLUME);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Waterskin::javaClassName() const {
	return kName;
}

const messages::MessageClass* Waterskin::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kWaterskinClass{kName, &kItemClass};
	return &kWaterskinClass;
}

const messages::MessageClass* Waterskin::messageClass() const {
	return staticMessageClass();
}

bool Waterskin::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWaterskin = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin", Waterskin);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
