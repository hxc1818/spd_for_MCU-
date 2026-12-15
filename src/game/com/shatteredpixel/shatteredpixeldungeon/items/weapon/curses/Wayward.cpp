// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Wayward (SPN v4.0.3), implementation. Wayward.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wayward.h"

#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wayward";
const char* const kWaywardBuff =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	"Wayward$WaywardBuff";

// Buff::prolong takes a Ref<Char>; refuse a Char without a shared owner first
// (the Guard.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Wayward::proc: %s has no shared owner, so Buff::prolong cannot "
			"take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:65-96): public static class WaywardBuff extends FlavourBuff.
// Defined before Wayward::proc, which reads its DURATION.
class Wayward::WaywardBuff : public actors::buffs::FlavourBuff {
public:
	// Java: public static final float DURATION = 10f; (:70).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:67-69): NEGATIVE + announced.
	WaywardBuff() {
		type = buffType::NEGATIVE;
		announced = true;
	}

	// Java (:78-81): BuffIndicator.WEAKNESS.
	int32_t icon() override {
		return ui::BuffIndicator::WEAKNESS;
	}

	// Java (:83-86): the remaining-time fade.
	float iconFadePercent() override {
		return spd::Math::max(
			0.0f, (DURATION - visualcooldown()) / DURATION);
	}

	// Java (:88-91) tintIcon(Image) is skipped: the noosa Image layer is
	// unported and Buff::tintIcon is the no-op default.

	const char* javaClassName() const override { return kWaywardBuff; }
	bool isInstanceOf(const char* javaClassName) const override {
		return std::strcmp(javaClassName, kWaywardBuff) == 0 ||
		       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
	}
	const messages::MessageClass* messageClass() const override {
		static const messages::MessageClass kChain{
			kWaywardBuff, actors::buffs::FlavourBuff::messageClass()};
		return &kChain;
	}
};

// Java (:50-62).
int Wayward::proc(Weapon& weapon, actors::Char& attacker,
                  actors::Char& defender, int damage) {
	(void)weapon;
	(void)defender;

	const float procChance = 1 / 4.0f * procChanceMultiplier(attacker);

	if (attacker.buff(kWaywardBuff) != nullptr) {
		actors::buffs::Buff::detach(refOf(attacker), kWaywardBuff);
	} else if (spd::game::com::watabou::utils::Random::Float() <
	           procChance) {
		actors::buffs::Buff::prolong<WaywardBuff>(
			refOf(attacker), kWaywardBuff, WaywardBuff::DURATION);
	}

	return damage;
}

// Java (:44-46).
bool Wayward::curse() {
	return true;
}

const char* Wayward::javaClassName() const {
	return kName;
}

bool Wayward::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Wayward::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wayward",
	Wayward);
const bool kRegisteredBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	"Wayward$WaywardBuff",
	Wayward::WaywardBuff);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
