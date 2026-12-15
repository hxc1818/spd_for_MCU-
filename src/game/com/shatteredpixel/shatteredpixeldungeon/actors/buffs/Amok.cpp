// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Amok (SPN v4.0.3), implementation. Amok.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";

}  // namespace

// Java's instance initializer (:31-34).
Amok::Amok() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:41-58): an ENEMY target's enemy-to-enemy aggro is reset before the
// normal detach.
void Amok::detach() {
	if (target == nullptr) {
		// Java dereferences target.isAlive() unconditionally.
		spd::throwJavaException(
			"NullPointerException",
			"Amok::detach(): target is null (Amok.java:44)");
	}

	if (target->isAlive() && target->alignment == Char::Alignment::ENEMY) {
		if (!Dungeon::level) {
			// Java: Dungeon.level.mobs -- NPE when there is no level.
			spd::throwJavaException(
				"NullPointerException",
				"Amok::detach(): Dungeon.level is null (Amok.java:46)");
		}
		for (const spd::Ref<mobs::Mob>& m : Dungeon::level->mobs) {
			if (m->alignment == Char::Alignment::ENEMY &&
			    m->isTargeting(target)) {
				m->aggro(nullptr);
			}
			// Java: if (target instanceof Mob && ((Mob) target)
			//       .isTargeting(m)) ((Mob) target).aggro(null);
			if (target->asHero() == nullptr &&
			    static_cast<mobs::Mob*>(target)->isTargeting(m.get())) {
				static_cast<mobs::Mob*>(target)->aggro(nullptr);
			}
		}
	}

	FlavourBuff::detach();
}

// Java (:36-39).
int32_t Amok::icon() {
	return ui::BuffIndicator::AMOK;
}

const char* Amok::javaClassName() const {
	return kName;
}

bool Amok::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Amok::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok", Amok);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
