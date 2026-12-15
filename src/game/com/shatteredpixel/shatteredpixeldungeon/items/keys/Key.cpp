// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.keys.Key
// (SPN v4.0.3), implementation. Key.h owns the port's scope; the bodies cite
// the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/Key.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace keys {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.Key";

// Java: private static final String DEPTH = "depth"; (:71)
const char* const DEPTH = "depth";

// Java: SkeletonKey.KeyReplacementTracker.class (:64-66). SkeletonKey is not
// ported; the exact-class buff lookup can never match in this build, which is
// Java's behaviour with no tracker attached.
const char* const kKeyReplacementTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$KeyReplacementTracker";

}  // namespace

// Java's instance initializer (:43-46). The image id is set by subclasses.
Key::Key() {
	stackable = true;
	unique = true;
}

// Java (:53-56): super.isSimilar(item) && ((Key)item).depth == depth.
// The cast is Java's unchecked (Key) cast; super.isSimilar already proved the
// runtime class is this key's class, so the static_cast is exact.
bool Key::isSimilar(const Item& item) const {
	return Item::isSimilar(item) &&
	       static_cast<const Key&>(item).depth == depth;
}

// Java (:58-69).
bool Key::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	(void)pos;
	// Java: Catalog.setSeen(getClass()); -- journal state, Catalog unported.
	// Java: Statistics.itemTypesDiscovered.add(getClass()); -- real state;
	// the registry entry is exactly Java's Class object.
	const spd::Class* const cls = spd::findClass(javaClassName());
	if (cls != nullptr) {
		Statistics::itemTypesDiscovered.add(cls);
	}
	// Java: GameScene.pickUpJournal(this, pos);
	//       WndJournal.last_index = 0;
	//       Notes.add(this);
	//       Sample.INSTANCE.play(Assets.Sounds.ITEM);
	// -- journal, audio and scene UI, all unported.
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Key::doPickUp: hero is null (Java NPE'd at hero.spendAndNext, "
			"Key.java:64)");
	}
	hero->spendAndNext(pickupDelay());
	// Java: GameScene.updateKeyDisplay(); -- toolbar UI.
	// Java: if (hero.buff(SkeletonKey.KeyReplacementTracker.class) != null)
	//           hero.buff(...).processExcessKeys();
	if (hero->buff(kKeyReplacementTracker) != nullptr) {
		unportedMethod("Key::doPickUp",
		               "SkeletonKey$KeyReplacementTracker::processExcessKeys");
	}
	return true;
}

// Java (:89-92).
bool Key::isUpgradable() {
	return false;
}

// Java (:94-97).
bool Key::isIdentified() {
	return true;
}

// Java (:74-81).
void Key::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putInt(DEPTH, depth);
}

// Java (:83-87).
void Key::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	depth = bundle.getInt(DEPTH);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const messages::MessageClass* Key::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kKeyClass{kName, &kItemClass};
	return &kKeyClass;
}

const messages::MessageClass* Key::messageClass() const {
	return staticMessageClass();
}

bool Key::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

}  // namespace keys
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
