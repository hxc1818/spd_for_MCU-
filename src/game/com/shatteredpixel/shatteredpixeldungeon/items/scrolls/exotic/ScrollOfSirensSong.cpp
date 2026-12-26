// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfSirensSong (SPN v4.0.3), implementation.
// ScrollOfSirensSong.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfSirensSong.h"

#include <cstring>
#include <optional>
#include <string>
#include <utility>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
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
	"ScrollOfSirensSong";
const char* const kEnthralledName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfSirensSong$Enthralled";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";

// Linker anchor: the targeter names Charm through affect<T>() only, so a
// static archive could drop Charm.cpp and its registration. The
// never-invoked thunk keeps it; the volatile read in onCellSelected() keeps
// the thunk.
spd::Ref<actors::buffs::Charm> (*volatile const kLinkCharm)() =
	[]() { return spd::makeRef<actors::buffs::Charm>(); };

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

bool ScrollOfSirensSong::identifiedByUse = false;
ScrollOfSirensSong::SelectCellHook ScrollOfSirensSong::selectCellHook =
	nullptr;

ScrollOfSirensSong::ScrollOfSirensSong() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_SIREN;
	// icon = ItemSpriteSheet.Icons.SCROLL_SIREN -- unported asset id.
}

// Test seam (see the header).
void ScrollOfSirensSong::setSelectCellHookForTest(SelectCellHook hook) {
	selectCellHook = hook;
}

// Java (:47-58).
void ScrollOfSirensSong::doRead() {
	if (!isKnown()) {
		// Java's identify() is Item's final no-arg form; Scroll only overrides
		// identify(boolean), which would otherwise hide it here.
		Item::identify();
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfSirensSong::doRead: curUser is null (Java NPE'd at "
				"curUser.belongings, ScrollOfSirensSong.java:51)");
		}
		// curItem = detach(curUser.belongings.backpack): skipped, no Backpack
		// Bag (the sibling scrolls' policy).
		identifiedByUse = true;
	} else {
		identifiedByUse = false;
	}

	selectCell();
}

// Java: GameScene.selectCell(targeter). The hook replaces the UI in tests.
void ScrollOfSirensSong::selectCell() {
	if (selectCellHook != nullptr) {
		selectCellHook(*this);
		return;
	}

	// Java's anonymous CellSelector.Listener (:62-123).
	class Targeter : public scenes::CellSelector::Listener {
	public:
		explicit Targeter(spd::Ref<ScrollOfSirensSong> scroll)
		    : scroll_(std::move(scroll)) {}

		void onSelect(std::optional<int32_t> cell) override {
			scroll_->onCellSelected(cell);
		}

		std::string prompt() override {
			return messages::Messages::get(
			           ScrollOfSirensSong::staticMessageClass(), "prompt")
			    .str();
		}

	private:
		spd::Ref<ScrollOfSirensSong> scroll_;
	};

	const spd::Ref<ScrollOfSirensSong> self =
		std::static_pointer_cast<ScrollOfSirensSong>(selfRef());
	scenes::GameScene::selectCell(spd::makeRef<Targeter>(self));
}

// Java targeter.onSelect (:62-120).
void ScrollOfSirensSong::onCellSelected(std::optional<int32_t> cell) {
	if (!cell.has_value() && isKnown()) {
		return;
	}

	actors::mobs::Mob* target = nullptr;
	if (cell.has_value()) {
		actors::Char* const ch = actors::Actor::findChar(*cell);
		// Java: ch != null && ch.alignment != ALLY && ch instanceof Mob.
		// Hero and Mob are the only Char subclasses in the port, so a
		// non-Hero Char is a Mob (Dread.h's seam).
		if (ch != nullptr && ch->alignment != actors::Char::Alignment::ALLY &&
		    ch->asHero() == nullptr) {
			target = static_cast<actors::mobs::Mob*>(ch);
		}
	}

	if (target == nullptr && !anonymous && !identifiedByUse) {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "cancel"));
		return;
	}

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfSirensSong::onCellSelected: curUser is null (Java NPE'd "
			"at curUser.id/curUser.sprite, ScrollOfSirensSong.java:85-120)");
	}
	// curUser.sprite.centerEmitter().start(Speck.HEART, 0.2f, 5) -- VFX.
	// Sample CHARMS/LULLABY -- audio.

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfSirensSong::onCellSelected: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.mobs, ScrollOfSirensSong.java:92)");
	}
	levels::Level& level = *Dungeon::level;
	const int32_t readerId = curUser->id();

	(void)kLinkCharm;
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		if (heroFovAt(level, mob->pos, "ScrollOfSirensSong::onCellSelected") &&
		    mob.get() != target &&
		    mob->alignment != actors::Char::Alignment::ALLY) {
			actors::buffs::Buff::affect<actors::buffs::Charm>(
				std::static_pointer_cast<actors::Char>(mob), kCharm,
				actors::buffs::Charm::DURATION)
				->object = readerId;
			// mob.sprite.centerEmitter().start(Speck.HEART, ...) -- VFX.
		}
	}

	if (target != nullptr) {
		// Java: if (!target.isImmune(Enthralled.class))
		//           AllyBuff.affectAndLoot(target, curUser, Enthralled.class);
		//       else Buff.affect(target, Charm.class, DURATION).object = ...
		if (!target->isImmune(actors::Char::DamageSource(kEnthralledName))) {
			actors::buffs::AllyBuff::affectAndLoot(*target, *curUser,
			                                      kEnthralledName);
		} else {
			actors::buffs::Buff::affect<actors::buffs::Charm>(
				requireCharRef(*target, "ScrollOfSirensSong::onCellSelected"),
				kCharm, actors::buffs::Charm::DURATION)
				->object = readerId;
		}
		// target.sprite.centerEmitter().burst(Speck.HEART, 10) -- VFX.
	} else {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "no_target"));
	}

	if (!identifiedByUse) {
		// curItem.detach(curUser.belongings.backpack) -- no Backpack Bag.
	}
	identifiedByUse = false;

	if (curUser->sprite != nullptr) {
		readAnimation();
	}
}

// ---------------------------------------------------------------------------
// Enthralled (:125-141)
// ---------------------------------------------------------------------------

// Java's instance initializer (:127-130).
ScrollOfSirensSong::Enthralled::Enthralled() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java (:132-137): target.sprite.add/remove(CharSprite.State.HEARTS).
void ScrollOfSirensSong::Enthralled::fx(bool on) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Enthralled::fx: target is null (Java dereferenced target.sprite, "
			"ScrollOfSirensSong.java:134)");
	}
	if (target->sprite != nullptr) {
		if (on) {
			target->sprite->add(actors::sprites::CharSprite::State::HEARTS);
		} else {
			target->sprite->remove(actors::sprites::CharSprite::State::HEARTS);
		}
	}
}

// Java (:139-141).
int32_t ScrollOfSirensSong::Enthralled::icon() {
	return ui::BuffIndicator::HEART;
}

const char* ScrollOfSirensSong::Enthralled::javaClassName() const {
	return kEnthralledName;
}

bool ScrollOfSirensSong::Enthralled::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kEnthralledName) == 0 ||
	       actors::buffs::AllyBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
ScrollOfSirensSong::Enthralled::messageClass() const {
	static const messages::MessageClass kChain{
		kEnthralledName, actors::buffs::AllyBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfSirensSong::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfSirensSong::staticMessageClass() {
	static const messages::MessageClass kScrollOfSirensSongClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfSirensSongClass;
}

const messages::MessageClass* ScrollOfSirensSong::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfSirensSong::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfSirensSong = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfSirensSong",
	ScrollOfSirensSong);
const bool kRegisteredEnthralled = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfSirensSong$Enthralled",
	ScrollOfSirensSong::Enthralled);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
