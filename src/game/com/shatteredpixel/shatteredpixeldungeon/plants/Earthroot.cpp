// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot
// (SPN v4.0.3), implementation. Earthroot.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/EarthParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Seed";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Armor";

// Java: private static final float STEP = 1f; (:74).
constexpr float STEP = 1.0f;

// Java (:141-142): private static final String POS = "pos"; LEVEL = "level".
const char* const POS = "pos";
const char* const LEVEL = "level";

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java passed `this`/`ch` as a Char; the port's Ref-owned actors need the
// shared owner. Unmanaged chars have none and refuse loudly.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Earthroot: %s has no shared owner, so Buff::affect cannot take "
			"a Ref<Char>", ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:40-43).
Earthroot::Earthroot() {
	image = 8;
	seedClassName = kSeedName;
}

// Java (:46-60).
void Earthroot::activate(actors::Char* ch) {
	if (ch != nullptr) {
		actors::hero::Hero* const hero = ch->asHero();

		// Java: if (ch instanceof Hero && subClass == WARDEN)
		//           Barkskin.conditionallyAppend(Dungeon.hero,
		//                                        Dungeon.hero.lvl + 5, 5);
		if (hero != nullptr &&
		    hero->subClass == actors::hero::HeroSubClass::WARDEN) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Earthroot::activate: Dungeon.hero is null (Java NPE'd "
					"at Dungeon.hero.lvl, Earthroot.java:50)");
			}
			actors::buffs::Barkskin::conditionallyAppend(
				*Dungeon::hero, Dungeon::hero->lvl + 5, 5);
		} else {
			// Java: Buff.affect(ch, Armor.class).level(ch.HT);
			actors::buffs::Buff::affect<Armor>(refOf(*ch), kArmorName)
				->level(ch->HT);
		}
	}

	// Java: if (Dungeon.level.heroFOV[pos]) {
	//           CellEmitter.bottom(pos).start(EarthParticle.FACTORY, 0.05f, 8);
	//           PixelScene.shake(1, 0.4f); }
	if (requireLevel("Earthroot::activate")
	        .heroFOV[static_cast<size_t>(pos)]) {
		// CellEmitter::bottom is null without an active GameScene (Java's
		// emitter() would NPE there); the headless port skips the burst.
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::bottom(pos);
		if (emitter != nullptr) {
			emitter->start(effects::particles::EarthParticle::FACTORY,
			               0.05f, 8);
		}
		// Java: PixelScene.shake(1, 0.4f); -- a no-op without a Camera.
		scenes::PixelScene::shake(1.0f, 0.4f);
	}
}

const char* Earthroot::javaClassName() const {
	return kName;
}

const messages::MessageClass* Earthroot::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Earthroot::messageClass() const {
	return staticMessageClass();
}

bool Earthroot::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:62-70).
Earthroot::Seed::Seed() {
	image_ = sprites::ItemSpriteSheet::SEED_EARTHROOT;
	// image = ItemSpriteSheet.SEED_EARTHROOT -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Earthroot::staticMessageClass();
	bones = true;
}

const char* Earthroot::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Earthroot::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Earthroot::Seed::messageClass() const {
	return staticMessageClass();
}

bool Earthroot::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Earthroot::Armor (:72-158)
// ---------------------------------------------------------------------------

// Java's instance initializer (:79-82).
Earthroot::Armor::Armor() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:84-91).
bool Earthroot::Armor::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Earthroot$Armor::act: target is null (Java NPE'd at target.pos, "
			"Earthroot.java:86)");
	}
	if (target->pos != pos_) {
		detach();
	}
	spend(STEP);
	return true;
}

// Java (:93-95).
int32_t Earthroot::Armor::blocking() {
	return (Dungeon::scalingDepth() + 5) / 2;
}

// Java (:97-110).
int32_t Earthroot::Armor::absorb(int32_t damage) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Earthroot$Armor::absorb: target is null (Java NPE'd at "
			"target.pos, Earthroot.java:98)");
	}
	if (pos_ != target->pos) {
		detach();
		return damage;
	}
	const int32_t block = spd::Math::min(damage, blocking());
	if (level_ <= block) {
		detach();
		return damage - block;
	} else {
		level_ -= block;
		return damage - block;
	}
}

// Java (:112-119).
void Earthroot::Armor::level(int32_t value) {
	if (target != nullptr) {
		if (level_ < value) {
			level_ = value;
		}
		pos_ = target->pos;
	}
}

// Java (:121-124).
int32_t Earthroot::Armor::icon() {
	return ui::BuffIndicator::ARMOR;
}

// Java (:126-129).
float Earthroot::Armor::iconFadePercent() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Earthroot$Armor::iconFadePercent: target is null (Java NPE'd at "
			"target.HT, Earthroot.java:128)");
	}
	return spd::Math::max(
		0.0f, (target->HT - level_) / static_cast<float>(target->HT));
}

// Java (:131-134).
spd::String Earthroot::Armor::iconTextDisplay() {
	return spd::String(std::to_string(level_));
}

// Java (:136-139).
spd::String Earthroot::Armor::desc() {
	return messages::Messages::get(messageClass(), "desc", blocking(),
	                               level_);
}

// Java (:144-149).
void Earthroot::Armor::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(POS, pos_);
	bundle.putInt(LEVEL, level_);
}

// Java (:151-156).
void Earthroot::Armor::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	pos_ = bundle.getInt(POS);
	level_ = bundle.getInt(LEVEL);
}

const char* Earthroot::Armor::javaClassName() const {
	return kArmorName;
}

bool Earthroot::Armor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kArmorName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Earthroot::Armor::messageClass() const {
	static const messages::MessageClass kChain{
		kArmorName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot", Earthroot);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Seed",
	Earthroot::Seed);
const bool kRegisteredArmor = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Armor",
	Earthroot::Armor);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
