// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// FireImbue (SPN v4.0.3), implementation. FireImbue.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FireImbue.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FireImbue";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

const char* const LEFT = "left";

// BuffIndicator.IMBUE = 55 (BuffIndicator.java:108). Not in
// ui/BuffIndicator.h yet -- that header belongs to the sibling worker this
// wave -- so it stays file-local.
constexpr int32_t kImbue = 55;  // BuffIndicator::IMBUE

levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

int32_t terrainAt(const levels::Level& level, int32_t pos,
                  const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(pos)];
}

spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::detach needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

}  // namespace

// Java's instance initializers (:37-40 and :117-119).
FireImbue::FireImbue() {
	type = buffType::POSITIVE;
	announced = true;
	immunities_.add(spd::String(kBurning));
}

// Java (:48-59).
void FireImbue::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(LEFT, left);
}

void FireImbue::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	left = bundle.getFloat(LEFT);
}

// Java (:61-63).
void FireImbue::set(float duration) {
	left = duration;
}

// Java (:65-67).
void FireImbue::extend(float duration) {
	left += duration;
}

// Java (:69-83): burn grass under the holder, tick, expire at zero.
bool FireImbue::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"FireImbue::act: target is null (Java NPE'd at target.pos, "
			"FireImbue.java:71)");
	}
	levels::Level& level = requireLevel("FireImbue::act");
	if (terrainAt(level, target->pos, "FireImbue::act") ==
	    levels::Terrain::GRASS) {
		levels::Level::set(target->pos, levels::Terrain::EMBERS);
		scenes::GameScene::updateMap(target->pos);
	}

	spend(TICK);
	left -= TICK;
	if (left <= 0.0f) {
		detach();
	}
	return true;
}

// Java (:85-90): 1-in-2 reignite, then the particle burst (unported).
void FireImbue::proc(Char& enemy) {
	if (Random::Int(2) == 0) {
		Buff::affect<Burning>(requireCharRef(enemy, "FireImbue::proc"),
		                      kBurning)
			->reignite(enemy);
	}
	if (enemy.sprite != nullptr) {
		if (watabou::noosa::particles::Emitter* const e =
		        enemy.sprite->emitter()) {
			e->burst(effects::particles::FlameParticle::FACTORY, 2);
		}
	}
}

// Java (:92-95).
int32_t FireImbue::icon() {
	return kImbue;
}

// Java (:97-100): icon.hardlight(2f, 0.75f, 0f).
void FireImbue::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(2.0f, 0.75f, 0.0f);
}

// Java (:102-105).
float FireImbue::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - left) / DURATION);
}

// Java (:107-110): Integer.toString((int)left).
spd::String FireImbue::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(left)));
}

// Java (:112-115).
spd::String FireImbue::desc() {
	return messages::Messages::get(messageClass(), "desc", dispTurns(left));
}

// Java (:121-129): attach first, then strip Burning.
bool FireImbue::attachTo(Char& target) {
	if (Buff::attachTo(target)) {
		Buff::detach(requireCharRef(target, "FireImbue::attachTo"),
		             kBurning);
		return true;
	}
	return false;
}

const char* FireImbue::javaClassName() const {
	return kName;
}

bool FireImbue::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* FireImbue::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FireImbue",
	FireImbue);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
