// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.ShockingDart (SPN v4.0.3), implementation. ShockingDart.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ShockingDart.h"

#include <cstring>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"ShockingDart";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";

}  // namespace

// Java (:43-61).
ShockingDart::ShockingDart() {
	image_ = sprites::ItemSpriteSheet::SHOCKING_DART;
}

int ShockingDart::proc(actors::Char* attacker, actors::Char* defender,
                       int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ShockingDart::proc: attacker/defender is null (Java NPE'd at "
			"ShockingDart.java:47)");
	}

	// when processing charged shot, only shock enemies
	if (!processingChargedShot ||
	    attacker->alignment != defender->alignment) {
		defender->damage(
			watabou::utils::Random::NormalIntRange(
				5 + Dungeon::scalingDepth() / 4,
				10 + Dungeon::scalingDepth() / 4),
			actors::Char::DamageSource(kElectricity));

		actors::sprites::CharSprite* const s = defender->sprite;
		if (s != nullptr && s->parent != nullptr) {
			std::vector<spd::Ref<effects::Lightning::Arc>> arcs;
			arcs.push_back(spd::makeRef<effects::Lightning::Arc>(
				watabou::utils::PointF(s->x, s->y + s->height / 2.0f),
				watabou::utils::PointF(s->x + s->width,
				                       s->y + s->height / 2.0f)));
			arcs.push_back(spd::makeRef<effects::Lightning::Arc>(
				watabou::utils::PointF(s->x + s->width / 2.0f, s->y),
				watabou::utils::PointF(s->x + s->width / 2.0f,
				                       s->y + s->height)));
			s->parent->add(
				spd::makeRef<effects::Lightning>(std::move(arcs), nullptr));
			watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
		}
	}

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ShockingDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* ShockingDart::staticMessageClass() {
	static const messages::MessageClass kShockingDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kShockingDartClass;
}

const messages::MessageClass* ShockingDart::messageClass() const {
	return staticMessageClass();
}

bool ShockingDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"ShockingDart",
	ShockingDart);

}  // namespace

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
