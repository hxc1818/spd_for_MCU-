// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ShardOfOblivion (SPN v4.0.3), implementation. ShardOfOblivion.h owns the
// port's scope, seams and reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"

#include <algorithm>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
// Ring.h re-declares Ring::RingBuff (a pre-existing warning: Ring.cpp itself
// emits it). The header belongs to another batch, so this TU suppresses that
// one warning instead of editing it.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wredeclared-class-member"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#pragma clang diagnostic pop
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ShardOfOblivion";
const char* const kWandUseTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ShardOfOblivion$WandUseTracker";
const char* const kThrownUseTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ShardOfOblivion$ThrownUseTracker";

// BuffIndicator.java:138, public static final int THROWN_WEP = 85. The
// ported BuffIndicator surface (ui/BuffIndicator.h) does not carry it yet, so
// the exact Java value is kept here until that batch adds it.
constexpr int32_t kThrownWep = 85;

}  // namespace

ShardOfOblivion::ShardOfOblivion() {
	image_ = sprites::ItemSpriteSheet::OBLIVION_SHARD;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:55-59).
int32_t ShardOfOblivion::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:61-68).
spd::String ShardOfOblivion::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(messageClass(), "stats_desc",
		                              buffedLvl() + 1);
	}
	return messages::Messages::get(messageClass(), "stats_desc", 1);
}

// Java (:70-75).
spd::ArrayList<spd::String> ShardOfOblivion::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_IDENTIFY));
	return actions;
}

// Java (:77-86). The selector half is the seam documented in the header.
void ShardOfOblivion::execute(actors::hero::Hero* hero,
                             const spd::String& action) {
	if (action.equals(AC_IDENTIFY)) {
		curUser = hero;
		curItem = selfRef();
		// SEAM: GameScene.selectItem(identifySelector) -- WndBag and the
		// selector UI are unported, so identifySelector cannot be declared
		// (see the header note).
		return;
	}
	Item::execute(hero, action);
}

// Java (:138-140).
bool ShardOfOblivion::passiveIDDisabled() {
	return trinketLevel(kName) >= 0;
}

// Java (:192-194).
float ShardOfOblivion::lootChanceMultiplier() {
	return lootChanceMultiplier(trinketLevel(kName));
}

// Java (:196-225).
float ShardOfOblivion::lootChanceMultiplier(int32_t level) {
	if (level < 0) return 1.0f;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ShardOfOblivion::lootChanceMultiplier: Dungeon.hero is null "
			"(Java NPE'd at Dungeon.hero.belongings, ShardOfOblivion.java:200)");
	}

	int32_t wornUnIDed = 0;
	if (Dungeon::hero->belongings.weapon() != nullptr &&
	    !Dungeon::hero->belongings.weapon()->isIdentified()) {
		wornUnIDed++;
	}
	if (Dungeon::hero->belongings.secondWep() != nullptr &&
	    !Dungeon::hero->belongings.secondWep()->isIdentified()) {
		wornUnIDed++;
	}
	if (Dungeon::hero->belongings.armor() != nullptr &&
	    !Dungeon::hero->belongings.armor()->isIdentified()) {
		wornUnIDed++;
	}
	if (Dungeon::hero->belongings.ring() != nullptr &&
	    !Dungeon::hero->belongings.ring()->isIdentified()) {
		wornUnIDed++;
	}
	if (Dungeon::hero->belongings.misc() != nullptr &&
	    !Dungeon::hero->belongings.misc()->isIdentified()) {
		wornUnIDed++;
	}
	if (Dungeon::hero->buff(kWandUseTracker) != nullptr) {
		wornUnIDed++;
	}
	if (Dungeon::hero->buff(kThrownUseTracker) != nullptr) {
		wornUnIDed++;
	}

	wornUnIDed = std::min(wornUnIDed, level + 1);
	return 1.0f + 0.2f * wornUnIDed;
}

// ---------------------------------------------------------------------------
// WandUseTracker (Java :142-165).
// ---------------------------------------------------------------------------

// Java (:148).
float ShardOfOblivion::WandUseTracker::DURATION = 50.0f;

ShardOfOblivion::WandUseTracker::WandUseTracker() {
	type = buffType::POSITIVE;
}

// Java (:150-153).
int32_t ShardOfOblivion::WandUseTracker::icon() {
	return ui::BuffIndicator::WAND;
}

// Java (:155-158): icon.hardlight(0, 0.6f, 1).
void ShardOfOblivion::WandUseTracker::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 0.6f, 1.0f);
}

// Java (:160-163).
float ShardOfOblivion::WandUseTracker::iconFadePercent() {
	return std::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* ShardOfOblivion::WandUseTracker::javaClassName() const {
	return kWandUseTracker;
}

bool ShardOfOblivion::WandUseTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kWandUseTracker) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
ShardOfOblivion::WandUseTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kWandUseTracker, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ThrownUseTracker (Java :167-190).
// ---------------------------------------------------------------------------

// Java (:173).
float ShardOfOblivion::ThrownUseTracker::DURATION = 50.0f;

ShardOfOblivion::ThrownUseTracker::ThrownUseTracker() {
	type = buffType::POSITIVE;
}

// Java (:175-178). BuffIndicator.THROWN_WEP is not ported yet; see kThrownWep.
int32_t ShardOfOblivion::ThrownUseTracker::icon() {
	return kThrownWep;
}

// Java (:180-183): icon.hardlight(0, 0.6f, 1).
void ShardOfOblivion::ThrownUseTracker::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 0.6f, 1.0f);
}

// Java (:185-188).
float ShardOfOblivion::ThrownUseTracker::iconFadePercent() {
	return std::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

const char* ShardOfOblivion::ThrownUseTracker::javaClassName() const {
	return kThrownUseTracker;
}

bool ShardOfOblivion::ThrownUseTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kThrownUseTracker) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
ShardOfOblivion::ThrownUseTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kThrownUseTracker, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ShardOfOblivion::javaClassName() const {
	return kName;
}

const messages::MessageClass* ShardOfOblivion::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* ShardOfOblivion::messageClass() const {
	return staticMessageClass();
}

bool ShardOfOblivion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ShardOfOblivion",
	ShardOfOblivion);

const bool kWandUseTrackerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ShardOfOblivion$WandUseTracker",
	ShardOfOblivion::WandUseTracker);

const bool kThrownUseTrackerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ShardOfOblivion$ThrownUseTracker",
	ShardOfOblivion::ThrownUseTracker);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
