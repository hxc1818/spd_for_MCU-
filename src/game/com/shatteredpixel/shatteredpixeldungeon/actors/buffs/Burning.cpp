// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Burning (SPN v4.0.3), implementation. Burning.h owns the port's scope and
// its guarded gaps.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"

#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/ChargrilledMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

// The classes Burning.java names. Unported ones stay dotted names so the
// representable checks (isInstanceOf, buff(name)) work the day their port
// lands, without this file changing.
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kThief =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBrimstone =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kMysteryMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kFrozenCarpaccio =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio";
const char* const kTimekeepersHourglassTimeStasis =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeStasis";
const char* const kTimeStasis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.TimeStasis";
const char* const kVaultLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel";

const char* const LEFT = "left";
const char* const ACTED = "acted";
const char* const BURN = "burnIncrement";
const char* const NEXT_DMG = "next_dmg";

// Java dereferences Dungeon.level directly (NPE when null). Keep that failure
// loud instead of dereferencing a null Ref, the Ooze/Fire rule.
levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; C++ would be UB.
bool flagAt(const watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

bool hasJavaClass(const Char& ch, const char* javaName) {
	return std::strcmp(ch.javaClassName(), javaName) == 0;
}

// VaultLevel is unported, so no level can currently be an instance of it.
// Comparing the binary name keeps the Java check in place for the day it is.
bool isVaultLevel(const levels::Level& level) {
	return std::strcmp(level.javaClassName(), kVaultLevel) == 0;
}

// Java's `this` for a Char is a GC reference; the port's ownership contract
// makes it a Ref (Chill::attachTo uses the same helper shape).
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::detach needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// The registry entry Fire is registered under (Fire.cpp). Null would mean the
// registry lost it, which is a wiring bug, not a game state.
const spd::Class* fireClass() {
	const spd::Class* const cls = spd::findClass(kFire);
	if (cls == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Burning::act: Fire is not registered; cannot seed the fire blob");
	}
	return cls;
}

// Fire is named here only as a string (findClass) and through the Class* that
// Blob::seed/volumeAt take, so this TU would otherwise reference no
// out-of-line Fire symbol. A static library then drops Fire.cpp.obj and its
// SPD_REGISTER_CLASS initializer never runs, which is exactly the
// IllegalStateException fireClass() throws ("Fire is not registered"). This
// never-called thunk supplies the missing reference: constructing a Fire
// names Fire::Fire() and its vtable. The volatile read in act() stops the
// optimiser from discarding it -- GrippingTrap's kLinkCripple pattern.
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};

// Barrier has the same shape below: Buff::affect takes its dotted name and
// the result is only used through virtual calls (shielding/incShield), so no
// out-of-line Barrier symbol would be referenced and Barrier.cpp.obj could be
// dropped. Constructing one in a never-called thunk keeps its registration.
spd::Ref<Barrier> (*volatile const kLinkBarrier)() = []() {
	return spd::makeRef<Barrier>();
};

// Java (:125-146): the hero-inventory burn.
void burnHeroItems(hero::Hero& heroChar,
                   const messages::MessageClass* msgClass) {
	std::vector<spd::Ref<items::Item>> burnable;
	// does not reach inside of containers
	if (!heroChar.belongings.lostInventory()) {
		for (const spd::Ref<items::Item>& i :
		     heroChar.belongings.backpack.items) {
			if (i == nullptr) continue;  // Java lists never hold null
			if (!i->unique &&
			    (i->isInstanceOf(kScroll) ||
			     i->isInstanceOf(kMysteryMeat) ||
			     i->isInstanceOf(kFrozenCarpaccio))) {
				burnable.push_back(i);
			}
		}
	}

	if (!burnable.empty()) {
		const spd::Ref<items::Item>* const picked = Random::element(burnable);
		const spd::Ref<items::Item> toBurn =
			(*picked)->detach(&heroChar.belongings.backpack);
		if (toBurn != nullptr) {
			utils::GLog::w(messages::Messages::capitalize(
				messages::Messages::get(msgClass, "burnsup", toBurn->title())));
			if (toBurn->isInstanceOf(kMysteryMeat) ||
			    toBurn->isInstanceOf(kFrozenCarpaccio)) {
				const spd::Ref<items::food::ChargrilledMeat> steak =
					spd::makeRef<items::food::ChargrilledMeat>();
				if (!steak->collect(&heroChar.belongings.backpack)) {
					const spd::Ref<items::Heap> dropped =
						Dungeon::level->drop(steak, heroChar.pos);
					if (dropped != nullptr && dropped->sprite != nullptr) {
						dropped->sprite->drop();
					}
				}
			}
		}
		items::Heap::burnFX(heroChar.pos);
	}
}

}  // namespace

// Java's instance initializer (:66-69).
Burning::Burning() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:71-87).
void Burning::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEFT, left);
	bundle.putBool(ACTED, acted);
	bundle.putInt(BURN, burnIncrement);
	bundle.putInt(NEXT_DMG, nextHit);
}

void Burning::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getFloat(LEFT);
	acted = bundle.getBoolean(ACTED);
	burnIncrement = bundle.getInt(BURN);
	nextHit = bundle.getInt(NEXT_DMG);
}

// Java (:89-94): remove Chill FIRST, then the normal attach.
bool Burning::attachTo(Char& target) {
	Buff::detach(requireCharRef(target, "Burning::attachTo"), kChill);
	return Buff::attachTo(target);
}

// Java (:96-186).
bool Burning::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Burning::act: target is null (Java NPE'd at "
			"target.pos, Burning.java:99)");
	}
	levels::Level& level = requireLevel("Burning::act");

	if (acted && flagAt(level.water, target->pos, "Burning::act(water)") &&
	    !target->flying) {
		detach();
	} else if (target->isAlive() && !target->isImmune(*this)) {
		acted = true;
		if (nextHit == 0) {
			nextHit = Random::NormalIntRange(
				1, 3 + Dungeon::scalingDepth() / 4);
		}
		const int32_t damage = nextHit;
		nextHit =
			Random::NormalIntRange(1, 3 + Dungeon::scalingDepth() / 4);
		Buff::detach(requireCharRef(*target, "Burning::act"), kChill);

		if (hasJavaClass(*target, kHero) &&
		    target->buff(kTimekeepersHourglassTimeStasis) == nullptr &&
		    target->buff(kTimeStasis) == nullptr) {
			hero::Hero& heroChar = static_cast<hero::Hero&>(*target);

			heroChar.damage(damage, *this);
			burnIncrement++;

			// at 4+ turns, there is a (turns-3)/3 chance an item burns
			// ...except in the vault level, where the player cannot access
			// the scroll holder there. The draw happens exactly like Java's
			// short-circuit.
			if (Random::Int(3) < (burnIncrement - 3) &&
			    !isVaultLevel(level)) {
				burnIncrement = 0;
				burnHeroItems(heroChar, messageClass());
			}
		} else {
			target->damage(damage, *this);
		}

		if (hasJavaClass(*target, kThief)) {
			mobs::Thief& thief = static_cast<mobs::Thief&>(*target);
			if (thief.item != nullptr) {
				if (!thief.item->unique &&
				    thief.item->isInstanceOf(kScroll)) {
					if (target->sprite != nullptr) {
						if (watabou::noosa::particles::Emitter* const e =
						        target->sprite->emitter()) {
							e->burst(effects::particles::ElmoParticle::FACTORY,
							         6);
						}
					}
					thief.item = nullptr;
				} else if (thief.item->isInstanceOf(kMysteryMeat)) {
					if (target->sprite != nullptr) {
						if (watabou::noosa::particles::Emitter* const e =
						        target->sprite->emitter()) {
							e->burst(effects::particles::ElmoParticle::FACTORY,
							         6);
						}
					}
					thief.item = spd::makeRef<items::food::ChargrilledMeat>();
				}
			}
		}
	} else {
		detach();
	}

	// Java (:171-173): re-ignite the cell. GameScene.add(Blob) is Actor.add
	// plus the blob sprite; the actor half is ported and the sprite half is
	// guarded when a scene exists (the headless build has none).
	if (flagAt(level.flamable, target->pos, "Burning::act(flamable)") &&
	    blobs::Blob::volumeAt(target->pos, fireClass()) == 0) {
		const spd::Ref<blobs::Blob> gas =
			blobs::Blob::seed(target->pos, 4, fireClass());
		scenes::GameScene::add(gas);
		// Linker anchor, not a call: see kLinkFire. The volatile load is
		// what keeps Fire.cpp.obj (and its registration) in the link.
		(void)kLinkFire;
	}

	spend(TICK);
	left -= TICK;

	if (left <= 0.0f ||
	    (flagAt(level.water, target->pos, "Burning::act(water)") &&
	     !target->flying)) {
		detach();
	}
	target->needsIncomingDOTUpdate = true;

	return true;
}

// Java (:188-192).
void Burning::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Burning::detach: target is null (Java NPE'd at "
			"target.needsIncomingDOTUpdate, Burning.java:190)");
	}
	target->needsIncomingDOTUpdate = true;
	Buff::detach();
}

// Java (:194-196).
void Burning::reignite(Char& ch) {
	reignite(ch, DURATION);
}

// Java (:198-219).
void Burning::reignite(Char& ch, float duration) {
	if (ch.isImmune(*this)) {
		if (ch.glyphLevel(kBrimstone) >= 0) {
			// generate avg of 1 shield per turn per 50% boost, to a max of
			// 4x boost
			const float shieldChance =
				2.0f * (items::armor::Armor::Glyph::
				            genericProcChanceMultiplier(ch) -
				        1.0f);
			const int shieldCap = spd::Math::round(shieldChance * 4.0f);
			int shieldGain = spd::Math::toInt(shieldChance);
			if (Random::Float() < std::fmod(shieldChance, 1.0f)) {
				shieldGain++;
			}
			if (shieldCap > 0 && shieldGain > 0) {
				const spd::Ref<Barrier> barrier = Buff::affect<Barrier>(
					requireCharRef(ch, "Burning::reignite"), kBarrier);
				if (barrier->shielding() < shieldCap) {
					barrier->incShield(spd::Math::min(
						shieldGain,
						shieldCap - barrier->shielding()));
				}
				// Linker anchor, not a call: see kLinkBarrier.
				(void)kLinkBarrier;
			}
		}
	}
	if (left < duration) {
		left = duration;
		ch.needsIncomingDOTUpdate = true;
	}
	acted = false;
}

// Java (:221-224).
void Burning::extend(float duration) {
	left += duration;
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:226-229).
int32_t Burning::icon() {
	return ui::BuffIndicator::FIRE;
}

// Java (:231-234).
float Burning::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - left) / DURATION);
}

// Java (:236-239): Integer.toString((int)left).
spd::String Burning::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(left)));
}

// Java (:241-245): add/remove CharSprite.State.BURNING. CharSprite is
// unported; with the headless null sprite the framework never calls this, and
// a direct call with a real sprite refuses loudly.
void Burning::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(sprites::CharSprite::State::BURNING);
	} else {
		target->sprite->remove(sprites::CharSprite::State::BURNING);
	}
}

// Java (:247-250).
spd::String Burning::desc() {
	return messages::Messages::get(messageClass(), "desc",
	                               dispTurns(left));
}

// Java (:252-259): the Hero.Doom body.
void Burning::onDeath() {
	Badges::validateDeathFromFire();
	Dungeon::fail(spd::findClass(javaClassName()));
	utils::GLog::n(messages::Messages::get(messageClass(), "ondeath"));
}

// Java (:261-268).
int32_t Burning::totalIncomingDMG() {
	if (nextHit == 0) {
		nextHit =
			Random::NormalIntRange(1, 3 + Dungeon::scalingDepth() / 4);
	}
	const float avgDmg = 2.0f + Dungeon::scalingDepth() / 8.0f;
	const double total =
		static_cast<double>(nextHit) +
		spd::Math::ceil(static_cast<double>(left - 1.0f)) *
			static_cast<double>(avgDmg);
	return static_cast<int32_t>(spd::Math::round(total));
}

const char* Burning::javaClassName() const {
	return kName;
}

bool Burning::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Burning::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning", Burning);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
