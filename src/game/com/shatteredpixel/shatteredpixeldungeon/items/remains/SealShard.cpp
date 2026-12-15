// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// SealShard (SPN v4.0.3), implementation. SealShard.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/SealShard.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.SealShard";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";

}  // namespace

// Java's instance initialiser (:35-37): image = ItemSpriteSheet.SEAL_SHARD,
// an unported asset id (see the header).
SealShard::SealShard() {}

// Java (:39-44).
void SealShard::doEffect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SealShard::doEffect: hero is null (Java NPE'd at hero.HT, "
			"SealShard.java:41)");
	}

	// Java: Buff.affect(hero, Barrier.class).incShield(Math.round(hero.HT/5f));
	actors::buffs::Buff::affect<actors::buffs::Barrier>(
		RemainsItem::charRef(*hero), kBarrier)
		->incShield(spd::Math::round(static_cast<float>(hero->HT) / 5.0f));

	// Java: hero.sprite.showStatusWithIcon(CharSprite.POSITIVE,
	//     Integer.toString(Math.round(hero.HT/5f)), FloatingText.SHIELDING);
	// (:42) -- CharSprite and FloatingText are unported. A headless hero has
	// no sprite, which is Java's own no-op state; a real sprite refuses.
	if (hero->sprite != nullptr) {
		unportedMethod("SealShard::doEffect(shield text)",
		               "CharSprite and FloatingText");
	}

	// Java (:43): Sample.INSTANCE.play(Assets.Sounds.UNLOCK) -- audio only;
	// the sound id is an unported Assets constant.
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* SealShard::javaClassName() const {
	return kName;
}

const messages::MessageClass* SealShard::staticMessageClass() {
	static const messages::MessageClass kSealShardClass{
		kName, RemainsItem::staticMessageClass()};
	return &kSealShardClass;
}

const messages::MessageClass* SealShard::messageClass() const {
	return staticMessageClass();
}

bool SealShard::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       RemainsItem::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredSealShard = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.SealShard",
	SealShard);

}  // namespace

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
