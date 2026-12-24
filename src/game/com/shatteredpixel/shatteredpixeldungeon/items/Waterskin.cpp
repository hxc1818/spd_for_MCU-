// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Waterskin
// (SPN v4.0.3), implementation. Waterskin.h owns the port's scope, the
// collectDew reduction and the stub policy; the bodies cite the Java lines
// that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"

#include <cmath>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Dewdrop.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/VialOfBlood.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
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
const char* const kBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kDewdropName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

// Java (:47): private static final String TXT_STATUS = "%d/%d";
const char* const TXT_STATUS = "%d/%d";

// Java (:59): private static final String VOLUME = "volume";
const char* const VOLUME = "volume";

}  // namespace

// Java (:49-55). `image` is an unported asset id (the Dagger policy).
Waterskin::Waterskin() {
	image_ = sprites::ItemSpriteSheet::WATERSKIN;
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

// Java (:83-136).
void Waterskin::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (!action.equals(AC_DRINK)) {
		return;
	}

	if (volume <= 0) {
		utils::GLog::w(messages::Messages::get(messageClass(), "empty"));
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

	// We are getting extra heal value, scale back drops needed accordingly.
	if (dropsNeeded > 1.01f &&
	    trinkets::VialOfBlood::delayBurstHealing()) {
		dropsNeeded /= trinkets::VialOfBlood::totalHealMultiplier();
	}

	// Add extra drops if we can gain shielding.
	int32_t curShield = 0;
	if (hero->buff(kBarrierName) != nullptr) {
		curShield =
			static_cast<actors::buffs::Barrier*>(
				hero->buff(kBarrierName).get())
				->shielding();
	}
	const int32_t maxShield = Math::round(
		static_cast<float>(hero->HT) * 0.2f *
		static_cast<float>(hero->pointsInTalent(
			actors::hero::Talent::SHIELDING_DEW)));
	if (hero->hasTalent(actors::hero::Talent::SHIELDING_DEW)) {
		float missingShieldPercent =
			1.0f - (static_cast<float>(curShield) /
			        static_cast<float>(maxShield));
		missingShieldPercent *=
			0.2f *
			static_cast<float>(hero->pointsInTalent(
				actors::hero::Talent::SHIELDING_DEW));
		if (missingShieldPercent > 0) {
			dropsNeeded += missingShieldPercent / 0.05f;
		}
	}

	// Trimming off 0.01 drops helps with floating point errors.
	int32_t dropsToConsume = static_cast<int32_t>(std::ceil(dropsNeeded - 0.01f));
	dropsToConsume = static_cast<int32_t>(com::watabou::utils::GameMath::gate(
		1.0f, (float)dropsToConsume, (float)volume));

	if (Dewdrop::consumeDew(dropsToConsume, hero, true)) {
		volume -= dropsToConsume;
		journal::Catalog::countUses(spd::findClass(kDewdropName),
		                            dropsToConsume);

		hero->spend(1.0f);
		hero->busy();

		watabou::noosa::Sample::instance().play(Assets::Sounds::DRINK);
		if (hero->sprite != nullptr) {
			hero->sprite->operate(hero->pos);
		}

		updateQuickslot();
	}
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

// Java (:174-184).
void Waterskin::collectDew(Item& dew) {
	utils::GLog::i(messages::Messages::get(messageClass(), "collected"));
	volume += dew.quantity();
	if (volume >= MAX_VOLUME) {
		volume = MAX_VOLUME;
		utils::GLog::p(messages::Messages::get(messageClass(), "full"));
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
