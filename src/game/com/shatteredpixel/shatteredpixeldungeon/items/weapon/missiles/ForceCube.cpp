// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.ForceCube (SPN v4.0.3), implementation. ForceCube.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ForceCube.h"

#include <cstddef>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SnipersMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ForceCube";
const char* const kTenguDartTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TenguDartTrap";
const char* const kSnipersMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SnipersMark";

// Java indexes Dungeon.level.pit[cell] directly; the port checks the index
// first so a bad cell is the same Java exception, not UB.
void requireCell(int32_t cell, const char* method) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Dungeon.level is null (Java NPE'd at Dungeon.level.pit, "
			"ForceCube.java)", method);
	}
	if (cell < 0 || cell >= Dungeon::level->length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the level (length %d; Java threw at "
			"Dungeon.level.pit, ForceCube.java)",
			method, cell, Dungeon::level->length());
	}
}

}  // namespace

// Java (:45-52). image_ is an unported asset id (see ForceCube.h); the rest
// of the block is real data.
ForceCube::ForceCube() {
	image_ = sprites::ItemSpriteSheet::FORCE_CUBE;
	tier = 5;
	baseUses = 5.0f;
	sticky = false;
}

// Java (:54-57): no hitsound, it never hits enemies directly.
void ForceCube::hitSound(float pitch) {
	(void)pitch;
}

// Java (:59-67): special rules, as throwing this onto empty space or
// yourself does trigger it.
float ForceCube::castDelay(actors::Char* user, int32_t cell) {
	requireCell(cell, "ForceCube::castDelay");
	if (!Dungeon::level->pit[static_cast<size_t>(cell)] &&
	    actors::Actor::findChar(cell) == nullptr) {
		return delayFactor(user);
	}
	return MissileWeapon::castDelay(user, cell);
}

// Java (:69-76): half damage to self and allies.
int ForceCube::proc(actors::Char* attacker, actors::Char* defender,
                    int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ForceCube::proc: attacker/defender is null (Java NPE'd at "
			"attacker.alignment, ForceCube.java:72)");
	}
	if (attacker->alignment == defender->alignment) {
		damage /= 2;
	}
	return MissileWeapon::proc(attacker, defender, damage);
}

// Java (:78-144).
void ForceCube::onThrow(int32_t cell) {
	requireCell(cell, "ForceCube::onThrow");
	levels::Level& level = *Dungeon::level;

	if (level.pit[static_cast<size_t>(cell)] &&
	    actors::Actor::findChar(cell) == nullptr) {
		MissileWeapon::onThrow(cell);
		return;
	}

	// Java (:85-88): keep the parent reference for things like IDing.
	const spd::Ref<MissileWeapon> parentTemp = parent;
	rangedHit(nullptr, cell);
	parent = parentTemp;
	level.pressCell(cell);

	spd::ArrayList<actors::Char*> targets;
	actors::Char* primaryTarget = nullptr;
	actors::Char* const centre = actors::Actor::findChar(cell);
	if (centre != nullptr) {
		primaryTarget = centre;
		targets.add(primaryTarget);
	}

	for (const int32_t i : com::watabou::utils::PathFinder::NEIGHBOURS8) {
		// Java: if (!(traps.get(cell+i) instanceof TenguDartTrap)) pressCell.
		const spd::Ref<levels::traps::Trap> trap = level.traps.get(cell + i);
		if (trap == nullptr || !trap->isInstanceOf(kTenguDartTrapName)) {
			level.pressCell(cell + i);
		}
		actors::Char* const ch = actors::Actor::findChar(cell + i);
		if (ch != nullptr) {
			targets.add(ch);
		}
	}

	if (Item::curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ForceCube::onThrow: curUser is null (Java NPE'd at "
			"curUser.pos, ForceCube.java:110)");
	}

	// furthest to closest, mainly for elastic
	targets.sort([&level](actors::Char* a, actors::Char* b) {
		// Java: Float.compare(trueDistance(b.pos, curUser.pos),
		//                      trueDistance(a.pos, curUser.pos)). Distances
		// are finite and non-negative, so Float.compare is the plain order.
		const float da = level.trueDistance(a->pos, Item::curUser->pos);
		const float db = level.trueDistance(b->pos, Item::curUser->pos);
		if (db < da) {
			return -1;
		}
		if (db > da) {
			return 1;
		}
		return 0;
	});

	for (actors::Char* const target : targets) {
		Item::curUser->shoot(target, this);
		if (target == Dungeon::hero.get() && !target->isAlive()) {
			// Java (:118-122).
			Badges::validateDeathFromFriendlyMagic();
			Dungeon::fail(spd::findClass(javaClassName()));
			utils::GLog::n(
				messages::Messages::get(messageClass(), "ondeath"));
		}
	}

	// if we're applying sniper's mark, prioritize giving it to the primary
	// target of the attack
	if (Item::curUser->subClass == actors::hero::HeroSubClass::SNIPER &&
	    primaryTarget != nullptr && primaryTarget->isActive()) {
		// Java (:123-141): an anonymous Actor at VFX_PRIO-1 hands the
		// primary target's id to the hero's SnipersMark on the next frame.
		class MarkActor : public actors::Actor {
		public:
			explicit MarkActor(const spd::Ref<actors::Char>& target)
				: target_(target) {
				actPriority_ = VFX_PRIO - 1;
			}

			spd::Ref<actors::Actor> self_;

			const char* javaClassName() const override {
				return "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
				       "missiles.ForceCube$MarkActor";
			}

		protected:
			bool act() override {
				if (Dungeon::hero != nullptr) {
					const spd::Ref<actors::buffs::Buff> buff =
						Dungeon::hero->buff(kSnipersMark);
					if (buff != nullptr && target_->isActive()) {
						static_cast<actors::buffs::SnipersMark*>(buff.get())
							->object = target_->id();
					}
				}
				actors::Actor::remove(self_);
				self_ = nullptr;
				return true;
			}

		private:
			spd::Ref<actors::Char> target_;
		};

		if (primaryTarget->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"ForceCube::onThrow: the primary target has no shared "
				"owner, so Java's actor reference cannot be held");
		}
		const spd::Ref<MarkActor> actor = spd::makeRef<MarkActor>(
			primaryTarget->shared_from_this());
		actor->self_ = actor;
		actors::Actor::add(actor);
	}

	// Java (:142-144): WandOfBlastWave.BlastWave.blast(cell) is the
	// visual-only ripple Image (unported), and
	// Sample.INSTANCE.play(Assets.Sounds.BLAST) is audio.
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ForceCube::javaClassName() const {
	return kName;
}

const messages::MessageClass* ForceCube::staticMessageClass() {
	static const messages::MessageClass kForceCubeClass{
		kName, MissileWeapon::staticMessageClass()};
	return &kForceCubeClass;
}

const messages::MessageClass* ForceCube::messageClass() const {
	return staticMessageClass();
}

bool ForceCube::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ForceCube",
	ForceCube);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
