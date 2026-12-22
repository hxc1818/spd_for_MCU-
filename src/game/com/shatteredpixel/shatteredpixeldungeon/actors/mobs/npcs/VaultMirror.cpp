// SPD-MCU -- port of ...actors.mobs.npcs.VaultMirror (SPN v4.0.3),
// implementation. VaultMirror.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/VaultMirror.h"

#include <cstddef>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CloakOfShadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultMirror";
const char* const kMirrorSwordName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	"VaultMirror$MirrorSword";

// Java: private static final String REWARD = "reward"; (:180). The spelling is
// the save format.
const char* const REWARD = "reward";

// The Messages class chain VaultMirror.java walks: VaultMirror -> NPC -> Mob
// -> Char -> Actor -> java.lang.Object.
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
const messages::MessageClass kVaultMirrorClass{kName, &kNpcClass};
// Messages.get(Dungeon.hero, ...) chain: Hero -> Char -> Actor -> Object.
const messages::MessageClass kHeroClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", &kCharClass};

// Java's anonymous WndOptions subclass in interact() (:132-150).
class MirrorOptions : public windows::WndOptions {
public:
	MirrorOptions(spd::Ref<watabou::noosa::Image> icon,
	              const std::string& title, const std::string& message,
	              const std::vector<std::string>& options,
	              VaultMirror* mirror, hero::Hero* hero)
	    : WndOptions(std::move(icon), title, message, options),
	      mirror_(mirror),
	      hero_(hero) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (index != 0) {
			return;
		}
		// Java: GameScene.show(new WndTitledMessage(sprite(),
		//     Messages.titleCase(name()), Messages.get(VaultMirror.class,
		//     "scene_take")));
		spd::Ref<watabou::noosa::Image> icon;
		if (spd::Ref<actors::sprites::CharSprite> const fresh =
		        mirror_->newSprite()) {
			icon = fresh;
		}
		scenes::GameScene::show(spd::makeRef<windows::WndTitledMessage>(
			icon,
			messages::Messages::titleCase(
				messages::Messages::get(&kVaultMirrorClass, "name"))
				.str(),
			messages::Messages::get(&kVaultMirrorClass, "scene_take").str()));

		// Java: if (reward.doPickUp((Hero) c)) { GLog.i( Messages.capitalize(
		//     Messages.get(Dungeon.hero, "you_now_have", reward.name())) ); }
		//     else { Dungeon.level.drop(reward, c.pos).sprite.drop(); }
		const spd::Ref<items::Item> reward = mirror_->reward;
		if (reward->doPickUp(hero_)) {
			utils::GLog::i(
				messages::Messages::capitalize(messages::Messages::get(
					&kHeroClass, "you_now_have", reward->name()))
					.str());
		} else {
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"MirrorOptions::onSelect(): Dungeon.level is null "
					"(VaultMirror.java:144)");
			}
			spd::Ref<items::Heap> dropped =
				Dungeon::level->drop(reward, hero_->pos);
			if (dropped != nullptr && dropped->sprite != nullptr) {
				dropped->sprite->drop();
			}
		}
		// Java: Imp.Quest.mirrorUsed = true; reward = null;
		Imp::Quest::mirrorUsed = true;
		mirror_->reward = nullptr;
	}

private:
	VaultMirror* mirror_;
	hero::Hero* hero_;
};

// Dungeon.level for Java's direct dereference. Named levelOrThrow, never
// requireLevel: Mob's private requireLevel() would hide a same-named helper.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initialiser (:52-57). NPC's initializer ran first.
VaultMirror::VaultMirror() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.VaultMirrorSprite";
	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::OBJECT);
}

// Java: @Override protected void throwItems() (:59-65)
//   Heap heap = Dungeon.level.heaps.get( pos );
//   if (heap != null) {
//       Dungeon.level.drop( heap.pickUp(), pos+Dungeon.level.width() )
//               .sprite.drop( pos );
//   }
void VaultMirror::throwItems() {
	levels::Level& level = levelOrThrow("VaultMirror::throwItems()");
	const spd::Ref<items::Heap> heap = level.heaps.get(pos);
	if (heap == nullptr) {
		return;  // Java: heap == null
	}
	// Java: Dungeon.level.drop( heap.pickUp(), pos + Dungeon.level.width() )
	//     .sprite.drop( pos );
	const spd::Ref<items::Heap> dropped =
		level.drop(heap->pickUp(), pos + level.width());
	if (dropped != nullptr && dropped->sprite != nullptr) {
		dropped->sprite->drop(pos);
	}
}

// Java: public void createReward(HeroClass cls) (:69-99)
void VaultMirror::createReward(hero::HeroClass cls) {
	// Java: Random.pushGenerator(Random.Long()); (:71) -- a fresh generator,
	// because some heroes draw RNG here and some do not.
	Random::pushGenerator(Random::Long());
	switch (cls) {
	case hero::HeroClass::WARRIOR: {
		// Java: reward = new BrokenSeal().upgrade().identify(false); (:74)
		const spd::Ref<items::BrokenSeal> seal =
			spd::makeRef<items::BrokenSeal>();
		seal->upgrade();
		seal->identify(false);
		// Java: ((BrokenSeal)reward).setGlyph(Armor.Glyph.random()); (:75)
		// Armor::Glyph::random() is itself a loud stub in this build (the
		// glyph content family is unported), so this refuses when reached.
		seal->setGlyph(items::armor::Armor::Glyph::random());
		reward = seal;
		break;
	}
	case hero::HeroClass::MAGE: {
		// Java: reward = new MagesStaff().upgrade(3).identify(false); (:78)
		const spd::Ref<items::weapon::melee::MagesStaff> staff =
			spd::makeRef<items::weapon::melee::MagesStaff>();
		// Java's upgrade(3) is Item.upgrade(int). In C++ MagesStaff's
		// upgrade(bool) hides Item's overload set, so it is called through
		// Item& -- still Java's virtual-dispatch loop over upgrade().
		static_cast<items::Item&>(*staff).upgrade(3);
		staff->identify(false);
		// Java: ((MagesStaff)reward).enchant(); (:79) -- Weapon::enchant() is
		// a loud stub in this build (Enchantment::random is unported).
		static_cast<items::weapon::Weapon&>(*staff).enchant();
		reward = staff;
		break;
	}
	case hero::HeroClass::ROGUE: {
		// Java: reward = new CloakOfShadows().upgrade(8).identify(false);
		//       ((CloakOfShadows) reward).directCharge(8); (:82-83)
		const spd::Ref<items::artifacts::CloakOfShadows> cloak =
			spd::makeRef<items::artifacts::CloakOfShadows>();
		// CloakOfShadows::upgrade() hides Item::upgrade(int); call through
		// Item& (see the MagesStaff note).
		static_cast<items::Item&>(*cloak).upgrade(8);
		cloak->identify(false);
		cloak->directCharge(8);
		reward = cloak;
		break;
	}
	case hero::HeroClass::HUNTRESS: {
		// Java: reward = new SpiritBow().identify(false);
		//       ((SpiritBow)reward).enchant(); (:86-87)
		const spd::Ref<items::weapon::SpiritBow> bow =
			spd::makeRef<items::weapon::SpiritBow>();
		bow->identify(false);
		// Weapon::enchant() is a loud stub in this build.
		static_cast<items::weapon::Weapon&>(*bow).enchant();
		reward = bow;
		break;
	}
	case hero::HeroClass::DUELIST: {
		// Java: reward = new MirrorSword().upgrade(3).identify(false);
		//       ((MeleeWeapon)reward).enchant(); (:90-91)
		const spd::Ref<MirrorSword> sword = spd::makeRef<MirrorSword>();
		// MeleeWeapon inherits Weapon's upgrade overloads, which hide
		// Item::upgrade(int); call through Item& (see the MagesStaff note).
		static_cast<items::Item&>(*sword).upgrade(3);
		sword->identify(false);
		// Weapon::enchant() is a loud stub in this build.
		static_cast<items::weapon::Weapon&>(*sword).enchant();
		reward = sword;
		break;
	}
	case hero::HeroClass::CLERIC: {
		// Java: reward = new HolyTome().upgrade(8).identify(false);
		//       ((HolyTome) reward).directCharge(8); (:94-95)
		const spd::Ref<items::artifacts::HolyTome> tome =
			spd::makeRef<items::artifacts::HolyTome>();
		// HolyTome::upgrade() hides Item::upgrade(int); call through Item&
		// (see the MagesStaff note).
		static_cast<items::Item&>(*tome).upgrade(8);
		tome->identify(false);
		// Java passes the int 8; directCharge takes a float.
		tome->directCharge(8.0f);
		reward = tome;
		break;
	}
	}
	// Java: Random.popGenerator(); (:98)
	Random::popGenerator();
}

// Java: @Override public boolean interact(Char c) (:101-158)
//   if (c instanceof Hero) { ShatteredPixelDungeon.runOnRenderThread(...) }
//   return false;
bool VaultMirror::interact(Char* c) {
	// `c instanceof Hero`: with -fno-rtti this is the exact-name cast seam.
	// Hero has no subclasses in the Java tree, so asHero() is exact.
	if (c != nullptr && c->asHero() != nullptr) {
		hero::Hero* const hero = c->asHero();
		// Java: ShatteredPixelDungeon.runOnRenderThread(new Callback() { ... });
		// -- render-thread callbacks run inline in the port.
		if (reward != nullptr) {
			// Java: String sceneText = Messages.get(VaultMirror.class,
			//     "approach") + "\n\n";
			spd::String sceneText =
				messages::Messages::get(&kVaultMirrorClass, "approach") +
				"\n\n";
			switch (hero->heroClass) {
			case hero::HeroClass::WARRIOR:
				sceneText = sceneText + messages::Messages::get(
					&kVaultMirrorClass, "scene_warrior");
				break;
			case hero::HeroClass::MAGE:
				sceneText = sceneText + messages::Messages::get(
					&kVaultMirrorClass, "scene_mage");
				break;
			case hero::HeroClass::ROGUE:
				sceneText = sceneText + messages::Messages::get(
					&kVaultMirrorClass, "scene_rogue");
				break;
			case hero::HeroClass::HUNTRESS:
				sceneText = sceneText + messages::Messages::get(
					&kVaultMirrorClass, "scene_huntress");
				break;
			case hero::HeroClass::DUELIST:
				sceneText = sceneText + messages::Messages::get(
					&kVaultMirrorClass, "scene_duelist");
				break;
			case hero::HeroClass::CLERIC:
				sceneText = sceneText + messages::Messages::get(
					&kVaultMirrorClass, "scene_cleric");
				break;
			}
			// Java: sceneText += "\n\n" + Messages.get(VaultMirror.class,
			//     "scene_final");
			sceneText = sceneText + "\n\n" +
			            messages::Messages::get(&kVaultMirrorClass,
			                                    "scene_final");

			// Java: GameScene.show(new WndOptions(sprite(),
			//     Messages.titleCase(name()), sceneText,
			//     Messages.get(VaultMirror.class, "take")) { onSelect ... });
			std::vector<std::string> options{
				messages::Messages::get(&kVaultMirrorClass, "take").str()};
			spd::Ref<watabou::noosa::Image> icon;
			if (spd::Ref<actors::sprites::CharSprite> const fresh =
			        newSprite()) {
				icon = fresh;
			}
			scenes::GameScene::show(spd::makeRef<MirrorOptions>(
				icon,
				messages::Messages::titleCase(
					messages::Messages::get(&kVaultMirrorClass, "name"))
					.str(),
				sceneText.str(), options, this, hero));
		} else {
			// Java: GameScene.show(new WndTitledMessage(sprite(),
			//     Messages.titleCase(name()), Messages.get(VaultMirror.class,
			//     "scene_nothing")));
			spd::Ref<watabou::noosa::Image> icon;
			if (spd::Ref<actors::sprites::CharSprite> const fresh =
			        newSprite()) {
				icon = fresh;
			}
			scenes::GameScene::show(spd::makeRef<windows::WndTitledMessage>(
				icon,
				messages::Messages::titleCase(
					messages::Messages::get(&kVaultMirrorClass, "name"))
					.str(),
				messages::Messages::get(&kVaultMirrorClass, "scene_nothing")
					.str()));
		}
	}
	return false;
}

// Java: @Override public int defenseSkill( Char enemy ) (:160-163)
int32_t VaultMirror::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public void damage( int dmg, Object src ) (:165-168) -- the
// empty body: the mirror takes no damage.
void VaultMirror::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
}

// Java: @Override public boolean add( Buff buff ) (:170-173)
bool VaultMirror::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:175-178)
bool VaultMirror::reset() {
	return true;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:182-188)
void VaultMirror::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	if (reward != nullptr) {
		bundle.putBundlable(REWARD, reward.get());
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:190-196)
void VaultMirror::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	if (bundle.contains(REWARD)) {
		// Java: reward = (Item) bundle.get(REWARD); -- the registry-built
		// object adopted into the owning Ref (the Char::restore buffs rule).
		spd::Bundlable* const raw = bundle.get(REWARD);
		reward = spd::Ref<items::Item>(static_cast<items::Item*>(raw));
	}
}

const char* VaultMirror::javaClassName() const {
	return kName;
}

// Java: public static class MirrorSword extends Greatsword (:198-206).
// DEVIATION: Greatsword is unported in this worktree; MeleeWeapon is its
// closest ported base (see VaultMirror.h). Only the vault-only `unique` flag
// is reproduced.
VaultMirror::MirrorSword::MirrorSword() {
	// Java: cannot be taken out of the vault.
	unique = true;
}

const char* VaultMirror::MirrorSword::javaClassName() const {
	return kMirrorSwordName;
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py). The literals must be
// spelled inline, not through kName/kMirrorSwordName.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultMirror",
	VaultMirror);

const bool kMirrorSwordRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultMirror$MirrorSword",
	VaultMirror::MirrorSword);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
