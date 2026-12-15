// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Blindness (SPN v4.0.3), implementation. Blindness.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

}  // namespace

// Java's instance initializer (:31-34).
Blindness::Blindness() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:37-40): super.detach() then Dungeon.observe(). observe() starts by
// reading Dungeon.hero.viewDistance (Dungeon.java:898), so a null hero is
// Java's NPE; with a hero, the ported observe() is a loud stub.
void Blindness::detach() {
	FlavourBuff::detach();
	if (Dungeon::heroChar() == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Blindness::detach: Dungeon.hero is null (Java NPE'd at "
			"hero.viewDistance, Dungeon.java:898)");
	}
	Dungeon::observe();
}

// Java (:43-45).
int32_t Blindness::icon() {
	return ui::BuffIndicator::BLINDNESS;
}

// Java (:48-50).
float Blindness::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Blindness::javaClassName() const {
	return kName;
}

bool Blindness::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Blindness::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness",
	Blindness);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
