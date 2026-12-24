// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken
// (SPN v4.0.3), implementation. DwarfToken.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DwarfToken.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";

}  // namespace

// Java's instance initializer (:29-34). image is an unported asset id.
DwarfToken::DwarfToken() {
	image_ = sprites::ItemSpriteSheet::TOKEN;
	stackable = true;
	unique = true;
}

// Java (:36-39).
bool DwarfToken::isUpgradable() {
	return false;
}

// Java (:41-44).
bool DwarfToken::isIdentified() {
	return true;
}

// Java (:46-53):
//   if (Imp.Quest.mirrorUsed) { GLog.i(Messages.get(this, "discard"));
//                               hero.next(); return true; }
//   return super.doPickUp(hero, pos);
// Imp.Quest.mirrorUsed is unported and can never be true in this build, so
// the early-return branch is unreachable and the base pickup is exactly
// Java's fall-through.
bool DwarfToken::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	return Item::doPickUp(hero, pos);
}

// Java (:55-63):
//   return Imp.Quest.isOld() ? Messages.get(this, "desc_old") : super.desc();
// Imp.Quest.isOld() is unported; the base description is Java's new-quest
// branch, and "desc_old" stays reachable through the Messages chain.
spd::String DwarfToken::desc() {
	return Item::desc();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* DwarfToken::javaClassName() const {
	return kName;
}

const messages::MessageClass* DwarfToken::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kDwarfTokenClass{kName, &kItemClass};
	return &kDwarfTokenClass;
}

const messages::MessageClass* DwarfToken::messageClass() const {
	return staticMessageClass();
}

bool DwarfToken::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredDwarfToken = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken",
	DwarfToken);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
