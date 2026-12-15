// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// RemainsItem (SPN v4.0.3), implementation. RemainsItem.h owns the scope and
// the stub policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/RemainsItem.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/BowFragment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/BrokenHilt.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/BrokenStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/CloakScrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/SealShard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/TornPage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.RemainsItem";

}  // namespace

// Java's instance initialiser (:34-38). image is not set in the base.
RemainsItem::RemainsItem() {
	bones = false;
	defaultAction_ = spd::String(AC_USE);
}

// Java (:42-47).
spd::ArrayList<spd::String> RemainsItem::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_USE));
	return actions;
}

// Java (:49-62).
void RemainsItem::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_USE)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RemainsItem::execute(USE): hero is null (Java NPE'd at "
				"hero.sprite, RemainsItem.java:54)");
		}

		// Java: hero.sprite.operate(hero.pos); (:54) -- the sprite layer is
		// unported. With the headless null sprite this is Java's own no-op
		// state; a real sprite would be a loud refusal, never a silent skip.
		if (hero->sprite != nullptr) {
			unportedMethod("RemainsItem::execute(USE sprite)",
			               "CharSprite");
		}

		// Java: Catalog.countUse(getClass()); (:56) -- Catalog is unported;
		// it only records journal usage, never simulation state.

		doEffect(hero);

		hero->spendAndNext(actors::Actor::TICK);

		// Java (:60): detach(hero.belongings.backpack). The quantity logic is
		// Item's; quantity 1 ends in Item::detachAll(), which is a loud stub.
		detach(&hero->belongings.backpack);
	}
}

// Java (:66-69).
bool RemainsItem::isIdentified() {
	return true;
}

// Java (:71-74).
bool RemainsItem::isUpgradable() {
	return false;
}

// Java (:76-79).
int RemainsItem::value() {
	return 50;
}

// Java (:81-96). WARRIOR's arm is also the default, exactly like Java.
spd::Ref<RemainsItem> RemainsItem::get(actors::hero::HeroClass cls) {
	switch (cls) {
	case actors::hero::HeroClass::MAGE:
		return spd::makeRef<BrokenStaff>();
	case actors::hero::HeroClass::ROGUE:
		return spd::makeRef<CloakScrap>();
	case actors::hero::HeroClass::HUNTRESS:
		return spd::makeRef<BowFragment>();
	case actors::hero::HeroClass::DUELIST:
		return spd::makeRef<BrokenHilt>();
	case actors::hero::HeroClass::CLERIC:
		return spd::makeRef<TornPage>();
	case actors::hero::HeroClass::WARRIOR:
	default:
		return spd::makeRef<SealShard>();
	}
}

// The shared reference Java passed as `hero`. Char is Ref-owned (Char.h); an
// unmanaged Hero refuses loudly (Buff::selfRef's rule).
spd::Ref<actors::Char> RemainsItem::charRef(actors::hero::Hero& hero) {
	if (hero.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"RemainsItem: an unmanaged Hero (%s) cannot be passed where Java "
			"passed `hero`; construct it with spd::makeRef",
			hero.javaClassName());
	}
	return hero.shared_from_this();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RemainsItem::javaClassName() const {
	return kName;
}

const messages::MessageClass* RemainsItem::staticMessageClass() {
	static const messages::MessageClass kRemainsItemClass{
		kName, Item::staticMessageClass()};
	return &kRemainsItemClass;
}

const messages::MessageClass* RemainsItem::messageClass() const {
	return staticMessageClass();
}

bool RemainsItem::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
