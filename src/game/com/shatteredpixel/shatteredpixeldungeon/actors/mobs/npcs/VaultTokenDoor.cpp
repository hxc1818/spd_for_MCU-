// SPD-MCU -- port of ...actors.mobs.npcs.VaultTokenDoor (SPN v4.0.3),
// implementation. VaultTokenDoor.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/VaultTokenDoor.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DwarfToken.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultTokenDoor";
const char* const kDwarfToken =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";

// The Messages class chain VaultTokenDoor.java walks: VaultTokenDoor -> NPC ->
// Mob -> Char -> Actor -> java.lang.Object.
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
const messages::MessageClass kVaultTokenDoorClass{kName, &kNpcClass};

// Java's anonymous WndOptions subclass in interact() (:88-105).
class VaultDoorOptions : public windows::WndOptions {
public:
	VaultDoorOptions(spd::Ref<watabou::noosa::Image> icon,
	                 const std::string& title, const std::string& message,
	                 const std::vector<std::string>& options,
	                 VaultTokenDoor* door, hero::Hero* hero,
	                 spd::Ref<items::Item> tokens)
	    : WndOptions(std::move(icon), title, message, options),
	      door_(door),
	      hero_(hero),
	      tokens_(std::move(tokens)) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (index != 0) {
			return;
		}
		const int doorPos = door_->pos;
		// Java: c.sprite.operate(pos); -- the hero's sprite, when linked.
		if (hero_->sprite != nullptr) {
			hero_->sprite->operate(doorPos);
		}
		// Java: Sample.INSTANCE.play(Assets.Sounds.TELEPORT);
		//       Sample.INSTANCE.playDelayed(Assets.Sounds.UNLOCK, 0.25f);
		watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);
		watabou::noosa::Sample::instance().playDelayed(
			watabou::noosa::Sample::idFor(Assets::Sounds::UNLOCK), 0.25f);
		// Java: GLog.p(Messages.get(VaultTokenDoor.class, "unlocked"));
		utils::GLog::p(messages::Messages::get(&kVaultTokenDoorClass,
		                                       "unlocked"));
		// Java: VaultTokenDoor.this.destroy();
		door_->destroy();
		// Java: Level.set(pos, Terrain.DOOR); GameScene.updateMap(pos);
		levels::Level::set(doorPos, levels::Terrain::DOOR);
		scenes::GameScene::updateMap(doorPos);
		// Java: ScrollOfMagicMapping.discover(pos);
		items::scrolls::ScrollOfMagicMapping::discover(doorPos);
		// Java: sprite.killAndErase();
		if (static_cast<Char&>(*door_).sprite != nullptr) {
			static_cast<Char&>(*door_).sprite->killAndErase();
		}
		// Java: tokens.detachAll(h.belongings.backpack);
		tokens_->detachAll(&hero_->belongings.backpack);
	}

private:
	VaultTokenDoor* door_;
	hero::Hero* hero_;
	spd::Ref<items::Item> tokens_;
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

// Java's instance initialiser (:47-52). NPC's initializer ran first.
VaultTokenDoor::VaultTokenDoor() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.VaultTokenDoorSprite";
	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::OBJECT);
}

// Java: @Override protected void throwItems() (:54-60)
//   Heap heap = Dungeon.level.heaps.get( pos );
//   if (heap != null) {
//       Dungeon.level.drop( heap.pickUp(), pos+Dungeon.level.width() )
//               .sprite.drop( pos );
//   }
void VaultTokenDoor::throwItems() {
	levels::Level& level = levelOrThrow("VaultTokenDoor::throwItems()");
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

// Java: @Override public boolean interact(Char c) (:62-117)
bool VaultTokenDoor::interact(Char* c) {
	// `c instanceof Hero`: with -fno-rtti this is the exact-name cast seam.
	// Hero has no subclasses in the Java tree, so asHero() is exact.
	if (c != nullptr && c->asHero() != nullptr) {
		hero::Hero* const hero = c->asHero();
		const spd::Ref<items::Item> tokens =
			hero->belongings.getItem(kDwarfToken);

		// Java: String descText = description();
		spd::String descText = description();
		if (tokens == nullptr) {
			// Java: descText += "\n\n" + Messages.get(this, "no_tokens");
			descText = descText + "\n\n" +
			           messages::Messages::get(&kVaultTokenDoorClass,
			                                   "no_tokens");
		} else if (tokens->quantity() < 10) {
			// Java: ... Messages.get(this, "too_few_tokens");
			descText = descText + "\n\n" +
			           messages::Messages::get(&kVaultTokenDoorClass,
			                                   "too_few_tokens");
		} else {
			// Java: ... Messages.get(this, "enough_tokens");
			descText = descText + "\n\n" +
			           messages::Messages::get(&kVaultTokenDoorClass,
			                                   "enough_tokens");
		}

		// Java: ShatteredPixelDungeon.runOnRenderThread(new Callback() {...});
		// -- render-thread callbacks run inline in the port.
		if (tokens != nullptr && tokens->quantity() >= 10) {
			// Java: GameScene.show(new WndOptions(sprite(),
			//     Messages.titleCase(name()), finalDescText,
			//     Messages.get(VaultTokenDoor.class, "open"),
			//     Messages.get(VaultTokenDoor.class, "not_yet")) { ... });
			std::vector<std::string> options{
				messages::Messages::get(&kVaultTokenDoorClass, "open").str(),
				messages::Messages::get(&kVaultTokenDoorClass, "not_yet")
					.str()};
			spd::Ref<watabou::noosa::Image> icon;
			if (spd::Ref<actors::sprites::CharSprite> const fresh =
			        newSprite()) {
				icon = fresh;
			}
			scenes::GameScene::show(spd::makeRef<VaultDoorOptions>(
				icon,
				messages::Messages::titleCase(
					messages::Messages::get(&kVaultTokenDoorClass, "name"))
					.str(),
				descText.str(), options, this, hero, tokens));
		} else {
			// Java: GameScene.show(new WndTitledMessage(sprite(),
			//     Messages.titleCase(name()), finalDescText));
			spd::Ref<watabou::noosa::Image> icon;
			if (spd::Ref<actors::sprites::CharSprite> const fresh =
			        newSprite()) {
				icon = fresh;
			}
			scenes::GameScene::show(spd::makeRef<windows::WndTitledMessage>(
				icon,
				messages::Messages::titleCase(
					messages::Messages::get(&kVaultTokenDoorClass, "name"))
					.str(),
				descText.str()));
		}
	}
	return false;
}

// Java: @Override public String description() (Mob.java:1187-1189) --
// Messages.get(this, "desc") through the VaultTokenDoor chain. Mob's no-RTTI
// base body is a loud refusal, so the exact Java result is returned here.
spd::String VaultTokenDoor::description() {
	return messages::Messages::get(&kVaultTokenDoorClass, "desc");
}

// Java: @Override public int defenseSkill( Char enemy ) (:119-122)
int32_t VaultTokenDoor::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public void damage( int dmg, Object src ) (:124-127) -- the
// empty body: the door takes no damage.
void VaultTokenDoor::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
}

// Java: @Override public boolean add( Buff buff ) (:129-132)
bool VaultTokenDoor::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:134-137)
bool VaultTokenDoor::reset() {
	return true;
}

const char* VaultTokenDoor::javaClassName() const {
	return kName;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultTokenDoor",
	VaultTokenDoor);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
