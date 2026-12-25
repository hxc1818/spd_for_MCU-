// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ShieldBuff (SPN v4.0.3), implementation. ShieldBuff.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ShieldBuff";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const SHIELDING = "shielding";

}  // namespace

// Java (:34-41): a successful attach invalidates Char's shield cache.
bool ShieldBuff::attachTo(Char& target) {
	if (Buff::attachTo(target)) {
		target.needsShieldUpdate = true;
		return true;
	}
	return false;
}

// Java (:43-47): detach invalidates the cache too. Java dereferences target
// unconditionally; Buff::detach() already refuses a null target loudly.
void ShieldBuff::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ShieldBuff::detach() with a null target (Java dereferenced "
			"target.needsShieldUpdate, ShieldBuff.java:44)");
	}
	target->needsShieldUpdate = true;
	Buff::detach();
}

// Java (:49-51).
int ShieldBuff::shielding() {
	return shielding_;
}

// Java (:53-62). setShield only ever RAISES the shield.
void ShieldBuff::setShield(int shield) {
	if (shielding_ <= shield) {
		shielding_ = shield;
	}
	if (target != nullptr) {
		target->needsShieldUpdate = true;
	}
}

// Java (:64-71).
void ShieldBuff::incShield() {
	incShield(1);
}

void ShieldBuff::incShield(int amt) {
	shielding_ += amt;
	if (target != nullptr) {
		target->needsShieldUpdate = true;
	}
}

// Java (:74-76): doesn't add shield, but postpones it deteriorating.
void ShieldBuff::delay(float value) {
	spend(value);
}

// Java (:78-88).
void ShieldBuff::decShield() {
	decShield(1);
}

void ShieldBuff::decShield(int amt) {
	shielding_ -= amt;
	if (target != nullptr) {
		target->needsShieldUpdate = true;
	}
}

// Java: public int absorbDamage(int dmg) (:70-82) -- returns the leftover.
int ShieldBuff::absorbDamage(int dmg) {
	if (shielding_ >= dmg) {
		shielding_ -= dmg;
		dmg = 0;
	} else {
		dmg -= shielding_;
		shielding_ = 0;
	}
	if (shielding_ <= 0 && detachesAtZero) {
		detach();
	}
	if (target != nullptr) {
		target->needsShieldUpdate = true;
	}
	return dmg;
}

// Java: public static int processDamage(Char target, int damage, Object src)
// (:84-110). Hunger bypasses shields entirely. The stable sort reproduces
// java.util.Collections.sort's stability for equal priorities.
int ShieldBuff::processDamage(Char& target, int damage,
                              const Char::DamageSource& src) {
	if (src.isInstanceOf(kHunger)) {
		return damage;
	}

	std::vector<spd::Ref<ShieldBuff>> shields;
	for (const spd::Ref<Buff>& b : target.buffs()) {
		if (b->isInstanceOf(kName)) {
			// Java's (ShieldBuff) cast. static_pointer_cast keeps the
			// original control block -- constructing a Ref from b.get()
			// would create a second owner and double-free.
			shields.push_back(std::static_pointer_cast<ShieldBuff>(b));
		}
	}

	if (!shields.empty()) {
		std::stable_sort(
			shields.begin(), shields.end(),
			[](const spd::Ref<ShieldBuff>& a,
			   const spd::Ref<ShieldBuff>& b) {
				// Descending priority: a before b when a's is higher.
				return a->shieldUsePriority > b->shieldUsePriority;
			});
		for (const spd::Ref<ShieldBuff>& shield : shields) {
			if (shield->shielding() <= 0) continue;
			damage = shield->absorbDamage(damage);
			if (shield->shielding() <= 0) {
				// Java: target instanceof Hero &&
				//       ((Hero)target).hasTalent(PROVOKED_ANGER) ->
				//       Buff.affect(target, ProvokedAngerTracker.class, 5f);
				// hasTalent is exactly false in this build (no talent state
				// exists); a talent-capable hero would need the tracker port.
				hero::Hero* const hero = target.asHero();
				if (hero != nullptr && hero->hasTalent(hero::talentValueOf("PROVOKED_ANGER"))) {
					if (spd::Ref<Char> targetRef = target.weak_from_this().lock()) {
						Buff::affect<hero::talent::ProvokedAngerTracker>(
							targetRef,
							"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$ProvokedAngerTracker",
							5.0f);
					}
				}
			}
			if (damage == 0) break;
		}
	}

	return damage;
}

// Java (:112-123).
void ShieldBuff::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(SHIELDING, shielding_);
}

void ShieldBuff::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	shielding_ = bundle.getInt(SHIELDING);
}

const char* ShieldBuff::javaClassName() const {
	return kName;
}

bool ShieldBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ShieldBuff::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            Buff::messageClass()};
	return &kChain;
}

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
