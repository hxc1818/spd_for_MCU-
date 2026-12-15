// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ScrollEmpower (SPN v4.0.3), implementation. ScrollEmpower.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ScrollEmpower.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ScrollEmpower";

// Java: private static final String LEFT = "left"; (:81).
const char* const LEFT = "left";

}  // namespace

// Java's instance initializer (:32-36).
ScrollEmpower::ScrollEmpower() {
	type = buffType::POSITIVE;
}

// Java (:38-41). The parameter keeps Java's name and is told apart from the
// field with this->, exactly like Buff::attachTo's `target`.
void ScrollEmpower::reset(int left) {
	this->left = spd::Math::max(this->left, left);
	items::Item::updateQuickslot();
}

// Java (:43-48).
void ScrollEmpower::use() {
	left--;
	if (left <= 0) {
		detach();
	}
}

// Java (:51-54).
void ScrollEmpower::detach() {
	Buff::detach();
	items::Item::updateQuickslot();
}

// Java (:57-59).
int32_t ScrollEmpower::icon() {
	return ui::BuffIndicator::WAND;
}

// Java (:62-64): icon.hardlight(0.84f, 0.79f, 0.65f) -- the scroll colors.
void ScrollEmpower::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.84f, 0.79f, 0.65f);
}

// Java (:67-69).
float ScrollEmpower::iconFadePercent() {
	return spd::Math::max(0.0f, (3.0f - static_cast<float>(left)) / 3.0f);
}

// Java (:72-74).
spd::String ScrollEmpower::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:77-79): Messages.get(this, "desc", 2, left).
spd::String ScrollEmpower::desc() {
	return messages::Messages::get(messageClass(), "desc", 2, left);
}

// Java (:84-93).
void ScrollEmpower::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(LEFT, left);
}

void ScrollEmpower::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getInt(LEFT);
}

const char* ScrollEmpower::javaClassName() const {
	return kName;
}

bool ScrollEmpower::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ScrollEmpower::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ScrollEmpower",
	ScrollEmpower);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
