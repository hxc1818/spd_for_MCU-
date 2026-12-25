// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Bleeding (SPN v4.0.3), implementation. Bleeding.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kSickleHarvestBleedTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sickle$"
	"HarvestBleedTracker";
const char* const kChasm =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm";
const char* const kSacrificial =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Sacrificial";
const char* const LEVEL = "level";
const char* const SOURCE = "source";

}  // namespace

// Java's instance initializer (:46-49).
Bleeding::Bleeding() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:54-56).
float Bleeding::level() const {
	return level_;
}

// Java (:58-70).
void Bleeding::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEVEL, level_);
	bundle.putClass(SOURCE, source);
}

void Bleeding::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	level_ = bundle.getFloat(LEVEL);
	source = bundle.getClass(SOURCE);
}

// Java (:72-74).
void Bleeding::set(float level) {
	set(level, nullptr);
}

// Java (:76-89): the rolled level is pre-applied so the DOT total matches
// the old first-tick behaviour. Only a stronger roll updates the level (and
// its source).
void Bleeding::set(float level, const spd::Class* source) {
	level = Random::NormalFloat(level / 2.0f, level);
	if (level_ < level) {
		level_ = spd::Math::max(level_, level);
		this->source = source;
	}
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
}

// Java (:91-94).
void Bleeding::extend(float amount) {
	level_ += amount;
}

// Java (:96-99).
int32_t Bleeding::icon() {
	return ui::BuffIndicator::BLEEDING;
}

// Java (:101-104).
spd::String Bleeding::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::round(level_)));
}

// Java (:106-140).
bool Bleeding::act() {
	if (target->isAlive()) {
		const int32_t dmg = spd::Math::round(level_);
		if (dmg > 0) {
			target->damage(dmg, *this);
			// Java splashes blood when the sprite is visible (:111-114):
			// sprite-only, guarded by the null sprite.
			if (target == Dungeon::heroChar() && !target->isAlive()) {
				if (source != nullptr &&
				    std::strcmp(source->name, kChasm) == 0) {
					Badges::validateDeathFromFalling();
				} else if (source != nullptr &&
				           std::strcmp(source->name, kSacrificial) == 0) {
					Badges::validateDeathFromFriendlyMagic();
				}
				Dungeon::fail(spd::findClass(javaClassName()));
				utils::GLog::n(
					messages::Messages::get(messageClass(), "ondeath"));
			}
			if (source != nullptr &&
			    std::strcmp(source->name, kSickleHarvestBleedTracker) == 0 &&
			    !target->isAlive()) {
				items::weapon::melee::MeleeWeapon::onAbilityKill(
					Dungeon::hero.get(), target);
			}

			spend(TICK);
		}

		level_ = Random::NormalFloat(level_ / 2.0f, level_);
		if (spd::Math::round(level_) <= 0) {
			detach();
		}
		target->needsIncomingDOTUpdate = true;
	} else {
		detach();
	}

	return true;
}

// Java (:142-146).
void Bleeding::detach() {
	if (target != nullptr) {
		target->needsIncomingDOTUpdate = true;
	}
	Buff::detach();
}

// Java (:148-151).
spd::String Bleeding::desc() {
	return messages::Messages::get(messageClass(), "desc",
	                               spd::Math::round(level_));
}

// Java (:153-158): average total damage, see the header.
int32_t Bleeding::totalIncomingDMG() {
	return spd::Math::round(level_ * 4.0f);
}

const char* Bleeding::javaClassName() const {
	return kName;
}

bool Bleeding::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Bleeding::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding",
	Bleeding);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
