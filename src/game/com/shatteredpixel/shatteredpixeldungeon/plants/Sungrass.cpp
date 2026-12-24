// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass
// (SPN v4.0.3), implementation. Sungrass.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShaftParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass";
// Nested classes use Java's BINARY name ('$') everywhere (see Plant.cpp).
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed";
const char* const kHealthName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Health";
const char* const kHealingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";

// Java: private static final float STEP = 1f; (:74).
constexpr float STEP = 1.0f;

// Java (:150-152): private static final String POS/PARTIAL/LEVEL.
const char* const POS = "pos";
const char* const PARTIAL = "partial_heal";
const char* const LEVEL = "level";

// Java passed `this`/`ch` as a Char; the port's Ref-owned actors need the
// shared owner. Unmanaged chars have none and refuse loudly.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Sungrass: %s has no shared owner, so Buff::affect cannot take "
			"a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:41-44).
Sungrass::Sungrass() {
	image = 3;
	seedClassName = kSeedName;
}

// Java (:46-60).
void Sungrass::activate(actors::Char* ch) {
	if (ch != nullptr) {
		actors::hero::Hero* const hero = ch->asHero();
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			// Java: Buff.affect(ch, Healing.class).setHeal(ch.HT, 0, 1);
			actors::buffs::Buff::affect<actors::buffs::Healing>(
				refOf(*ch), kHealingName)
				->setHeal(ch->HT, 0.0f, 1);
		} else {
			// Java: Buff.affect(ch, Health.class).boost(ch.HT);
			actors::buffs::Buff::affect<Health>(refOf(*ch), kHealthName)
				->boost(ch->HT);
		}
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sungrass::activate: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Sungrass.java:57)");
	}
	if (Dungeon::level->heroFOV[static_cast<size_t>(pos)]) {
		// Java: CellEmitter.get(pos).start(ShaftParticle.FACTORY, 0.2f, 3);
		// CellEmitter::get is null without an active GameScene (Java's
		// emitter() would NPE there); the headless port skips the burst.
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::get(pos);
		if (emitter != nullptr) {
			emitter->start(effects::particles::ShaftParticle::FACTORY, 0.2f,
			               3);
		}
	}
}

const char* Sungrass::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sungrass::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kPlantClass{
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant",
		&kObjectClass};
	static const messages::MessageClass kSungrassClass{kName, &kPlantClass};
	return &kSungrassClass;
}

const messages::MessageClass* Sungrass::messageClass() const {
	return staticMessageClass();
}

bool Sungrass::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:62-70).
Sungrass::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_SUNGRASS;
	// image = ItemSpriteSheet.SEED_SUNGRASS -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Sungrass::staticMessageClass();
	bones = true;
}

const char* Sungrass::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Sungrass::Seed::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kSeedClass{
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed",
		&kItemClass};
	static const messages::MessageClass kSungrassSeedClass{
		kSeedName, &kSeedClass};
	return &kSungrassSeedClass;
}

const messages::MessageClass* Sungrass::Seed::messageClass() const {
	return staticMessageClass();
}

bool Sungrass::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Sungrass::Health (:72-170)
// ---------------------------------------------------------------------------

// Java's instance initializer (:80-83).
Sungrass::Health::Health() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:85-121).
bool Sungrass::Health::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sungrass$Health::act: target is null (Java NPE'd at target.pos, "
			"Sungrass.java:87)");
	}
	if (target->pos != pos_) {
		detach();
	}

	// for the hero, full heal takes ~50/93/111/120 turns at levels 1/10/20/30
	partialHeal_ += (40 + target->HT) / 150.0f;

	if (partialHeal_ > 1.0f) {
		const int32_t healThisTurn = spd::Math::toInt(partialHeal_);
		partialHeal_ -= static_cast<float>(healThisTurn);
		level_ -= healThisTurn;

		if (target->HP < target->HT) {
			target->HP += healThisTurn;
			// Java: target.sprite.showStatusWithIcon(CharSprite.POSITIVE,
			//   Integer.toString(healThisTurn), FloatingText.HEALING);
			if (target->sprite != nullptr) {
				target->sprite->showStatusWithIcon(
					actors::sprites::CharSprite::POSITIVE,
					spd::String(std::to_string(healThisTurn)),
					effects::FloatingText::HEALING);
			}

			if (target->HP >= target->HT) {
				target->HP = target->HT;
				if (actors::hero::Hero* const hero = target->asHero()) {
					hero->resting = false;
				}
			}
		}
	}

	if (level_ <= 0) {
		detach();
		if (actors::hero::Hero* const hero = target->asHero()) {
			hero->resting = false;
		}
	}
	spend(STEP);
	return true;
}

// Java (:123-128).
void Sungrass::Health::boost(int32_t amount) {
	if (target != nullptr) {
		level_ += amount;
		pos_ = target->pos;
	}
}

// Java (:130-133).
int32_t Sungrass::Health::icon() {
	return ui::BuffIndicator::HERB_HEALING;
}

// Java (:135-138).
float Sungrass::Health::iconFadePercent() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sungrass$Health::iconFadePercent: target is null (Java NPE'd at "
			"target.HT, Sungrass.java:137)");
	}
	return spd::Math::max(
		0.0f, (target->HT - level_) / static_cast<float>(target->HT));
}

// Java (:140-143).
spd::String Sungrass::Health::iconTextDisplay() {
	return spd::String(std::to_string(level_));
}

// Java (:145-148).
spd::String Sungrass::Health::desc() {
	return messages::Messages::get(messageClass(), "desc", level_);
}

// Java (:154-160).
void Sungrass::Health::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(POS, pos_);
	bundle.putFloat(PARTIAL, partialHeal_);
	bundle.putInt(LEVEL, level_);
}

// Java (:162-169).
void Sungrass::Health::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	pos_ = bundle.getInt(POS);
	partialHeal_ = bundle.getFloat(PARTIAL);
	level_ = bundle.getInt(LEVEL);
}

const char* Sungrass::Health::javaClassName() const {
	return kHealthName;
}

bool Sungrass::Health::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kHealthName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Sungrass::Health::messageClass() const {
	static const messages::MessageClass kChain{
		kHealthName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPlant =
	SPD_REGISTER_CLASS("com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass",
	                   Sungrass);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed",
	Sungrass::Seed);
const bool kRegisteredHealth = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Health",
	Sungrass::Health);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
