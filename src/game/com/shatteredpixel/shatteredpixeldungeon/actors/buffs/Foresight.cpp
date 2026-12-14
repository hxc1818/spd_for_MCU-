// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Foresight (SPN v4.0.3), implementation. Foresight.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Foresight.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Foresight";

}  // namespace

// Java's instance initializer (:34-37).
Foresight::Foresight() {
	type = buffType::POSITIVE;
}

// Java (:43-55): after a successful attach, only the hero gets the mapped
// flag cleared and the search re-run.
bool Foresight::attachTo(Char& target) {
	if (!FlavourBuff::attachTo(target)) {
		return false;
	}
	if (&target == Dungeon::hero.get()) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Foresight::attachTo: Dungeon.level is null (Java "
				"dereferenced Dungeon.level.mapped, Foresight.java:48)");
		}
		if (target.pos < 0 || target.pos >= Dungeon::level->length()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Foresight::attachTo: hero pos %d outside the level map "
				"(length %d; Java threw at Foresight.java:48)",
				target.pos, Dungeon::level->length());
		}
		Dungeon::level->mapped[static_cast<size_t>(target.pos)] = false;
		// Hero::search is a loud stub in this batch's base (talents, traps,
		// GameScene); the call is kept so the refusal names the real site.
		Dungeon::hero->search(false);
	}
	return true;
}

// Java (:38-41).
int32_t Foresight::icon() {
	return ui::BuffIndicator::FORESIGHT;
}

// Java (:57-60).
float Foresight::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* Foresight::javaClassName() const {
	return kName;
}

bool Foresight::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Foresight::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Foresight",
	Foresight);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
