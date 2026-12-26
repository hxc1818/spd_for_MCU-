// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Awareness (SPN v4.0.3), implementation. Awareness.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Awareness.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";

}  // namespace

// Java's instance initializer (:29-31).
Awareness::Awareness() {
	type = buffType::POSITIVE;
}

// Java (:35-40): super.detach() then Dungeon.observe(). observe() starts by
// reading Dungeon.hero.viewDistance (Dungeon.java:898), so a null hero is
// Java's NPE; with a hero, the ported observe() is a loud stub.
void Awareness::detach() {
	FlavourBuff::detach();
	if (Dungeon::heroChar() == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Awareness::detach: Dungeon.hero is null (Java NPE'd at "
			"hero.viewDistance, Dungeon.java:898)");
	}
	Dungeon::observe();
	scenes::GameScene::updateFog();
}

const char* Awareness::javaClassName() const {
	return kName;
}

bool Awareness::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Awareness::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness",
	Awareness);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
