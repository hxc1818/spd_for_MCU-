// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Ankh
// (SPN v4.0.3), implementation. Ankh.h owns the port's scope and the stub
// policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Ankh";
const char* const kWaterskin =
	"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";

// Java (:116): private static final String BLESSED = "blessed";
const char* const BLESSED = "blessed";

// Linker anchor (the static-archive rule): Waterskin is named here by its
// dotted class string only (Belongings::getItem takes a name), so this keeps
// its archive member. Never called.
spd::Ref<Waterskin> (*volatile const kLinkWaterskin)() = []() {
	return spd::makeRef<Waterskin>();
};

// Java's `hero.belongings.getItem(Waterskin.class)`, the -fno-rtti form.
Waterskin* heroWaterskin(actors::hero::Hero& hero) {
	const spd::Ref<Item> item = hero.belongings.getItem(kWaterskin);
	return item != nullptr ? static_cast<Waterskin*>(item.get()) : nullptr;
}

}  // namespace

// Java's instance initializer (:41-47). `image = ItemSpriteSheet.ANKH` is an
// unported asset id (the Dagger policy).
Ankh::Ankh() {
	image_ = sprites::ItemSpriteSheet::ANKH;
	// You tell the ankh no, don't revive me, and then it comes back to revive
	// you again in another run. -- still bones = true in Java.
	bones = true;
}

// Java (:51-54).
bool Ankh::isUpgradable() {
	return false;
}

// Java (:56-59).
bool Ankh::isIdentified() {
	return true;
}

// Java (:61-68).
spd::ArrayList<spd::String> Ankh::actions(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Ankh::actions: hero is null (Java NPE'd at hero.belongings, "
			"Ankh.java:64)");
	}
	(void)kLinkWaterskin;
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	Waterskin* const waterskin = heroWaterskin(*hero);
	if (waterskin != nullptr && waterskin->isFull() && !blessed) {
		actions.add(spd::String(AC_BLESS));
	}
	return actions;
}

// Java (:70-91).
void Ankh::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_BLESS)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Ankh::execute(BLESS): hero is null (Java NPE'd at "
				"hero.belongings, Ankh.java:77)");
		}
		(void)kLinkWaterskin;
		Waterskin* const waterskin = heroWaterskin(*hero);
		if (waterskin != nullptr) {
			blessed = true;
			waterskin->empty();
			utils::GLog::p(messages::Messages::get(messageClass(), "bless"));
			hero->spend(1.0f);
			hero->busy();
			// Java: Sample.INSTANCE.play(Assets.Sounds.DRINK);
			//       CellEmitter.get(hero.pos).start(Speck.factory(Speck.LIGHT),
			//                                     0.2f, 3);
			//       hero.sprite.operate(hero.pos);
			// Audio, particles and the sprite are unported.
		}
	}
}

// Java (:93-99).
spd::String Ankh::desc() {
	if (blessed) {
		return messages::Messages::get(messageClass(), "desc_blessed");
	}
	return Item::desc();
}

// Java (:101-103).
bool Ankh::isBlessed() const {
	return blessed;
}

// Java (:105-107).
void Ankh::bless() {
	blessed = true;
}

// Java (:118-122).
void Ankh::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putBool(BLESSED, blessed);
}

// Java (:124-128).
void Ankh::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	blessed = bundle.getBoolean(BLESSED);
}

// Java (:130-133).
int Ankh::value() {
	return 50 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Ankh::javaClassName() const {
	return kName;
}

const messages::MessageClass* Ankh::staticMessageClass() {
	static const messages::MessageClass kAnkhClass{
		kName, Item::staticMessageClass()};
	return &kAnkhClass;
}

const messages::MessageClass* Ankh::messageClass() const {
	return staticMessageClass();
}

bool Ankh::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredAnkh = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Ankh", Ankh);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
