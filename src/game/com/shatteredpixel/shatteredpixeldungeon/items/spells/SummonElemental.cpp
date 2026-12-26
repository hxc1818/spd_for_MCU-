// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// SummonElemental (SPN v4.0.3), implementation. SummonElemental.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/SummonElemental.h"

#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Elemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/RainbowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShaftParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.SummonElemental";
const char* const kInvisAllyName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"SummonElemental$InvisAlly";

const char* const kAllyNewBornElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"Elemental$AllyNewBornElemental";
const char* const kFireElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"Elemental$FireElemental";
const char* const kFrostElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"Elemental$FrostElemental";
const char* const kShockElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"Elemental$ShockElemental";
const char* const kChaosElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"Elemental$ChaosElemental";

const char* const kPotionOfLiquidFlame =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfLiquidFlame";
const char* const kPotionOfFrost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost";
const char* const kScrollOfRecharging =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfRecharging";
const char* const kScrollOfTransmutation =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfTransmutation";

const char* const kSummonClass = "summon_class";

// Linker anchors: the Elemental subclasses are named only through dotted
// strings + the registry, so a static archive could drop their TUs and
// registrations. The never-invoked thunks keep them; the volatile reads in
// onCast() keep the thunks.
spd::Ref<actors::mobs::Elemental::AllyNewBornElemental>
	(*volatile const kLinkAllyNewBornElemental)() =
		[]() { return spd::makeRef<actors::mobs::Elemental::AllyNewBornElemental>(); };
spd::Ref<actors::mobs::Elemental::FireElemental>
	(*volatile const kLinkFireElemental)() =
		[]() { return spd::makeRef<actors::mobs::Elemental::FireElemental>(); };
spd::Ref<actors::mobs::Elemental::FrostElemental>
	(*volatile const kLinkFrostElemental)() =
		[]() { return spd::makeRef<actors::mobs::Elemental::FrostElemental>(); };
spd::Ref<actors::mobs::Elemental::ShockElemental>
	(*volatile const kLinkShockElemental)() =
		[]() { return spd::makeRef<actors::mobs::Elemental::ShockElemental>(); };
spd::Ref<actors::mobs::Elemental::ChaosElemental>
	(*volatile const kLinkChaosElemental)() =
		[]() { return spd::makeRef<actors::mobs::Elemental::ChaosElemental>(); };

// -fno-rtti `ch instanceof Elemental`: Char has no Mob/Elemental seam. Every
// Elemental subclass's binary name starts with the Elemental class name,
// followed by end-of-name or '$'.
bool isElemental(const actors::Char& ch) {
	const char* const prefix =
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental";
	const size_t len = std::strlen(prefix);
	if (std::strncmp(ch.javaClassName(), prefix, len) != 0) {
		return false;
	}
	const char next = ch.javaClassName()[len];
	return next == '\0' || next == '$';
}

SummonElemental::SelectItemHook selectItemHook = nullptr;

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

}  // namespace

// ---------------------------------------------------------------------------
// SummonElemental$InvisAlly (Java :209-...). The class is declared in the
// header; its methods live here.
// ---------------------------------------------------------------------------

// Java (:211-216).
void SummonElemental::InvisAlly::fx(bool on) {
	// target.sprite.add/remove(CharSprite.State.HEARTS)
	if (target != nullptr && target->sprite != nullptr) {
		if (on) {
			target->sprite->add(actors::sprites::CharSprite::State::HEARTS);
		} else {
			target->sprite->remove(actors::sprites::CharSprite::State::HEARTS);
		}
	}
}

const char* SummonElemental::InvisAlly::javaClassName() const {
	return kInvisAllyName;
}

bool SummonElemental::InvisAlly::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kInvisAllyName) == 0 ||
	       actors::buffs::AllyBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SummonElemental::InvisAlly::messageClass() const {
	static const messages::MessageClass kChain{
		kInvisAllyName, actors::buffs::AllyBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// SummonElemental.
// ---------------------------------------------------------------------------

// Java's instance initializer (:39-44).
SummonElemental::SummonElemental() {
	image_ = sprites::ItemSpriteSheet::SUMMON_ELE;
	summonClass_ = kAllyNewBornElemental;
	// Recipe.OUT_QUANTITY -- the nested Recipe is unported; its constant is 6.
	talentChance = 1.0f / 6.0f;
}

// Test seam (see SummonElemental.h).
void SummonElemental::setSelectItemHookForTest(SelectItemHook hook) {
	selectItemHook = hook;
}

// Java (:46-51).
spd::ArrayList<spd::String> SummonElemental::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Spell::actions(hero);
	actions.add(spd::String(AC_IMBUE));
	return actions;
}

// Java (:53-61).
void SummonElemental::execute(actors::hero::Hero* hero,
                              const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_IMBUE)) {
		selectItem();
	}
}

// Java (:63-113).
void SummonElemental::onCast(actors::hero::Hero& hero) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SummonElemental::onCast: curUser is null (Java NPE'd at "
			"curUser.pos, SummonElemental.java:65)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SummonElemental::onCast: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.passable, SummonElemental.java:68)");
	}

	(void)kLinkAllyNewBornElemental;
	(void)kLinkFireElemental;
	(void)kLinkFrostElemental;
	(void)kLinkShockElemental;
	(void)kLinkChaosElemental;

	std::vector<int32_t> spawnPoints;
	for (const int32_t offset :
	     com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int32_t p = hero.pos + offset;
		if (actors::Actor::findChar(p) == nullptr &&
		    Dungeon::level->passable[static_cast<size_t>(p)]) {
			spawnPoints.push_back(p);
		}
	}

	if (!spawnPoints.empty()) {
		for (const spd::Ref<actors::Actor>& actor :
		     actors::Actor::chars()) {
			actors::Char* const ch = actor->asChar();
			if (ch != nullptr && isElemental(*ch) &&
			    ch->buff(kInvisAllyName) != nullptr) {
				scrolls::ScrollOfTeleportation::appear(
					*ch, *Random::element(spawnPoints));
				actors::mobs::Elemental* const elemental =
					static_cast<actors::mobs::Elemental*>(ch);
				elemental->state = elemental->HUNTING;
				curUser->spendAndNext(actors::Actor::TICK);
				return;
			}
		}

		// Reflection.newInstance(summonClass).
		spd::Bundlable* const raw = spd::newInstance(summonClass_);
		if (raw == nullptr) {
			spd::throwJavaException(
				"ClassNotFoundException",
				"SummonElemental::onCast: no C++ class is registered under "
				"the Java name \"%s\"", summonClass_);
		}
		const spd::Ref<actors::mobs::Elemental> elemental(
			static_cast<actors::mobs::Elemental*>(raw));
		// GameScene.add(elemental): the scene's sprite add is rendering; the
		// state change is Actor.add (GameScene has no add() in this build).
		actors::Actor::add(elemental);
		actors::buffs::Buff::affect<SummonElemental::InvisAlly>(
			requireCharRef(*elemental, "SummonElemental::onCast"),
			kInvisAllyName);
		elemental->setSummonedALly();
		elemental->HP = elemental->HT;
		scrolls::ScrollOfTeleportation::appear(
			*elemental, *Random::element(spawnPoints));
		actors::buffs::Invisibility::dispel(*curUser);
		// Java: curUser.sprite.operate(curUser.pos);
		if (curUser->sprite != nullptr) {
			curUser->sprite->operate(curUser->pos);
		}
		curUser->spendAndNext(actors::Actor::TICK);

		// Java: detach(Dungeon.hero.belongings.backpack);
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SummonElemental::onCast: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.belongings, SummonElemental.java:123)");
		}
		detach(&Dungeon::hero->belongings.backpack);
		// Java: Catalog.countUse(getClass());
		if (const spd::Class* const cls = spd::findClass(kName)) {
			journal::Catalog::countUse(cls);
		}
		if (Random::Float() < talentChance) {
			const spd::Class* const cls = spd::findClass(kName);
			if (cls != nullptr) {
				actors::hero::talent::onScrollUsed(
					*curUser, curUser->pos, talentFactor, cls);
			}
		}

	} else {
		static const messages::MessageClass kSpiritHawkMsg{
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
			"huntress.SpiritHawk",
			nullptr};
		utils::GLog::w(messages::Messages::get(&kSpiritHawkMsg, "no_space"));
	}
}

// Java (:115-145).
spd::String SummonElemental::desc() {
	spd::String desc = Item::desc();
	desc = desc + "\n\n";

	if (std::strcmp(summonClass_, kAllyNewBornElemental) == 0) {
		desc = desc + messages::Messages::get(messageClass(), "desc_newborn");
	}
	if (std::strcmp(summonClass_, kFireElemental) == 0) {
		desc = desc + messages::Messages::get(messageClass(), "desc_fire");
	}
	if (std::strcmp(summonClass_, kFrostElemental) == 0) {
		desc = desc + messages::Messages::get(messageClass(), "desc_frost");
	}
	if (std::strcmp(summonClass_, kShockElemental) == 0) {
		desc = desc + messages::Messages::get(messageClass(), "desc_shock");
	}
	if (std::strcmp(summonClass_, kChaosElemental) == 0) {
		desc = desc + messages::Messages::get(messageClass(), "desc_chaos");
	}

	return desc;
}

const char* SummonElemental::summonClassName() const {
	return summonClass_;
}

// Java (:147-152).
void SummonElemental::storeInBundle(spd::Bundle& bundle) const {
	Spell::storeInBundle(bundle);
	// Java writes the Class object; putClass writes Java's "class <name>"
	// spelling. The local entry is only a name carrier (no factory).
	const spd::Class summonClassEntry{summonClass_, nullptr};
	bundle.putClass(kSummonClass, &summonClassEntry);
}

// Java (:154-170).
void SummonElemental::restoreFromBundle(spd::Bundle& bundle) {
	Spell::restoreFromBundle(bundle);
	if (bundle.contains(kSummonClass)) {
		const spd::Class* const cls = bundle.getClass(kSummonClass);
		if (cls == nullptr) {
			spd::throwJavaException(
				"ClassNotFoundException",
				"SummonElemental::restoreFromBundle: the saved summon class "
				"is not registered in this build");
		}
		summonClass_ = cls->name;
	}
	if (summonClass_ == kAllyNewBornElemental) image_ = sprites::ItemSpriteSheet::SUMMON_ELE;
	else if (summonClass_ == kFireElemental) image_ = sprites::ItemSpriteSheet::SUMMON_ELE_FIRE;
	else if (summonClass_ == kFrostElemental) image_ = sprites::ItemSpriteSheet::SUMMON_ELE_FROST;
	else if (summonClass_ == kShockElemental) image_ = sprites::ItemSpriteSheet::SUMMON_ELE_SHOCK;
	else if (summonClass_ == kChaosElemental) image_ = sprites::ItemSpriteSheet::SUMMON_ELE_CHAOS;
}

// Java (:172-174).
spd::String SummonElemental::textPrompt() {
	return messages::Messages::get(messageClass(), "imbue_prompt");
}

// Java (:176-181).
bool SummonElemental::itemSelectable(Item& item) {
	return item.isIdentified() &&
	       (item.isInstanceOf(kPotionOfLiquidFlame) ||
	        item.isInstanceOf(kPotionOfFrost) ||
	        item.isInstanceOf(kScrollOfRecharging) ||
	        item.isInstanceOf(kScrollOfTransmutation));
}

// Java (:183-207).
void SummonElemental::onSelect(Item* item) {
	if (item == nullptr) {
		return;
	}
	// Java: item.detach(Dungeon.hero.belongings.backpack);
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SummonElemental::onSelect: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.belongings, SummonElemental.java:200)");
	}
	item->detach(&Dungeon::hero->belongings.backpack);

	actors::hero::Hero* const user = curUser;
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SummonElemental::onSelect: curUser is null (Java NPE'd at "
			"curUser.sprite, SummonElemental.java:203)");
	}

	// The image assignment per family is an unported asset id; the emitter
	// bursts are VFX and run when the hero has a sprite.
	watabou::noosa::particles::Emitter::Factory* burst = nullptr;
	int burstCount = 12;
	if (item->isInstanceOf(kPotionOfLiquidFlame)) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::BURNING);
		burst = effects::particles::FlameParticle::FACTORY;
		image_ = sprites::ItemSpriteSheet::SUMMON_ELE_FIRE;
		summonClass_ = kFireElemental;
	} else if (item->isInstanceOf(kPotionOfFrost)) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::SHATTER);
		burst = effects::MagicMissile::MagicParticle::FACTORY;
		image_ = sprites::ItemSpriteSheet::SUMMON_ELE_FROST;
		summonClass_ = kFrostElemental;
	} else if (item->isInstanceOf(kScrollOfRecharging)) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
		burst = effects::particles::ShaftParticle::FACTORY;
		image_ = sprites::ItemSpriteSheet::SUMMON_ELE_SHOCK;
		summonClass_ = kShockElemental;
	} else if (item->isInstanceOf(kScrollOfTransmutation)) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
		burst = effects::particles::RainbowParticle::BURST;
		image_ = sprites::ItemSpriteSheet::SUMMON_ELE_CHAOS;
		summonClass_ = kChaosElemental;
	}

	// Java: curUser.sprite.operate(curUser.pos);
	if (user->sprite != nullptr) {
		user->sprite->operate(user->pos);
		if (burst != nullptr) {
			watabou::noosa::particles::Emitter* const emitter =
				user->sprite->emitter();
			if (emitter != nullptr) {
				emitter->burst(burst, burstCount);
			}
		}
	}

	Item::updateQuickslot();
}

// Java: GameScene.selectItem(selector). The hook replaces the UI; the real
// WndBag adapter forwards to the plain selector methods.
void SummonElemental::selectItem() {
	if (selectItemHook != nullptr) {
		selectItemHook(*this);
		return;
	}

	// Java's public WndBag.ItemSelector `selector` (:179-231).
	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(SummonElemental& spell) : spell_(spell) {}

		std::string textPrompt() override { return spell_.textPrompt().str(); }

		bool itemSelectable(spd::Ref<Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SummonElemental::Selector::itemSelectable: item is null "
					"(Java NPE'd in itemSelectable)");
			}
			return spell_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<Item> item) override {
			spell_.onSelect(item.get());
		}

	private:
		SummonElemental& spell_;
	};

	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* SummonElemental::javaClassName() const {
	return kName;
}

const messages::MessageClass* SummonElemental::staticMessageClass() {
	static const messages::MessageClass kSummonElementalClass{
		kName, Spell::staticMessageClass()};
	return &kSummonElementalClass;
}

const messages::MessageClass* SummonElemental::messageClass() const {
	return staticMessageClass();
}

bool SummonElemental::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Spell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredSummonElemental = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.SummonElemental",
	SummonElemental);
const bool kRegisteredInvisAlly = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells."
	"SummonElemental$InvisAlly",
	SummonElemental::InvisAlly);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
