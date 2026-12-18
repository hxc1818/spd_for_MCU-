// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm
// (SPN v4.0.3), implementation. Chasm.h owns the scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Chasm.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace features {

namespace {

const char* const kChasmName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm";
const char* const kFallingName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm$Falling";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kHazardAssistTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// The class token Bleeding::set stores as its source. Java passed
// Chasm.class; Chasm is not a Bundlable, so it has no registry entry -- the
// token keeps its name and a null factory (only the name is ever read).
const spd::Class kChasmClass{kChasmName, nullptr};

// Messages.get(Chasm.class, ...): Java's class chain is Chasm -> Object.
const messages::MessageClass kObjectMessageClass{"java.lang.Object", nullptr};
const messages::MessageClass kChasmMessageClass{kChasmName,
                                               &kObjectMessageClass};

// Loud refusal for a dependency that has no port yet (the Trap.cpp policy):
// a silent skip would act on missing state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Static-archive linkage: these classes are referenced only through the
// Buff::affect/prolong templates and dotted names, so an explicit thunk keeps
// their object files (and SPD_REGISTER_CLASS initialisers) linked in.
spd::Ref<actors::buffs::Bleeding> (*volatile const kLinkBleeding)() = []() {
	return spd::makeRef<actors::buffs::Bleeding>();
};
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};
spd::Ref<traps::Trap::HazardAssistTracker> (*volatile const
	kLinkHazardAssistTracker)() = []() {
	return spd::makeRef<traps::Trap::HazardAssistTracker>();
};

}  // namespace

// Java: public static boolean jumpConfirmed = false; (:54)
bool Chasm::jumpConfirmed = false;

// Java's fall damage passes `new Chasm()` as the cause; this shared stateless
// instance is the port's stand-in for it.
Chasm& Chasm::doomCause() {
	static Chasm instance;
	return instance;
}

// Java: @Override public void onDeath() (:123-129).
void Chasm::onDeath() {
	Badges::validateDeathFromFalling();
	Dungeon::fail(&kChasmClass);
	utils::GLog::n(messages::Messages::get(&kChasmMessageClass, "ondeath"));
}

// Java: public static void heroJump(final Hero hero) (:57-97)
void Chasm::heroJump(const spd::Ref<actors::hero::Hero>& hero) {
	(void)hero;
	// Java stores hero.pos, then shows a WndOptions on the render thread and
	// resumes the hero when index 0 is picked. WndOptions/GameScene.show are
	// unported, so the whole interaction refuses.
	unportedMethod("Chasm::heroJump",
	               "WndOptions, GameScene::show and the render-thread callback");
}

// Java: public static void heroFall(int pos) (:99-121)
void Chasm::heroFall(int pos) {
	// Java: jumpConfirmed = false;
	jumpConfirmed = false;

	// Java: Sample.INSTANCE.play(Assets.Sounds.FALLING); -- audio only, so a
	// documented no-op in the headless port (the Trap::trigger policy).
	(void)pos;

	// Java: Level.beforeTransition(); -- Level::beforeTransition is still a
	// loud stub in this tree, so calling it would abort before Chasm's own
	// logic runs. A future Level port must call it here.

	const spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
	if (!hero) {
		spd::throwJavaException(
			"NullPointerException",
			"Chasm::heroFall: Dungeon.hero is null (Java NPEs at "
			"Dungeon.hero.isAlive(), Chasm.java:107)");
	}

	if (hero->isAlive()) {
		// Java: Dungeon.hero.interrupt(); (:108) -- ported.
		hero->interrupt();
		// Java: InterlevelScene.mode = Mode.FALL; the WeakFloorRoom check sets
		// fallIntoPit and removes the DISTANT_WELL landmark; then
		// Game.switchScene(InterlevelScene.class) (:109-117).
		unportedMethod("Chasm::heroFall",
		               "InterlevelScene (mode/fallIntoPit/switchScene), "
		               "WeakFloorRoom, Notes::remove and Level::beforeTransition");
	} else {
		// Java: Dungeon.hero.sprite.visible = false; (:119) -- the headless
		// port has no sprite, and a non-null one cannot be represented.
		actors::Char& constHero = *hero;
		if (constHero.sprite != nullptr) {
			unportedMethod("Chasm::heroFall", "CharSprite::visible");
		}
	}
}

// Java: public static void heroLand() (:131-152)
void Chasm::heroLand() {
	const spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
	if (!hero) {
		spd::throwJavaException(
			"NullPointerException",
			"Chasm::heroLand: Dungeon.hero is null (Java NPEs at hero.buff, "
			"Chasm.java:135)");
	}

	(void)kLinkBleeding;
	(void)kLinkCripple;

	// Java: ElixirOfFeatherFall.FeatherBuff b =
	//           hero.buff(FeatherBuff.class);
	//       if (b != null) { sprite burst; b.processFall(); return; }
	// (:135-141). ElixirOfFeatherFall is unported, so such a buff can never
	// exist here and Java's branch is unreachable; a future port must add it.

	// Java: PixelScene.shake(4, 1f); (:143) -- ported.
	scenes::PixelScene::shake(4.0f, 1.0f);

	// Java: Dungeon.level.occupyCell(hero); (:145)
	Level* const level = Dungeon::level.get();
	if (level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Chasm::heroLand: Dungeon.level is null (Java NPEs at "
			"Dungeon.level.occupyCell, Chasm.java:145)");
	}
	level->occupyCell(*hero);

	// Java: Buff.prolong(hero, Cripple.class, Cripple.DURATION); (:146)
	actors::buffs::Buff::prolong<actors::buffs::Cripple>(
		hero, kCrippleName, actors::buffs::Cripple::DURATION);

	// Java: Buff.affect(hero, Bleeding.class).set(
	//           Math.round(HT / (6f + (6f * (HP / (float)HT)))), Chasm.class);
	// (:150) -- the lower the HP, the more bleed and the less upfront damage.
	const float bleedLevel = std::round(
		static_cast<float>(hero->HT) /
		(6.0f + (6.0f * (static_cast<float>(hero->HP) /
		                static_cast<float>(hero->HT)))));
	actors::buffs::Buff::affect<actors::buffs::Bleeding>(hero, kBleedingName)
		->set(bleedLevel, &kChasmClass);

	// Java: hero.damage(Math.max(hero.HP / 2,
	//                           Random.NormalIntRange(hero.HP / 2, hero.HT / 4)),
	//                   new Chasm()); (:151)
	hero->damage(
		std::max<int32_t>(hero->HP / 2,
		                  spd::game::com::watabou::utils::Random::NormalIntRange(
			                  hero->HP / 2, hero->HT / 4)),
		actors::Char::DamageSource(kChasmName));
}

// Java: public static void mobFall(Mob mob) (:154-161)
void Chasm::mobFall(const spd::Ref<actors::mobs::Mob>& mob) {
	if (!mob) {
		spd::throwJavaException(
			"NullPointerException",
			"Chasm::mobFall: mob is null (Java NPEs at mob.isAlive, "
			"Chasm.java:155)");
	}

	(void)kLinkHazardAssistTracker;

	if (mob->isAlive()) {
		// Java: Buff.prolong(mob, Trap.HazardAssistTracker.class,
		//                     Trap.HazardAssistTracker.DURATION); (:156)
		actors::buffs::Buff::prolong<traps::Trap::HazardAssistTracker>(
			mob, kHazardAssistTrackerName,
			traps::Trap::HazardAssistTracker::DURATION);
		// Java: mob.die(Chasm.class); (:157). The Chasm cause lets Char::die()
		// skip the sprite death (Java's `if (src != Chasm.class)`); Mob::die()
		// hides the overload, so the call goes through the Char base.
		static_cast<actors::Char&>(*mob).die(
			actors::Char::DamageSource(kChasmName));
	}

	// Java: if (mob.sprite != null) ((MobSprite)mob.sprite).fall(); (:160)
	// -- the explicit fall after the (skipped) sprite death. The Java cast is
	// MobSprite; asMobSprite() is the -fno-rtti identity test, and a non-mob
	// sprite cannot exist for a mob in the Java tree, so a null answer is
	// treated like Char::die()'s (skip, documented) rather than a crash.
	actors::Char& constMob = *mob;
	if (constMob.sprite != nullptr) {
		actors::sprites::MobSprite* const mobSprite =
			actors::sprites::MobSprite::asMobSprite(constMob.sprite);
		if (mobSprite != nullptr) {
			mobSprite->fall();
		}
	}
}

// Java: public static class Falling extends Buff (:163-175)
Chasm::Falling::Falling() {
	// Java's instance initializer: actPriority = VFX_PRIO;
	actPriority_ = VFX_PRIO;
}

bool Chasm::Falling::act() {
	// Java: heroLand(); detach(); return true;
	heroLand();
	detach();
	return true;
}

const char* Chasm::Falling::javaClassName() const {
	return kFallingName;
}

bool Chasm::Falling::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFallingName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Chasm::Falling::messageClass() const {
	static const messages::MessageClass kChain{
		kFallingName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kFallingRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm$"
	"Falling",
	Chasm::Falling);

}  // namespace

}  // namespace features
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
