// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// Spell (SPN v4.0.3), implementation. Spell.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Spell";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

// Linker anchor: execute() names MagicImmune only through the dotted string
// above, so a static archive could drop MagicImmune.cpp and its registration.
// The never-invoked thunk keeps it; the volatile read in execute() keeps the
// thunk.
spd::Ref<actors::buffs::MagicImmune> (*volatile const kLinkMagicImmune)() =
	[]() { return spd::makeRef<actors::buffs::MagicImmune>(); };

}  // namespace

// Java's instance initializer (:39-42).
Spell::Spell() {
	stackable = true;
	defaultAction_ = spd::String(AC_CAST);
}

// Java (:45-49).
spd::ArrayList<spd::String> Spell::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_CAST));
	return actions;
}

// Java (:51-65).
void Spell::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_CAST)) {
		// Java reads curUser (set by Item.execute above), not the parameter.
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Spell::execute(CAST): curUser is null (Java NPE'd at "
				"curUser.buff, Spell.java:57)");
		}
		(void)kLinkMagicImmune;
		if (curUser->buff(kMagicImmune) != nullptr) {
			utils::GLog::w(messages::Messages::get(messageClass(), "no_magic"));
			return;
		}
		onCast(*hero);
	}
}

// Java (:68-70).
bool Spell::isIdentified() {
	return true;
}

// Java (:73-75).
bool Spell::isUpgradable() {
	return false;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Spell::javaClassName() const {
	return kName;
}

// Java chain: Spell -> Item -> java.lang.Object.
const messages::MessageClass* Spell::staticMessageClass() {
	static const messages::MessageClass kSpellClass{
		kName, Item::staticMessageClass()};
	return &kSpellClass;
}

const messages::MessageClass* Spell::messageClass() const {
	return staticMessageClass();
}

bool Spell::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
