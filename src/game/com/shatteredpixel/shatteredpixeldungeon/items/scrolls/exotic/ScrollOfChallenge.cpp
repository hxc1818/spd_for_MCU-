// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfChallenge (SPN v4.0.3), implementation.
// ScrollOfChallenge.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfChallenge.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge";
const char* const kArenaName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";

// Java: private static final String ARENA_POSITIONS = "arena_positions";
//       private static final String LEFT = "left"; (:174-175)
const char* const ARENA_POSITIONS = "arena_positions";
const char* const LEFT = "left";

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

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

ScrollOfChallenge::ScrollOfChallenge() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_CHALLENGE;
	// icon = ItemSpriteSheet.Icons.SCROLL_CHALLENGE -- unported asset id.
}

// Java (:45-64).
void ScrollOfChallenge::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfChallenge::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfChallenge.java:47)");
	}
	detach(&curUser->belongings.backpack);

	levels::Level& level = requireLevel("ScrollOfChallenge::doRead");
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		mob->beckon(curUser->pos);
	}

	actors::buffs::Buff::affect<ScrollOfChallenge::ChallengeArena>(
		requireCharRef(*curUser, "ScrollOfChallenge::doRead"), kArenaName)
		->setup(curUser->pos);

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	// curUser.sprite.centerEmitter().start(Speck.SCREAM, 0.3f, 3) -- VFX.
	// Sample.INSTANCE.play(Assets.Sounds.CHALLENGE) -- audio.
	if (curUser->sprite != nullptr) {
		readAnimation();
	}
}

// ---------------------------------------------------------------------------
// ChallengeArena (:70-197)
// ---------------------------------------------------------------------------

// Java's instance initializer (:79-81).
ScrollOfChallenge::ChallengeArena::ChallengeArena() {
	type = buffType::POSITIVE;
}

// Java (:99-137).
void ScrollOfChallenge::ChallengeArena::setup(int32_t pos) {
	levels::Level& level = requireLevel("ChallengeArena::setup");
	if (pos < 0 || pos >= level.length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ChallengeArena::setup: pos %d outside the level (length %d)",
			pos, level.length());
	}

	int32_t dist;
	if (Dungeon::depth == 5 || Dungeon::depth == 10 ||
	    Dungeon::depth == 20) {
		dist = 1;  // smaller boss arenas
	} else {
		spd::game::com::watabou::utils::BoolArray visibleCells(
			static_cast<size_t>(level.length()), 0);
		const spd::game::com::watabou::utils::Point c =
			level.cellToPoint(pos);
		mechanics::ShadowCaster::castShadow(c.x, c.y, level.width(),
		                                   visibleCells, level.losBlocking,
		                                   8);
		int count = 0;
		for (const uint8_t b : visibleCells) {
			if (b != 0) count++;
		}

		if (count < 30) {
			dist = 1;
		} else if (count >= 100) {
			dist = 3;
		} else {
			dist = 2;
		}
	}

	spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
		pos,
		spd::game::com::watabou::utils::BArray::or_(
			level.passable, level.avoid, nullptr),
		dist);

	const std::vector<int32_t>& distance =
		spd::game::com::watabou::utils::PathFinder::distance;
	for (size_t i = 0; i < distance.size(); i++) {
		if (distance[i] < spd::Integer::MAX_VALUE &&
		    !arenaPositions.contains(static_cast<int32_t>(i))) {
			arenaPositions.add(static_cast<int32_t>(i));
		}
	}
	if (target != nullptr) {
		fx(false);
		fx(true);
	}

	left = static_cast<int32_t>(DURATION);
}

// Java (:139-141). `left += duration` on an int is a narrowing compound
// assignment: (int)(left + duration), truncating toward zero.
void ScrollOfChallenge::ChallengeArena::extend(float duration) {
	left = static_cast<int32_t>(static_cast<float>(left) + duration);
}

// Java (:143-157).
bool ScrollOfChallenge::ChallengeArena::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ChallengeArena::act: target is null (Java dereferenced target.pos, "
			"ScrollOfChallenge.java:145)");
	}
	if (!arenaPositions.contains(target->pos)) {
		detach();
	}

	left--;
	// BuffIndicator.refreshHero() -- UI refresh only; BuffIndicator's static
	// instance plumbing is unported (BuffIndicator.h).
	if (left <= 0) {
		detach();
	}

	spend(TICK);
	return true;
}

// Java (:159-171). Only CellEmitter/ChallengeParticle work: pure VFX.
void ScrollOfChallenge::ChallengeArena::fx(bool on) {
	(void)on;
	// arenaEmitters (Java's ArrayList<Emitter>) has no headless state.
}

// Java (:84-86).
int32_t ScrollOfChallenge::ChallengeArena::icon() {
	return ui::BuffIndicator::ARMOR;
}

// Java (:89-91): icon.hardlight(1f, 0f, 0f).
void ScrollOfChallenge::ChallengeArena::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 0.0f, 0.0f);
}

// Java (:94-96).
float ScrollOfChallenge::ChallengeArena::iconFadePercent() {
	return spd::Math::max(
		0.0f, (DURATION - static_cast<float>(left)) / DURATION);
}

// Java (:99-101): Integer.toString(left).
spd::String ScrollOfChallenge::ChallengeArena::iconTextDisplay() {
	return spd::String(std::to_string(left));
}

// Java (:104-106): Messages.get(this, "desc", left).
spd::String ScrollOfChallenge::ChallengeArena::desc() {
	return messages::Messages::get(messageClass(), "desc", left);
}

// Java (:174-184).
void ScrollOfChallenge::ChallengeArena::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);

	std::vector<int> values;
	values.reserve(static_cast<size_t>(arenaPositions.size()));
	for (const int32_t position : arenaPositions) {
		values.push_back(position);
	}
	bundle.putIntArray(ARENA_POSITIONS, values);

	bundle.putInt(LEFT, left);
}

// Java (:186-197).
void ScrollOfChallenge::ChallengeArena::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);

	for (const int value : bundle.getIntArray(ARENA_POSITIONS)) {
		arenaPositions.add(value);
	}

	left = bundle.getInt(LEFT);
}

const char* ScrollOfChallenge::ChallengeArena::javaClassName() const {
	return kArenaName;
}

bool ScrollOfChallenge::ChallengeArena::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kArenaName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
ScrollOfChallenge::ChallengeArena::messageClass() const {
	static const messages::MessageClass kChain{
		kArenaName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfChallenge::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfChallenge::staticMessageClass() {
	static const messages::MessageClass kScrollOfChallengeClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfChallengeClass;
}

const messages::MessageClass* ScrollOfChallenge::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfChallenge::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfChallenge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge",
	ScrollOfChallenge);
const bool kRegisteredChallengeArena = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena",
	ScrollOfChallenge::ChallengeArena);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
