// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Annoying (SPN v4.0.3), implementation. Annoying.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Annoying.h"

#include <string>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace curses {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Annoying";

}  // namespace

// Java (:49-70).
int Annoying::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	(void)weapon;
	(void)defender;

	const float procChance =
		1 / 20.0f * procChanceMultiplier(attacker);
	if (spd::game::com::watabou::utils::Random::Float() < procChance) {
		if (Dungeon::level == nullptr) {
			// Java dereferences Dungeon.level directly.
			spd::throwJavaException(
				"NullPointerException",
				"Annoying::proc: Dungeon.level is null (Java NPE'd at "
				"Dungeon.level.mobs)");
		}

		// Java: for (Mob mob : Dungeon.level.mobs.toArray(new Mob[0]))
		//           mob.beckon(attacker.pos); -- the copy is Java's
		// toArray, so beckon may mutate the level's set while we walk it.
		const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
			Dungeon::level->mobs.toArray();
		for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
			mob->beckon(attacker.pos);
		}

		// Java: attacker.sprite.centerEmitter().start(Speck...);
		//       Sample.INSTANCE.play(Assets.Sounds.MIMIC); -- VFX/audio.

		actors::buffs::Invisibility::dispel();

		// Java: if (Random.Int(33) != 0)
		//           GLog.n(Messages.get(this, "msg_" + Random.IntRange(1, 10)));
		//       else
		//           GLog.n(Messages.get(this, "msg_" + Random.IntRange(11, 13)));
		// GLog is unported: the draws (and the pure Messages lookup) are
		// kept, the text is discarded.
		int msgIndex;
		if (spd::game::com::watabou::utils::Random::Int(33) != 0) {
			msgIndex = spd::game::com::watabou::utils::Random::IntRange(1, 10);
		} else {
			msgIndex = spd::game::com::watabou::utils::Random::IntRange(11, 13);
		}
		(void)messages::Messages::get(
			messageClass(),
			spd::String("msg_") + spd::String(std::to_string(msgIndex)));
	}

	return damage;
}

// Java (:73-75).
bool Annoying::curse() {
	return true;
}

const char* Annoying::javaClassName() const {
	return kName;
}

const messages::MessageClass* Annoying::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Annoying",
	Annoying);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
