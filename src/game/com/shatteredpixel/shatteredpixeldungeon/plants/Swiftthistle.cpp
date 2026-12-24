// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle
// (SPN v4.0.3), implementation. Swiftthistle.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"

#include <cstring>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$Seed";
const char* const kTimeBubbleName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";

// The anonymous Actor triggerPresses() schedules (JVM binary name).
const char* const kPressActorName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble$1";

const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";
const char* const kRotberry =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry";

// Java (:192-193): private static final String PRESSES/LEFT.
const char* const PRESSES = "presses";
const char* const LEFT = "left";

// Java: `target.next()` dispatches to Hero.next() for a Hero (an isAlive
// guard) and to Actor.next() otherwise. Hero::next is a C++ SHADOW of the
// non-virtual Actor::next, so the dynamic dispatch is reproduced explicitly.
void javaNext(actors::Char& ch) {
	if (actors::hero::Hero* const hero = ch.asHero()) {
		hero->next();
	} else {
		ch.next();
	}
}

// See Sorrowmoss.cpp: keep Haste's registry TU in the link.
spd::Ref<actors::buffs::Haste> (*volatile const kLinkHaste)() = []() {
	return spd::makeRef<actors::buffs::Haste>();
};

spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Swiftthistle::activate: %s has no shared owner, so "
			"Buff::affect cannot take a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:43-46).
Swiftthistle::Swiftthistle() {
	image = 2;
	seedClassName = kSeedName;
}

// Java (:49-56).
void Swiftthistle::activate(actors::Char* ch) {
	if (ch != nullptr) {
		// Java: Buff.affect(ch, TimeBubble.class).reset();
		actors::buffs::Buff::affect<TimeBubble>(refOf(*ch), kTimeBubbleName)
			->reset();

		// Java (:53-55): if (ch instanceof Hero && subClass == WARDEN)
		//                    Buff.affect(ch, Haste.class, 1f);
		actors::hero::Hero* const hero = ch->asHero();
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			actors::buffs::Buff::affect<actors::buffs::Haste>(
				refOf(*ch), kHaste, 1.0f);
		}
	}

	(void)kLinkHaste;
}

const char* Swiftthistle::javaClassName() const {
	return kName;
}

const messages::MessageClass* Swiftthistle::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Swiftthistle::messageClass() const {
	return staticMessageClass();
}

bool Swiftthistle::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:58-65).
Swiftthistle::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_SWIFTTHISTLE;
	// image = ItemSpriteSheet.SEED_SWIFTTHISTLE -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Swiftthistle::staticMessageClass();
}

const char* Swiftthistle::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Swiftthistle::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Swiftthistle::Seed::messageClass() const {
	return staticMessageClass();
}

bool Swiftthistle::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Swiftthistle::TimeBubble (:70-219)
// ---------------------------------------------------------------------------

// Java's instance initializer (:72-75).
Swiftthistle::TimeBubble::TimeBubble() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:80-83).
int32_t Swiftthistle::TimeBubble::icon() {
	return ui::BuffIndicator::TIME;
}

// Java (:85-88): icon.hardlight(1f, 1f, 0) -- the Image layer is unported, so
// Buff::tintIcon()'s no-op stays.

// Java (:90-93).
float Swiftthistle::TimeBubble::iconFadePercent() {
	return spd::Math::max(0.0f, (6.0f - left) / 6.0f);
}

// Java (:95-98): Integer.toString((int)(left + 0.001f)).
spd::String Swiftthistle::TimeBubble::iconTextDisplay() {
	return spd::String(
		std::to_string(spd::Math::toInt(left + 0.001f)));
}

// Java (:100-106).
void Swiftthistle::TimeBubble::reset() {
	reset(6);
}

void Swiftthistle::TimeBubble::reset(int32_t turns) {
	// add 1 as we're spending it on our action
	left = static_cast<float>(turns) + 1.0f;
}

// Java (:108-111).
spd::String Swiftthistle::TimeBubble::desc() {
	return messages::Messages::get(messageClass(), "desc",
	                               dispTurns(spd::Math::max(0.0f, left)));
}

// Java (:113-121). detach() below may drop the last Ref to this buff.
void Swiftthistle::TimeBubble::processTime(float time) {
	const spd::Ref<TimeBubble> keepAlive =
		std::static_pointer_cast<TimeBubble>(shared_from_this());

	left -= time;

	// use 1/1,000 to account for rounding errors
	if (left < -0.001f) {
		detach();
	}
}

// Java (:123-127).
void Swiftthistle::TimeBubble::setDelayedPress(int32_t cell) {
	if (!presses.contains(cell)) {
		presses.add(cell);
	}
}

// Java (:129-153). The anonymous Actor is a local class with Java's VFX
// priority; it runs the queued plant/trap triggers and removes itself.
void Swiftthistle::TimeBubble::triggerPresses() {
	const spd::ArrayList<int32_t> toTrigger = presses;
	presses = spd::ArrayList<int32_t>();

	class PressActor : public actors::Actor {
	public:
		explicit PressActor(const spd::ArrayList<int32_t>& cells)
			: cells_(cells) {
			actPriority_ = VFX_PRIO;
		}

		const char* javaClassName() const override { return kPressActorName; }

		spd::Ref<actors::Actor> self_;

	protected:
		bool act() override {
			for (const int32_t cell : cells_) {
				if (Dungeon::level == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"TimeBubble$1::act: Dungeon.level is null (Java NPE'd "
						"at Dungeon.level.plants, Swiftthistle.java:140)");
				}
				const spd::Ref<Plant>& plant =
					Dungeon::level->plants.get(cell);
				if (plant != nullptr) {
					plant->trigger();
				}
				const spd::Ref<levels::traps::Trap>& trap =
					Dungeon::level->traps.get(cell);
				if (trap != nullptr) {
					trap->trigger();
				}
			}
			actors::Actor::remove(self_);
			self_ = nullptr;
			return true;
		}

	private:
		spd::ArrayList<int32_t> cells_;
	};

	const spd::Ref<PressActor> pressActor = spd::makeRef<PressActor>(toTrigger);
	pressActor->self_ = pressActor;
	actors::Actor::add(pressActor);
}

// Java (:155-168).
void Swiftthistle::TimeBubble::disarmPresses() {
	for (const int32_t cell : presses) {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"TimeBubble::disarmPresses: Dungeon.level is null (Java NPE'd "
				"at Dungeon.level.plants, Swiftthistle.java:157)");
		}
		const spd::Ref<Plant>& plant = Dungeon::level->plants.get(cell);
		if (plant != nullptr && !plant->isInstanceOf(kRotberry)) {
			Dungeon::level->uproot(cell);
		}
		const spd::Ref<levels::traps::Trap>& trap =
			Dungeon::level->traps.get(cell);
		if (trap != nullptr && trap->disarmedByActivation) {
			trap->disarm();
		}
	}

	presses = spd::ArrayList<int32_t>();
}

// Java (:170-175).
void Swiftthistle::TimeBubble::detach() {
	// detach() below may drop the last Ref to this buff.
	const spd::Ref<TimeBubble> keepAlive =
		std::static_pointer_cast<TimeBubble>(shared_from_this());

	actors::buffs::Buff::detach();
	triggerPresses();
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TimeBubble::detach: target is null (Java NPE'd at target.next, "
			"Swiftthistle.java:174)");
	}
	javaNext(*target);
}

// Java (:177-190). The sprite state changes are real (CharSprite::add/remove
// PARALYSED) and the emitter freeze switch is the ported static.
void Swiftthistle::TimeBubble::fx(bool on) {
	if (target == nullptr || target->asHero() == nullptr) return;

	// Java: Emitter.freezeEmitters = on;
	watabou::noosa::particles::Emitter::freezeEmitters = on;

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TimeBubble::fx: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.mobs, Swiftthistle.java:182)");
	}
	for (const spd::Ref<actors::mobs::Mob>& mob : Dungeon::level->mobs) {
		// Mob hides Char's sprite FIELD with Java's sprite() method; a
		// base-qualified read spells the field (Mob.h).
		actors::sprites::CharSprite* const sprite =
			static_cast<actors::Char&>(*mob).sprite;
		if (on) {
			// Java: if (mob.sprite != null)
			//           mob.sprite.add(CharSprite.State.PARALYSED);
			if (sprite != nullptr) {
				sprite->add(actors::sprites::CharSprite::State::PARALYSED);
			}
		} else if (mob->paralysed <= 0) {
			// Java has no sprite null check here and would NPE; the headless
			// port has no sprite to un-paralyse, so it skips.
			if (sprite != nullptr) {
				sprite->remove(
					actors::sprites::CharSprite::State::PARALYSED);
			}
		}
	}
}

// Java (:195-205).
void Swiftthistle::TimeBubble::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);

	std::vector<int> values;
	values.reserve(static_cast<size_t>(presses.size()));
	for (int32_t i = 0; i < presses.size(); i++) {
		values.push_back(presses.get(i));
	}
	bundle.putIntArray(PRESSES, values);

	bundle.putFloat(LEFT, left);
}

// Java (:207-216).
void Swiftthistle::TimeBubble::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);

	const std::vector<int> values = bundle.getIntArray(PRESSES);
	for (const int value : values) {
		presses.add(value);
	}

	left = bundle.getFloat(LEFT);
}

const char* Swiftthistle::TimeBubble::javaClassName() const {
	return kTimeBubbleName;
}

bool Swiftthistle::TimeBubble::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTimeBubbleName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Swiftthistle::TimeBubble::messageClass() const {
	static const messages::MessageClass kChain{
		kTimeBubbleName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle",
	Swiftthistle);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$Seed",
	Swiftthistle::Seed);
const bool kRegisteredTimeBubble = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble",
	Swiftthistle::TimeBubble);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
