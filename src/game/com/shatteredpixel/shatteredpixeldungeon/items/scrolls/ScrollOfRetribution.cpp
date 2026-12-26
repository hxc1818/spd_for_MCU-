// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRetribution (SPN v4.0.3), implementation. ScrollOfRetribution.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

namespace buffs = actors::buffs;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kWeaknessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";

// Linker anchors: doRead() names these buffs through the affect/prolong<T>()
// templates only, so a static archive could drop their TUs and registrations.
// The never-invoked thunks keep them; the volatile reads keep the thunks.
spd::Ref<buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<buffs::Blindness>();
};
spd::Ref<buffs::Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<buffs::Weakness>();
};

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Drowsy.cpp's requireCharRef, same shape).
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared reference "
			"Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// Java indexes heroFOV unchecked; report the same exception instead of
// reading out of bounds.
bool heroFovAt(const levels::Level& level, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d] is out of range (size %d)", where, pos,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:45-82).
ScrollOfRetribution::ScrollOfRetribution() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_RETRIB;
}

void ScrollOfRetribution::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfRetribution::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfRetribution.java:47)");
	}
	detach(&curUser->belongings.backpack);
	scenes::GameScene::flash(static_cast<int>(0x80FFFFFFu));

	// Java: scales from 0x to 1x power, maxing at ~10% HP.
	const float hpPercent =
		static_cast<float>(curUser->HT - curUser->HP) /
		static_cast<float>(curUser->HT);
	const float power = spd::Math::min(4.0f, 4.45f * hpPercent);

	// Sample BLAST -- audio.
	utils::GLog::i(messages::Messages::get(messageClass(), "blast"));

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfRetribution::doRead: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.mobs, ScrollOfRetribution.java:60)");
	}
	levels::Level& level = *Dungeon::level;

	// Calculate targets first, in case damaging/blinding a target affects
	// hero vision (Java comment :59).
	std::vector<spd::Ref<actors::mobs::Mob>> targets;
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		if (heroFovAt(level, mob->pos, "ScrollOfRetribution::doRead")) {
			targets.push_back(mob);
		}
	}

	(void)kLinkBlindness;
	(void)kLinkWeakness;
	for (const spd::Ref<actors::mobs::Mob>& mob : targets) {
		// Java: deals 10%HT, plus 0-90%HP based on scaling.
		mob->damage(spd::Math::round(static_cast<float>(mob->HT) / 10.0f +
		                            static_cast<float>(mob->HP) * power *
		                                0.225f),
		            actors::Char::DamageSource(javaClassName()));
		if (mob->isAlive()) {
			buffs::Buff::prolong<buffs::Blindness>(
				mob, kBlindnessName, buffs::Blindness::DURATION);
		}
	}

	const spd::Ref<actors::Char> heroRef =
		requireCharRef(*curUser, "ScrollOfRetribution::doRead");
	buffs::Buff::prolong<buffs::Weakness>(heroRef, kWeaknessName,
	                                     buffs::Weakness::DURATION);
	buffs::Buff::prolong<buffs::Blindness>(heroRef, kBlindnessName,
	                                      buffs::Blindness::DURATION);
	Dungeon::observe();

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	readAnimation();
}

// Java (:85-87).
int ScrollOfRetribution::value() {
	return isKnown() ? 40 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfRetribution::javaClassName() const {
	return kName;
}

// Java chain: ScrollOfRetribution -> Scroll -> Item -> java.lang.Object.
const messages::MessageClass* ScrollOfRetribution::staticMessageClass() {
	static const messages::MessageClass kScrollOfRetributionClass{
		kName, Scroll::staticMessageClass()};
	return &kScrollOfRetributionClass;
}

const messages::MessageClass* ScrollOfRetribution::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfRetribution::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfRetribution = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution",
	ScrollOfRetribution);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
