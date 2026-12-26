// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfPsionicBlast (SPN v4.0.3), implementation.
// ScrollOfPsionicBlast.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPsionicBlast.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"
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
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfPsionicBlast";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";

// Linker anchors: doRead() names both buffs through prolong<T>() only, so a
// static archive could drop their TUs and registrations. The never-invoked
// thunks keep them; the volatile reads in doRead() keep the thunks.
spd::Ref<actors::buffs::Blindness> (*volatile const kLinkBlindness)() =
	[]() { return spd::makeRef<actors::buffs::Blindness>(); };
spd::Ref<actors::buffs::Weakness> (*volatile const kLinkWeakness)() =
	[]() { return spd::makeRef<actors::buffs::Weakness>(); };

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

// Java's implicit constructor (:42-44 sets only the icon).
ScrollOfPsionicBlast::ScrollOfPsionicBlast() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_PSIBLAST;
	// icon = ItemSpriteSheet.Icons.SCROLL_PSIBLAST -- unported asset id.
}

// Java (:47-88).
void ScrollOfPsionicBlast::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfPsionicBlast::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfPsionicBlast.java:49)");
	}
	detach(&curUser->belongings.backpack);
	scenes::GameScene::flash(static_cast<int>(0x80FFFFFFu));
	// Sample.INSTANCE.play(Assets.Sounds.BLAST) -- audio.
	utils::GLog::i(messages::Messages::get(
		ScrollOfRetribution::staticMessageClass(), "blast"));

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfPsionicBlast::doRead: Dungeon.level is null (Java NPE'd "
			"at Dungeon.level.mobs, ScrollOfPsionicBlast.java:61)");
	}
	levels::Level& level = *Dungeon::level;

	std::vector<spd::Ref<actors::mobs::Mob>> targets;
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		if (heroFovAt(level, mob->pos, "ScrollOfPsionicBlast::doRead")) {
			targets.push_back(mob);
		}
	}

	(void)kLinkBlindness;
	(void)kLinkWeakness;
	const actors::Char::DamageSource source(javaClassName());
	for (const spd::Ref<actors::mobs::Mob>& mob : targets) {
		// Java: always kills non-resistant enemies; resistant ones take
		// 50% current HP at full health, scaling to 75% at 1/2 HP and 100%
		// at 1/3 HP.
		mob->damage(
			spd::Math::round(static_cast<float>(mob->HT) / 2.0f +
			                 static_cast<float>(mob->HP) / 2.0f),
			source);
		if (mob->isAlive()) {
			actors::buffs::Buff::prolong<actors::buffs::Blindness>(
				mob, kBlindness, actors::buffs::Blindness::DURATION);
		}
	}

	// Java's double pow: (float) Math.pow(0.9, targets.size()).
	const float scale =
		0.5f * static_cast<float>(spd::Math::pow(
		           0.9, static_cast<double>(targets.size())));
	const int32_t selfDamage = spd::Math::max(
		0, spd::Math::round(static_cast<float>(curUser->HT) * scale));
	curUser->damage(selfDamage, source);

	if (curUser->isAlive()) {
		const spd::Ref<actors::Char> heroRef =
			requireCharRef(*curUser, "ScrollOfPsionicBlast::doRead");
		actors::buffs::Buff::prolong<actors::buffs::Blindness>(
			heroRef, kBlindness, actors::buffs::Blindness::DURATION);
		actors::buffs::Buff::prolong<actors::buffs::Weakness>(
			heroRef, kWeakness, actors::buffs::Weakness::DURATION * 5.0f);
		// Dungeon.observe() -- real; its unported sight family is a loud
		// stub unless a test installs the observe hook.
		Dungeon::observe();
		if (curUser->sprite != nullptr) {
			readAnimation();
		}
	} else {
		// Java (:79-83).
		Badges::validateDeathFromFriendlyMagic();
		Dungeon::fail(spd::findClass(javaClassName()));
		utils::GLog::n(
			messages::Messages::get(messageClass(), "ondeath"));
	}

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfPsionicBlast::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfPsionicBlast::staticMessageClass() {
	static const messages::MessageClass kScrollOfPsionicBlastClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfPsionicBlastClass;
}

const messages::MessageClass* ScrollOfPsionicBlast::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfPsionicBlast::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfPsionicBlast = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfPsionicBlast",
	ScrollOfPsionicBlast);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
