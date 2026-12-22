// SPD-MCU -- port of ...actors.mobs.npcs.RatKing (SPN v4.0.3),
// implementation. RatKing.h owns the scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/RatKing.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/Ratmogrify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KingsCrown.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatKingSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/Holiday.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing";
const char* const kKingsCrown =
	"com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown";
const char* const kRatmogrify =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify";

// The Messages class chain RatKing.java walks: RatKing -> NPC -> Mob -> Char
// -> Actor -> java.lang.Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
const messages::MessageClass kMobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob", &kCharClass};
const messages::MessageClass kNpcClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
	&kMobClass};
const messages::MessageClass kRatKingClass{kName, &kNpcClass};

// Java's anonymous WndOptions subclass inside interact() (:137-158).
class CrownOptions : public windows::WndOptions {
public:
	CrownOptions(spd::Ref<watabou::noosa::Image> icon,
	             const std::string& title, const std::string& message,
	             const std::vector<std::string>& options,
	             spd::Ref<RatKing> king, spd::Ref<items::KingsCrown> crown)
	    : WndOptions(std::move(icon), title, message, options),
	      king_(std::move(king)),
	      crown_(std::move(crown)) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (index == 0) {
			// Java: crown.upgradeArmor(Dungeon.hero,
			//     Dungeon.hero.belongings.armor(), new Ratmogrify());
			crown_->upgradeArmor(
				Dungeon::hero.get(), Dungeon::hero->belongings.armor().get(),
				spd::makeRef<hero::abilities::Ratmogrify>());
			// Java: Statistics.qualifiedForRandomVictoryBadge = false;
			Statistics::qualifiedForRandomVictoryBadge = false;
			// Java: ((RatKingSprite)sprite).resetAnims();
			// The sprite class of this mob is RatKingSprite (-fno-rtti has no
			// `instanceof`); headless has no sprite to reset.
			if (static_cast<Char&>(*king_).sprite != nullptr) {
				static_cast<sprites::RatKingSprite*>(
					static_cast<Char&>(*king_).sprite)
					->resetAnims();
			}
			// Java: yell(Messages.get(RatKing.class, "crown_thankyou"));
			king_->yell(messages::Messages::get(&kRatKingClass,
			                                    "crown_thankyou"));
		} else if (index == 1) {
			// Java: GameScene.show(new WndInfoArmorAbility(
			//     Dungeon.hero.heroClass, new Ratmogrify()));
			hero::abilities::Ratmogrify ability;
			scenes::GameScene::show(
				spd::makeRef<windows::WndInfoArmorAbility>(
					Dungeon::hero->heroClass, ability));
		} else {
			// Java: yell(Messages.get(RatKing.class, "crown_fine"));
			king_->yell(messages::Messages::get(&kRatKingClass, "crown_fine"));
		}
	}

private:
	spd::Ref<RatKing> king_;
	spd::Ref<items::KingsCrown> crown_;
};

}  // namespace

// Java's instance initializer (:43-47).
RatKing::RatKing() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.RatKingSprite";

	state = SLEEPING;
}

// Java: @Override public int defenseSkill( Char enemy ) (:49-52)
int32_t RatKing::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public float speed() (:54-57)
float RatKing::speed() {
	return 2.0f;
}

// Java: @Override protected Char chooseEnemy() (:59-62) -- return null;
Char* RatKing::chooseEnemy() {
	return nullptr;
}

// Java: @Override public void damage( int dmg, Object src ) (:64-67)
void RatKing::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
	// do nothing
}

// Java: @Override public boolean add( Buff buff ) (:69-72)
bool RatKing::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:74-77)
bool RatKing::reset() {
	return true;
}

// Java: @Override protected void onAdd() (:81-87). Verbatim: Mob::onAdd()
// clears firstAdded, so the yell condition is dead code in Java too.
void RatKing::onAdd() {
	Mob::onAdd();
	if (firstAdded && Dungeon::depth != 5) {
		// Java: yell( Messages.get(this, "confused") );
		yell(messages::Messages::get(&kRatKingClass, "confused"));
	}
}

// Java: @Override public Notes.Landmark landmark() (:89-92)
const char* RatKing::landmark() {
	return Dungeon::depth == 5
	           ? "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	             "Landmark.RAT_KING"
	           : nullptr;
}

// Java: @Override protected boolean act() (:94-112).
bool RatKing::act() {
	levels::Level& level = [&]() -> levels::Level& {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"RatKing::act(): Dungeon.level is null");
		}
		return *Dungeon::level;
	}();

	if (Dungeon::depth < 5) {
		if (pos == level.exit()) {
			destroy();
			// Java: sprite.killAndErase(); -- CharSprite::killAndErase is
			// ported; headless has no sprite.
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->killAndErase();
			}
		} else {
			target = level.exit();
		}
	} else if (Dungeon::depth > 5) {
		if (pos == level.entrance()) {
			destroy();
			// Java: sprite.killAndErase();
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->killAndErase();
			}
		} else {
			target = level.entrance();
		}
	}
	return NPC::act();
}

// Java: @Override public boolean interact(Char c) (:116-168).
bool RatKing::interact(Char* c) {
	// Java: sprite.turnTo( pos, c.pos ); -- real with a linked sprite.
	if (static_cast<Char&>(*this).sprite != nullptr && c != nullptr) {
		static_cast<Char&>(*this).sprite->turnTo(pos, c->pos);
	}

	if (c != Dungeon::hero.get()) {
		return NPC::interact(c);
	}

	const spd::Ref<items::Item> crown =
		Dungeon::hero->belongings.getItem(kKingsCrown);
	if (state == SLEEPING) {
		notice();
		// Java: yell( Messages.get(this, "not_sleeping") );
		yell(messages::Messages::get(&kRatKingClass, "not_sleeping"));
		state = WANDERING;
	} else if (crown != nullptr) {
		if (Dungeon::hero->belongings.armor() == nullptr) {
			// Java: yell( Messages.get(RatKing.class, "crown_clothes") );
			yell(messages::Messages::get(&kRatKingClass, "crown_clothes"));
		} else {
			// Java: Badges.validateRatmogrify();
			Badges::validateRatmogrify();
			// Java: Game.runOnRenderThread(new Callback() { ... }); -- the
			// port runs render-thread callbacks inline.
			if (weak_from_this().expired()) {
				spd::throwJavaException(
					"IllegalStateException",
					"RatKing::interact(): this RatKing has no shared owner; "
					"construct it with spd::makeRef or the class registry");
			}
			std::vector<std::string> options{
				messages::Messages::get(&kRatKingClass, "crown_yes").str(),
				messages::Messages::get(&kRatKingClass, "crown_info").str(),
				messages::Messages::get(&kRatKingClass, "crown_no").str()};
			// Java: sprite() as the window icon -- a fresh sprite instance.
			spd::Ref<watabou::noosa::Image> icon;
			if (spd::Ref<sprites::CharSprite> const fresh = newSprite()) {
				icon = fresh;
			}
			scenes::GameScene::show(spd::makeRef<CrownOptions>(
				icon,
				messages::Messages::titleCase(
					messages::Messages::get(&kRatKingClass, "name"))
					.str(),
				messages::Messages::get(&kRatKingClass, "crown_desc").str(),
				options, std::static_pointer_cast<RatKing>(shared_from_this()),
				std::static_pointer_cast<items::KingsCrown>(crown)));
		}
	} else if (Dungeon::hero->armorAbility != nullptr &&
	           std::strcmp(Dungeon::hero->armorAbility->javaClassName(),
	                       kRatmogrify) == 0) {
		// Java: yell( Messages.get(RatKing.class, "crown_after") );
		yell(messages::Messages::get(&kRatKingClass, "crown_after"));
	} else {
		// Java: yell( Messages.get(this, "what_is_it") );
		yell(messages::Messages::get(&kRatKingClass, "what_is_it"));
	}
	return true;
}

// Java: @Override public String description() (:170-181).
spd::String RatKing::description() {
	if (Dungeon::hero != nullptr && Dungeon::hero->armorAbility != nullptr &&
	    std::strcmp(Dungeon::hero->armorAbility->javaClassName(), kRatmogrify) ==
	        0) {
		return messages::Messages::get(&kRatKingClass, "desc_crown");
	}
	// Java: else if (Holiday.getCurrentHoliday() == Holiday.APRIL_FOOLS) ...
	//       else if (... WINTER_HOLIDAYS) ...
	//       else return super.description();
	// super.description() is Messages.get(this, "desc"); with this Message
	// chain that resolves to ratking.desc, so the exact Java result is
	// returned here instead of Mob's no-RTTI refusal.
	const utils::Holiday::Type holiday = utils::Holiday::getCurrentHoliday();
	if (holiday == utils::Holiday::Type::APRIL_FOOLS) {
		return messages::Messages::get(&kRatKingClass, "desc_birthday");
	}
	if (holiday == utils::Holiday::Type::WINTER_HOLIDAYS) {
		return messages::Messages::get(&kRatKingClass, "desc_winter");
	}
	return messages::Messages::get(&kRatKingClass, "desc");
}

const char* RatKing::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing", RatKing);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
