// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// BrokenHilt (SPN v4.0.3), implementation. BrokenHilt.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/BrokenHilt.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PhysicalEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.BrokenHilt";
const char* const kPhysicalEmpower =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PhysicalEmpower";

}  // namespace

// Java's instance initialiser (:33-35): image = ItemSpriteSheet.BROKEN_HILT,
// an unported asset id (see the header).
BrokenHilt::BrokenHilt() {
	image_ = sprites::ItemSpriteSheet::BROKEN_HILT;
}

// Java (:37-41).
void BrokenHilt::doEffect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BrokenHilt::doEffect: hero is null (Java NPE'd at hero.lvl, "
			"BrokenHilt.java:39)");
	}

	// Java: Buff.affect(hero, PhysicalEmpower.class)
	//           .set(Math.max(2, hero.lvl/3), 2);
	actors::buffs::Buff::affect<actors::buffs::PhysicalEmpower>(
		RemainsItem::charRef(*hero), kPhysicalEmpower)
		->set(spd::Math::max(2, hero->lvl / 3), 2);

	// Java (:40): Sample.INSTANCE.play(Assets.Sounds.UNLOCK) -- audio only;
	// the sound id is an unported Assets constant.
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* BrokenHilt::javaClassName() const {
	return kName;
}

const messages::MessageClass* BrokenHilt::staticMessageClass() {
	static const messages::MessageClass kBrokenHiltClass{
		kName, RemainsItem::staticMessageClass()};
	return &kBrokenHiltClass;
}

const messages::MessageClass* BrokenHilt::messageClass() const {
	return staticMessageClass();
}

bool BrokenHilt::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       RemainsItem::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredBrokenHilt = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.BrokenHilt",
	BrokenHilt);

}  // namespace

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
