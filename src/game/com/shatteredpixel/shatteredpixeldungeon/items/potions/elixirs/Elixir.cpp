// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.Elixir (SPN v4.0.3), implementation. Elixir.h owns the port's scope
// and its shadowing note.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/Elixir.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.Elixir";

}  // namespace

// Java (:31-34). SHADOW of Potion::isKnown (see Elixir.h): the class-level
// known set is bypassed, an elixir is always known.
bool Elixir::isKnown() const {
	return true;
}

// Java (:36-39).
int Elixir::value() {
	return quantity() * 60;
}

// Java (:41-44).
int Elixir::energyVal() {
	return quantity() * 12;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Elixir::javaClassName() const {
	return kName;
}

const messages::MessageClass* Elixir::staticMessageClass() {
	static const messages::MessageClass kElixirClass{
		kName, Potion::staticMessageClass()};
	return &kElixirClass;
}

const messages::MessageClass* Elixir::messageClass() const {
	return staticMessageClass();
}

bool Elixir::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// Elixir is abstract in Java, so it is not registered in the class registry.

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
