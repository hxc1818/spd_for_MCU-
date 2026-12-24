// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// CapeOfThorns (SPN v4.0.3), implementation. CapeOfThorns.h owns the port's
// scope and its guarded dependencies.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CapeOfThorns.h"

#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CapeOfThorns";
const char* const kThornsName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"CapeOfThorns$Thorns";

// Java (:45): defaultAction = "NONE"; -- a marker, not a real action.
const char* const AC_NONE = "NONE";

// BuffIndicator.THORNS (BuffIndicator.java:84) -- not in ui/BuffIndicator.h
// yet, so it is file-local here, citing the Java constant.
constexpr int32_t THORNS = 31;

// Dungeon.level is a Ref in the port; Java dereferenced it directly.
levels::Level& dungeonLevelOrThrow(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Dungeon.level is null (Java NPE'd at Dungeon.level, "
			"CapeOfThorns.java)", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java (:36-46).
CapeOfThorns::CapeOfThorns() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_CAPE;
	// image = ItemSpriteSheet.ARTIFACT_CAPE -- an asset id, omitted like every
	// other image in the headless port.
	levelCap = 10;

	charge_ = 0;
	chargeCap = 100;
	cooldown = 0;

	defaultAction_ = spd::String(AC_NONE);
}

// Java (:48-51). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> CapeOfThorns::passiveBuff() {
	const spd::Ref<Thorns> thorns = spd::makeRef<Thorns>();
	thorns->cape_ = this;
	return thorns;
}

// Java (:53-62). The radiating proc happens when the charge cap is reached,
// even if the buff is not attached (Java NPE'd there).
void CapeOfThorns::charge(actors::hero::Hero* target, float amount) {
	if (cooldown == 0) {
		charge_ += spd::Math::round(4.0f * amount);
		Item::updateQuickslot();
	}
	if (charge_ >= chargeCap) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CapeOfThorns::charge: target is null (Java NPE'd at "
				"target.buff, CapeOfThorns.java:60)");
		}
		const spd::Ref<actors::buffs::Buff> buff = target->buff(kThornsName);
		if (buff == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CapeOfThorns::charge: Thorns is not attached to the hero "
				"(Java NPE'd at target.buff(Thorns.class).proc, "
				"CapeOfThorns.java:60)");
		}
		std::static_pointer_cast<Thorns>(buff)->proc(0, nullptr, nullptr);
	}
}

// Java (:64-76).
spd::String CapeOfThorns::desc() {
	spd::String result = messages::Messages::get(messageClass(), "desc");
	if (isEquipped(Dungeon::hero.get())) {
		result = result + "\n\n";
		if (cooldown == 0) {
			result = result +
			         messages::Messages::get(messageClass(), "desc_inactive");
		} else {
			result = result +
			         messages::Messages::get(messageClass(), "desc_active");
		}
	}
	return result;
}

// ---------------------------------------------------------------------------
// CapeOfThorns$Thorns (:78-145).
// ---------------------------------------------------------------------------

// Java (:80-91).
bool CapeOfThorns::Thorns::act() {
	if (cape_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thorns::act on a buff with no CapeOfThorns owner");
	}
	if (cape_->cooldown > 0) {
		cape_->cooldown--;
		if (cape_->cooldown == 0) {
			// Java (:85): GLog.w( Messages.get(this, "inert") ).
			utils::GLog::w(messages::Messages::get(messageClass(), "inert"));
		}
		Item::updateQuickslot();
	}
	spend(TICK);
	return true;
}

// Java (:93-123). The deflection only happens while the cape is radiating
// (cooldown != 0); the charge gain happens first and may start it.
int32_t CapeOfThorns::Thorns::proc(int32_t damage, actors::Char* attacker,
                                  actors::Char* defender) {
	if (cape_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thorns::proc on a buff with no CapeOfThorns owner");
	}
	if (cape_->cooldown == 0) {
		// Java: charge += damage*(0.5+level()*0.05); -- a double product
		// narrowed back to int by the compound assignment.
		cape_->charge_ += static_cast<int32_t>(
			static_cast<double>(damage) *
			(0.5 + static_cast<double>(cape_->level()) * 0.05));
		if (cape_->charge_ >= cape_->chargeCap) {
			cape_->charge_ = 0;
			cape_->cooldown = 10 + cape_->level();
			// Java (:99): GLog.p( Messages.get(this, "radiating") ).
			utils::GLog::p(
				messages::Messages::get(messageClass(), "radiating"));
		}
	}

	if (cape_->cooldown != 0) {
		const int32_t deflected =
			com::watabou::utils::Random::NormalIntRange(0, damage);
		damage -= deflected;

		if (attacker != nullptr) {
			if (defender == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Thorns::proc: defender is null (Java NPE'd at "
					"defender.pos, CapeOfThorns.java:107)");
			}
			if (dungeonLevelOrThrow("Thorns::proc").adjacent(attacker->pos,
			                                                defender->pos)) {
				attacker->damage(deflected, *this);
			}
		}

		cape_->exp += deflected;

		if (cape_->exp >= (cape_->level() + 1) * 5 &&
		    cape_->level() < cape_->levelCap) {
			cape_->exp -= (cape_->level() + 1) * 5;
			cape_->upgrade();
			// Java (:116): Catalog.countUse(CapeOfThorns.class).
			const spd::Class* const cls =
				spd::findClass(cape_->javaClassName());
			if (cls != nullptr) {
				journal::Catalog::countUse(cls);
			}
			// Java (:117): GLog.p( Messages.get(this, "levelup") ).
			utils::GLog::p(
				messages::Messages::get(messageClass(), "levelup"));
		}
	}
	Item::updateQuickslot();
	return damage;
}

// Java (:125-128).
spd::String CapeOfThorns::Thorns::desc() {
	if (cape_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thorns::desc on a buff with no CapeOfThorns owner");
	}
	return messages::Messages::get(
		messageClass(), "desc",
		dispTurns(static_cast<float>(cape_->cooldown)));
}

// Java (:130-136).
int32_t CapeOfThorns::Thorns::icon() {
	if (cape_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thorns::icon on a buff with no CapeOfThorns owner");
	}
	if (cape_->cooldown == 0) {
		return ui::BuffIndicator::NONE;
	}
	return THORNS;
}

// Java (:138-143).
void CapeOfThorns::Thorns::detach() {
	if (cape_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Thorns::detach on a buff with no CapeOfThorns owner");
	}
	cape_->cooldown = 0;
	cape_->charge_ = 0;
	// Java: super.detach() -- ArtifactBuff declares no override, so Buff's.
	actors::buffs::Buff::detach();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CapeOfThorns::Thorns::javaClassName() const {
	return kThornsName;
}

bool CapeOfThorns::Thorns::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kThornsName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* CapeOfThorns::Thorns::messageClass() const {
	static const messages::MessageClass kChain{
		kThornsName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* CapeOfThorns::javaClassName() const {
	return kName;
}

const messages::MessageClass* CapeOfThorns::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* CapeOfThorns::messageClass() const {
	return staticMessageClass();
}

bool CapeOfThorns::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). Thorns is a non-static
// member class in Java, so Java's registry skips it; the task's port
// registers every concrete Bundlable anyway, so a saved Thorns can resolve.
namespace {

const bool kRegisteredCape = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CapeOfThorns",
	CapeOfThorns);
const bool kRegisteredThorns = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CapeOfThorns$Thorns", CapeOfThorns::Thorns);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
