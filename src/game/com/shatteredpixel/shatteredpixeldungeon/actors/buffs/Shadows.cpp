// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Shadows (SPN v4.0.3), implementation. Shadows.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Shadows.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Shadows";

// Java: private static final String LEFT = "left"; (:37).
const char* const LEFT = "left";

}  // namespace

// Java's instance initializer (:39-42). Invisibility's constructor already
// ran (POSITIVE + announced); Shadows flips the announcement off.
Shadows::Shadows() {
	announced = false;
	type = buffType::POSITIVE;
}

// Java (:44-49).
void Shadows::storeInBundle(spd::Bundle& bundle) const {
	Invisibility::storeInBundle(bundle);
	bundle.putFloat(LEFT, left);
}

// Java (:51-55).
void Shadows::restoreFromBundle(spd::Bundle& bundle) {
	Invisibility::restoreFromBundle(bundle);
	left = bundle.getFloat(LEFT);
}

// Java (:57-75): refuse next to a hostile mob, else attach and observe.
bool Shadows::attachTo(Char& target) {
	levels::Level* const level = Dungeon::level.get();
	if (level != nullptr) {
		for (const spd::Ref<mobs::Mob>& m : level->mobs) {
			if (level->adjacent(m->pos, target.pos) &&
			    m->alignment != target.alignment) {
				return false;
			}
		}
	}
	if (Invisibility::attachTo(target)) {
		if (level != nullptr) {
			// Java: Sample.INSTANCE.play( Assets.Sounds.MELD ); -- the
			// Assets sound id is unported, so no sample is played (see the
			// header).
			Dungeon::observe();
		}
		return true;
	}
	return false;
}

// Java (:77-81).
void Shadows::detach() {
	Invisibility::detach();
	Dungeon::observe();
}

// Java (:83-108).
bool Shadows::act() {
	if (target == nullptr) {
		// Java dereferences target.isAlive() unconditionally.
		spd::throwJavaException(
			"NullPointerException",
			"Shadows::act(): target is null (Shadows.java:85)");
	}

	if (target->isAlive()) {
		spend(TICK);

		if (--left <= 0.0f) {
			detach();
			return true;
		}

		if (!Dungeon::level) {
			// Java: Dungeon.level.mobs -- NPE when there is no level.
			spd::throwJavaException(
				"NullPointerException",
				"Shadows::act(): Dungeon.level is null (Shadows.java:94)");
		}
		for (const spd::Ref<mobs::Mob>& m : Dungeon::level->mobs) {
			if (Dungeon::level->adjacent(m->pos, target->pos) &&
			    m->alignment != target->alignment) {
				detach();
				return true;
			}
		}
	} else {
		detach();
	}

	return true;
}

// Java (:110-112).
void Shadows::prolong() {
	left = 2.0f;
}

// Java (:114-117).
int32_t Shadows::icon() {
	return ui::BuffIndicator::SHADOWS;
}

// Java (:119-122).
float Shadows::iconFadePercent() {
	return 0.0f;
}

// Java (:124-127).
spd::String Shadows::desc() {
	return messages::Messages::get(messageClass(), "desc");
}

const char* Shadows::javaClassName() const {
	return kName;
}

bool Shadows::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Invisibility::isInstanceOf(javaClassName);
}

const messages::MessageClass* Shadows::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            Invisibility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Shadows", Shadows);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
