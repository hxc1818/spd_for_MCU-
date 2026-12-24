// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Honeypot
// (SPN v4.0.3), implementation. Honeypot.h owns the port's scope and the stub
// policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bee.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot";
const char* const kShatteredPotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot";
const char* const kBeeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";

// Linker anchor (the static-archive rule): Bee is also constructed directly
// below, but the anchor keeps the dependency explicit and survives a future
// registry-based spawn. Never called.
spd::Ref<actors::mobs::Bee> (*volatile const kLinkBee)() = []() {
	return spd::makeRef<actors::mobs::Bee>();
};

// Dungeon.level for direct dereferences: Java NPEs on null, the port refuses
// loudly instead of touching a null Ref.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java's boolean[] read (heroFOV/pit/solid). An out-of-range cell is Java's
// ArrayIndexOutOfBoundsException; a null array has no C++ equivalent here
// (BoolArray is a value), so only the bounds case is checked.
bool boolAt(const BoolArray& array, int32_t index, const char* where) {
	if (index < 0 ||
	    static_cast<std::size_t>(index) >= array.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: index %d outside the %d-cell array", where, index,
			static_cast<int>(array.size()));
	}
	return array[static_cast<std::size_t>(index)] != 0;
}

}  // namespace

// Java's instance initializer (:46-53). `image = ItemSpriteSheet.HONEYPOT` is
// an unported asset id, so image_ keeps the base default.
Honeypot::Honeypot() {
	image_ = sprites::ItemSpriteSheet::HONEYPOT;
	defaultAction_ = spd::String(AC_THROW);
	usesTargeting = true;
	stackable = true;
}

// Java (:55-60).
spd::ArrayList<spd::String> Honeypot::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_SHATTER));
	return actions;
}

// Java (:62-85).
void Honeypot::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_SHATTER)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Honeypot::execute(SHATTER): hero is null (Java NPE'd at "
				"hero.sprite, Honeypot.java:69)");
		}
		// Java: hero.sprite.zap(hero.pos); -- the sprite is null only in the
		// headless world.
		if (hero->sprite != nullptr) {
			hero->sprite->zap(hero->pos);
		}

		detach(&hero->belongings.backpack);
		journal::Catalog::countUse(spd::findClass(javaClassName()));

		const spd::Ref<Item> item = shatter(hero, hero->pos);
		if (!item->collect()) {
			levels::Level& level = levelOrThrow("Honeypot::execute(SHATTER)");
			level.drop(item, hero->pos);
			if (item->isInstanceOf(kShatteredPotName)) {
				static_cast<ShatteredPot*>(item.get())
					->dropPot(hero, hero->pos);
			}
		}

		hero->next();
	}
}

// Java (:87-95).
void Honeypot::onThrow(int32_t cell) {
	levels::Level& level = levelOrThrow("Honeypot::onThrow()");
	if (boolAt(level.pit, cell, "Honeypot::onThrow()")) {
		Item::onThrow(cell);
	} else {
		// Java: Catalog.countUse(getClass());
		//       Dungeon.level.drop(shatter(null, cell), cell);
		journal::Catalog::countUse(spd::findClass(javaClassName()));
		level.drop(shatter(nullptr, cell), cell);
	}
}

// Java (:97-136).
spd::Ref<Item> Honeypot::shatter(actors::Char* owner, int32_t pos) {
	// Linker anchor, not a call: see kLinkBee.
	(void)kLinkBee;

	levels::Level& level = levelOrThrow("Honeypot::shatter()");

	// Java: if (Dungeon.level.heroFOV[pos]) { Sample...; Splash.at(...); }
	// Audio and particle VFX only: no headless state.
	if (boolAt(level.heroFOV, pos, "Honeypot::shatter()")) {
		// Sample.INSTANCE.play(Assets.Sounds.SHATTER);
		// Splash.at(pos, 0xffd500, 5);
	}

	int32_t newPos = pos;
	if (actors::Actor::findChar(pos) != nullptr) {
		std::vector<int32_t> candidates;
		for (const int32_t n : PathFinder::NEIGHBOURS4) {
			const int32_t c = pos + n;
			if (!boolAt(level.solid, c, "Honeypot::shatter()") &&
			    actors::Actor::findChar(c) == nullptr) {
				candidates.push_back(c);
			}
		}
		newPos = !candidates.empty() ? *Random::element(candidates) : -1;
	}

	if (newPos != -1) {
		const spd::Ref<actors::mobs::Bee> bee =
			spd::makeRef<actors::mobs::Bee>();
		bee->spawn(Dungeon::scalingDepth());
		bee->setPotInfo(pos, owner);
		bee->HP = bee->HT;
		bee->pos = newPos;

		// Java: GameScene.add(bee); (:125). GameScene::add(Mob) is not in the
		// M1 GameScene port, so its body is reproduced here exactly as
		// FlockTrap.cpp does (GameScene.java:1176-1185):
		//   Dungeon.level.mobs.add(mob);
		//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
		//   if (scene != null) {
		//       scene.addMobSprite(mob);
		//       Actor.addDelayed(mob, delay);
		//       mob.spendToWhole();
		//   }
		level.mobs.add(bee);
		const float delay =
			static_cast<float>(std::ceil(
				static_cast<double>(actors::Actor::now()))) -
			actors::Actor::now();
		if (scenes::GameScene::scene != nullptr) {
			// scene.addMobSprite(bee) -- rendering only; the scheduler half
			// below is what game logic needs.
			actors::Actor::addDelayed(bee, delay);
			bee->spendToWhole();
		}

		if (newPos != pos) {
			// Java: Actor.add(new Pushing(bee, pos, newPos)); (:126).
			// Pushing is a sprite-tween Actor (effects/Pushing.java): it
			// animates the sprite and carries no gameplay state, so it is
			// skipped headless.
		}

		// Java: bee.sprite.alpha(0);
		//       bee.sprite.parent.add(new AlphaTweener(bee.sprite, 1, 0.15f));
		//       Sample.INSTANCE.play(Assets.Sounds.BEE); (:128-131)
		// Sprite and audio only.

		return spd::makeRef<ShatteredPot>();
	} else {
		// Java: return this; -- the pot is not shattered.
		return selfRef();
	}
}

// Java (:138-141).
bool Honeypot::isUpgradable() {
	return false;
}

// Java (:143-146).
bool Honeypot::isIdentified() {
	return true;
}

// Java (:148-151).
int Honeypot::value() {
	return 30 * quantity();
}

const char* Honeypot::javaClassName() const {
	return kName;
}

const messages::MessageClass* Honeypot::staticMessageClass() {
	static const messages::MessageClass kHoneypotClass{
		kName, Item::staticMessageClass()};
	return &kHoneypotClass;
}

const messages::MessageClass* Honeypot::messageClass() const {
	return staticMessageClass();
}

bool Honeypot::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// ShatteredPot (:153-256).
// ---------------------------------------------------------------------------

// Java's instance initializer (:156-159). `image = ItemSpriteSheet.SHATTPOT`
// is an unported asset id.
Honeypot::ShatteredPot::ShatteredPot() {
	image_ = sprites::ItemSpriteSheet::SHATTPOT;
	stackable = true;
}

// Java (:161-169).
bool Honeypot::ShatteredPot::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (Item::doPickUp(hero, pos)) {
		pickupPot(hero);
		return true;
	} else {
		return false;
	}
}

// Java (:171-175).
void Honeypot::ShatteredPot::doDrop(actors::hero::Hero* hero) {
	Item::doDrop(hero);
	dropPot(hero, hero->pos);
}

// Java (:177-181).
void Honeypot::ShatteredPot::onThrow(int32_t cell) {
	Item::onThrow(cell);
	dropPot(curUser, cell);
}

// Java (:183-187).
void Honeypot::ShatteredPot::pickupPot(actors::Char* holder) {
	if (holder == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ShatteredPot::pickupPot: holder is null (Java NPE'd at "
			"holder.pos, Honeypot.java:184)");
	}
	for (const spd::Ref<actors::mobs::Bee>& bee : findBees(holder->pos)) {
		updateBee(bee, -1, holder);
	}
}

// Java (:189-193).
void Honeypot::ShatteredPot::dropPot(actors::Char* holder, int32_t dropPos) {
	for (const spd::Ref<actors::mobs::Bee>& bee : findBees(holder)) {
		updateBee(bee, dropPos, nullptr);
	}
}

// Java (:195-199).
void Honeypot::ShatteredPot::movePot(int32_t oldpos, int32_t movePos) {
	for (const spd::Ref<actors::mobs::Bee>& bee : findBees(oldpos)) {
		updateBee(bee, movePos, nullptr);
	}
}

// Java (:201-205).
void Honeypot::ShatteredPot::destroyPot(int32_t potPos) {
	for (const spd::Ref<actors::mobs::Bee>& bee : findBees(potPos)) {
		updateBee(bee, -1, nullptr);
	}
}

// Java (:207-210).
void Honeypot::ShatteredPot::updateBee(
	const spd::Ref<actors::mobs::Bee>& bee, int32_t cell,
	actors::Char* holder) {
	if (bee != nullptr &&
	    bee->alignment == actors::Char::Alignment::ENEMY) {
		bee->setPotInfo(cell, holder);
	}
}

// Java (:212-225).
spd::ArrayList<spd::Ref<actors::mobs::Bee>>
Honeypot::ShatteredPot::findBees(int32_t potPos) {
	spd::ArrayList<spd::Ref<actors::mobs::Bee>> bees;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const c = a->asChar();
		if (c == nullptr) {
			continue;
		}
		// Java: c instanceof Bee. -fno-rtti: the exact JVM binary class name
		// is the class identity (Bee has no subclasses in the game).
		if (std::strcmp(c->javaClassName(), kBeeName) != 0) {
			continue;
		}
		const spd::Ref<actors::mobs::Bee> bee =
			std::static_pointer_cast<actors::mobs::Bee>(a);
		if (bee->potPos() == potPos) {
			bees.add(bee);
			if (bees.size() >= quantity()) {
				break;
			}
		}
	}
	return bees;
}

// Java (:227-240).
spd::ArrayList<spd::Ref<actors::mobs::Bee>>
Honeypot::ShatteredPot::findBees(actors::Char* potHolder) {
	if (potHolder == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ShatteredPot::findBees: potHolder is null (Java NPE'd at "
			"potHolder.id(), Honeypot.java:231)");
	}
	spd::ArrayList<spd::Ref<actors::mobs::Bee>> bees;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const c = a->asChar();
		if (c == nullptr) {
			continue;
		}
		if (std::strcmp(c->javaClassName(), kBeeName) != 0) {
			continue;
		}
		const spd::Ref<actors::mobs::Bee> bee =
			std::static_pointer_cast<actors::mobs::Bee>(a);
		if (bee->potHolderID() == potHolder->id()) {
			bees.add(bee);
			if (bees.size() >= quantity()) {
				break;
			}
		}
	}
	return bees;
}

// Java (:242-245).
bool Honeypot::ShatteredPot::isUpgradable() {
	return false;
}

// Java (:247-250).
bool Honeypot::ShatteredPot::isIdentified() {
	return true;
}

// Java (:252-255).
int Honeypot::ShatteredPot::value() {
	return 5 * quantity();
}

const char* Honeypot::ShatteredPot::javaClassName() const {
	return kShatteredPotName;
}

const messages::MessageClass* Honeypot::ShatteredPot::staticMessageClass() {
	static const messages::MessageClass kShatteredPotClass{
		kShatteredPotName, Item::staticMessageClass()};
	return &kShatteredPotClass;
}

const messages::MessageClass*
Honeypot::ShatteredPot::messageClass() const {
	return staticMessageClass();
}

bool Honeypot::ShatteredPot::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kShatteredPotName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredHoneypot = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot", Honeypot);

const bool kRegisteredShatteredPot = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot",
	Honeypot::ShatteredPot);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
