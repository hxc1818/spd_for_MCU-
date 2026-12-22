// SPD-MCU -- port of ...actors.mobs.npcs.Shopkeeper (SPN v4.0.3),
// implementation. Shopkeeper.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/BlobImmunity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CurrencyIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTradeItem.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kUpgradedSetTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon$UpgradedSetTracker";

// Java: public static String BUYBACK_ITEMS = "buyback_items"; (:327)
// public static String TURNS_SINCE_HARMED = "turns_since_harmed"; (:329)
const char* const BUYBACK_ITEMS = "buyback_items";
const char* const TURNS_SINCE_HARMED = "turns_since_harmed";

levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

bool heroFovAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

int32_t distanceAt(int32_t i) {
	const std::vector<int32_t>& d = watabou::utils::PathFinder::distance;
	if (i < 0 || static_cast<size_t>(i) >= d.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "PathFinder.distance[%d], length %d", i,
		                        static_cast<int>(d.size()));
	}
	return d[static_cast<size_t>(i)];
}

// The Messages class chain Shopkeeper.java walks: Shopkeeper -> NPC -> Mob ->
// Char -> Actor -> java.lang.Object.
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
const messages::MessageClass kShopkeeperClass{kName, &kNpcClass};
// Messages.get(Heap.class, ...) chain: Heap -> java.lang.Object.
const messages::MessageClass kHeapClass{
	"com.shatteredpixel.shatteredpixeldungeon.items.Heap", &kObjectClass};

// Java's anonymous `new Actor() { { actPriority = VFX_PRIO; } ... }` inside
// processHarm() (:117-155). It holds its outer Shopkeeper like a Java inner
// class -- a Ref, because the scheduler owns the actor while the shopkeeper
// owns nothing back (Java's GC kept the outer alive through the inner).
class ShopkeeperCleanup
	: public Actor,
	  public std::enable_shared_from_this<ShopkeeperCleanup> {
public:
	explicit ShopkeeperCleanup(const spd::Ref<Shopkeeper>& shop) : shop_(shop) {
		actPriority_ = VFX_PRIO;
	}

	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
		       "Shopkeeper$1";
	}

protected:
	bool act() override {
		levels::Level& level = levelOrThrow("Shopkeeper$1::act()");

		// cleanses all harmful blobs in the shop
		spd::ArrayList<spd::Ref<blobs::Blob>> blobs;
		buffs::BlobImmunity immunity;
		for (const spd::String& className : immunity.immunities()) {
			const spd::Class* const cls = spd::findClass(className.c_str());
			// Java's Class always exists; a name with no registry entry has no
			// blob instance that could be keyed by it.
			if (cls == nullptr) continue;
			const spd::Ref<blobs::Blob> b = level.blobs.get(cls);
			if (b != nullptr && b->volume > 0) {
				blobs.add(b);
			}
		}

		watabou::utils::BoolArray passable =
			watabou::utils::BArray::not_(level.solid, nullptr);
		watabou::utils::PathFinder::buildDistanceMap(shop_->pos, passable, 4);

		for (int32_t i = 0; i < level.length(); i++) {
			if (distanceAt(i) < INT32_MAX) {
				bool affected = false;
				for (const spd::Ref<blobs::Blob>& blob : blobs) {
					if (blob->cur.empty()) continue;  // Java null
					if (i < 0 || static_cast<size_t>(i) >= blob->cur.size()) {
						spd::throwJavaException(
							"ArrayIndexOutOfBoundsException",
							"Shopkeeper$1::act(): blob.cur[%d], length %d", i,
							static_cast<int>(blob->cur.size()));
					}
					if (blob->cur[static_cast<size_t>(i)] > 0) {
						blob->clear(i);
						affected = true;
					}
				}

				if (affected &&
				    heroFovAt(level, i, "Shopkeeper$1::act()")) {
					// Java: CellEmitter.get(i).burst(Speck.factory(
					//     Speck.DISCOVER), 2); -- VFX only.
				}
			}
		}

		Actor::remove(std::static_pointer_cast<Actor>(shared_from_this()));
		return true;
	}

private:
	spd::Ref<Shopkeeper> shop_;
};

// Java: private static WndBag.ItemSelector itemSelector = ... (:217-235).
class ShopItemSelector : public windows::WndBag::ItemSelector {
public:
	std::string textPrompt() override {
		return messages::Messages::get(&kShopkeeperClass, "sell").str();
	}

	bool itemSelectable(spd::Ref<items::Item> item) override {
		return item != nullptr && Shopkeeper::canSell(*item);
	}

	void onSelect(spd::Ref<items::Item> item) override {
		if (item != nullptr && Dungeon::hero != nullptr &&
		    Dungeon::hero->isAlive()) {
			// Java: WndBag parentWnd = sell();
			//       GameScene.show( new WndTradeItem( item, parentWnd ) );
			spd::Ref<windows::WndBag> parentWnd = Shopkeeper::sell();
			scenes::GameScene::show(spd::makeRef<windows::WndTradeItem>(
				item, parentWnd.get()));
		}
	}
};

// Java's anonymous WndOptions subclass in interact() (:256-305).
class ShopOptions : public windows::WndOptions {
public:
	ShopOptions(spd::Ref<watabou::noosa::Image> icon,
	            const std::string& title, const std::string& message,
	            const std::vector<std::string>& options,
	            spd::Ref<Shopkeeper> shop)
	    : WndOptions(std::move(icon), title, message, options),
	      shop_(std::move(shop)) {
		// PORT-ONLY: the base constructor laid the body out before this
		// subclass existed; re-run it so enabled()/hasIcon()/getIcon()
		// dispatch here (the WndOptionsCondensed rule).
		clearBody();
		layoutBody(bodyPos_, message, options);
	}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (index == 0) {
			// Java: sell();
			Shopkeeper::sell();
		} else if (index == 1) {
			// Java: GameScene.show(new WndTitledMessage(sprite(),
			//     Messages.titleCase(name()), chatText()));
			spd::Ref<watabou::noosa::Image> icon;
			if (spd::Ref<sprites::CharSprite> const fresh =
			        shop_->newSprite()) {
				icon = fresh;
			}
			scenes::GameScene::show(
				spd::makeRef<windows::WndTitledMessage>(
					icon,
					messages::Messages::titleCase(messages::Messages::get(
						&kShopkeeperClass, "name"))
						.str(),
					shop_->chatText().str()));
		} else if (index > 1) {
			// Java: GLog.i(Messages.get(Shopkeeper.this, "buyback"));
			utils::GLog::i(
				messages::Messages::get(&kShopkeeperClass, "buyback"));
			// Java: Item returned = buybackItems.remove(index-2);
			const spd::Ref<items::Item> returned =
				shop_->buybackItems.remove(index - 2);
			// Java: Dungeon.gold -= returned.value();
			//       Statistics.goldCollected -= returned.value();
			Dungeon::gold -= returned->value();
			Statistics::goldCollected -= returned->value();
			// Java: if (returned instanceof MissileWeapon &&
			//     returned.isUpgradable()) Buff.affect(Dungeon.hero,
			//     MissileWeapon.UpgradedSetTracker.class).levelThresholds.put(
			//     ((MissileWeapon) returned).setID, returned.level());
			if (returned->isInstanceOf(kMissileWeapon) &&
			    returned->isUpgradable()) {
				buffs::Buff::affect<
					items::weapon::missiles::MissileWeapon::
						UpgradedSetTracker>(Dungeon::hero, kUpgradedSetTracker)
					->levelThresholds.put(
						static_cast<
							items::weapon::missiles::MissileWeapon*>(
							returned.get())
							->setID,
						returned->level());
			}
			// Java: if (!returned.doPickUp(Dungeon.hero))
			//           Dungeon.level.drop(returned, Dungeon.hero.pos);
			if (!returned->doPickUp(Dungeon::hero.get())) {
				Dungeon::level->drop(returned, Dungeon::hero->pos);
			}
		}
	}

	bool enabled(int index) override {
		if (index > 1) {
			// Java: return Dungeon.gold >= buybackItems.get(index-2).value();
			return Dungeon::gold >= shop_->buybackItems.get(index - 2)->value();
		}
		return WndOptions::enabled(index);
	}

	bool hasIcon(int index) override {
		return index > 1;
	}

	spd::Ref<watabou::noosa::Image> getIcon(int index) override {
		if (index > 1) {
			// Java: return new ItemSprite(buybackItems.get(index-2));
			return spd::makeRef<
				::spd::game::com::shatteredpixel::shatteredpixeldungeon::
					sprites::ItemSprite>(
				shop_->buybackItems.get(index - 2).get());
		}
		return nullptr;
	}

	void hide() override {
		WndOptions::hide();
		// Java: CurrencyIndicator.showGold = false;
		ui::CurrencyIndicator::showGold = false;
	}

private:
	spd::Ref<Shopkeeper> shop_;
};

}  // namespace

// Java: public static int MAX_BUYBACK_HISTORY = 3; (:70)
int32_t Shopkeeper::MAX_BUYBACK_HISTORY = 3;

// Java's instance initializer (:64-68).
Shopkeeper::Shopkeeper() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ShopkeeperSprite";
	properties_.add(Char::Property::IMMOVABLE);
}

// Java: @Override public Notes.Landmark landmark() (:75-78)
const char* Shopkeeper::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".SHOP";
}

// Java: @Override protected boolean act() (:80-90).
bool Shopkeeper::act() {
	if (turnsSinceHarmed >= 0) {
		turnsSinceHarmed++;
	}

	// Java: sprite.turnTo( pos, Dungeon.hero.pos ); -- real with a linked
	// sprite; Dungeon.hero is dereferenced in Java, so a null hero NPEs.
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"Shopkeeper::act(): Dungeon.hero is null (Shopkeeper.java:87)");
	}
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->turnTo(pos, Dungeon::hero->pos);
	}
	spend(TICK);
	return NPC::act();
}

// Java: @Override public void damage( int dmg, Object src ) (:92-95)
void Shopkeeper::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
	processHarm();
}

// Java: @Override public boolean add( Buff buff ) (:97-103)
bool Shopkeeper::add(const spd::Ref<buffs::Buff>& buff) {
	if (buff->type == buffs::Buff::buffType::NEGATIVE) {
		processHarm();
	}
	return false;
}

// Java: public void processHarm() (:105-162).
void Shopkeeper::processHarm() {
	levels::Level& level = levelOrThrow("Shopkeeper::processHarm()");

	// do nothing if the shopkeeper is out of the hero's FOV
	if (!heroFovAt(level, pos, "Shopkeeper::processHarm()")) {
		return;
	}

	if (turnsSinceHarmed == -1) {
		turnsSinceHarmed = 0;
		// Java: yell( Messages.get(this, "warn") );
		yell(messages::Messages::get(&kShopkeeperClass, "warn"));

		// use a new actor as we can't clear the gas while we're in the middle
		// of processing it
		if (weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"Shopkeeper::processHarm(): this Shopkeeper has no shared "
				"owner; construct it with spd::makeRef or the class registry");
		}
		Actor::add(spd::makeRef<ShopkeeperCleanup>(
			std::static_pointer_cast<Shopkeeper>(shared_from_this())));

		// There is a 1 turn buffer before more damage/debuffs make the
		// shopkeeper flee. This is mainly to prevent stacked effects from
		// causing an instant flee.
	} else if (turnsSinceHarmed >= 1) {
		flee();
	}
}

// Java: public void flee() (:164-175).
void Shopkeeper::flee() {
	destroy();

	// Java: Notes.remove( landmark() );
	journal::Notes::remove(journal::Notes::Landmark::SHOP);
	// Java: GLog.newLine(); GLog.n( Messages.get(this, "flee") );
	utils::GLog::newLine();
	utils::GLog::n(messages::Messages::get(&kShopkeeperClass, "flee"));

	if (static_cast<Char&>(*this).sprite != nullptr) {
		// Java: sprite.killAndErase();
		static_cast<Char&>(*this).sprite->killAndErase();
		// Java: CellEmitter.get(pos).burst(ElmoParticle.FACTORY, 6);
		if (watabou::noosa::particles::Emitter* const emitter =
		        effects::CellEmitter::get(pos)) {
			emitter->burst(effects::particles::ElmoParticle::FACTORY, 6);
		}
	}
}

// Java: @Override public void destroy() (:177-193).
void Shopkeeper::destroy() {
	Mob::destroy();
	levels::Level& level = levelOrThrow("Shopkeeper::destroy()");
	for (const spd::Ref<items::Heap>& heap : level.heaps.valueList()) {
		if (heap->type == items::Heap::Type::FOR_SALE) {
			// Java: if (ShatteredPixelDungeon.scene() instanceof GameScene)
			//     CellEmitter.get(heap.pos).burst(ElmoParticle.FACTORY, 4);
			if (scenes::GameScene::scene != nullptr &&
			    watabou::noosa::Game::scene() ==
			        static_cast<watabou::noosa::Scene*>(
			            scenes::GameScene::scene)) {
				if (watabou::noosa::particles::Emitter* const emitter =
				        effects::CellEmitter::get(heap->pos)) {
					emitter->burst(effects::particles::ElmoParticle::FACTORY,
					               4);
				}
			}
			if (heap->size() == 1) {
				heap->destroy();
			} else {
				heap->items.remove(heap->size() - 1);
				heap->type = items::Heap::Type::HEAP;
			}
		}
	}
}

// Java: @Override public boolean reset() (:195-198) -- return true;
bool Shopkeeper::reset() {
	return true;
}

// Java: public static int sellPrice(Item item) (:200-203)
//   return item.value() * 5 * (Dungeon.depth / 5 + 1);
int32_t Shopkeeper::sellPrice(items::Item& item) {
	// Evaluated in 64 bits, then truncated to int: Java's int arithmetic wraps
	// on overflow, C++ signed overflow is undefined.
	return static_cast<int32_t>(static_cast<int64_t>(item.value()) * 5 *
	                            (Dungeon::depth / 5 + 1));
}

// Java: public static WndBag sell() (:205-207).
spd::Ref<windows::WndBag> Shopkeeper::sell() {
	// Java: return GameScene.selectItem( itemSelector );
	// Function-local so the selector exists on first use (static-init order).
	static const spd::Ref<windows::WndBag::ItemSelector> selector =
		spd::makeRef<ShopItemSelector>();
	return scenes::GameScene::selectItem(selector);
}

// Java: public static boolean canSell(Item item) (:209-215).
bool Shopkeeper::canSell(items::Item& item) {
	if (item.value() <= 0) return false;
	if (item.unique && !item.stackable) return false;
	if (item.isInstanceOf(kArmor) &&
	    static_cast<items::armor::Armor&>(item).checkSeal() != nullptr) {
		return false;
	}
	if (item.isEquipped(Dungeon::hero.get()) && item.cursed) return false;
	return true;
}

// Java: @Override public boolean interact(Char c) (:237-309).
bool Shopkeeper::interact(Char* c) {
	if (c != Dungeon::hero.get()) {
		return true;
	}
	// Java: Game.runOnRenderThread(new Callback() { ... }); -- render-thread
	// callbacks run inline in the port.
	const int maxLen = scenes::PixelScene::landscape() ? 30 : 25;
	std::vector<std::string> options;
	options.push_back(
		messages::Messages::get(&kShopkeeperClass, "sell").str());
	options.push_back(
		messages::Messages::get(&kShopkeeperClass, "talk").str());
	for (const spd::Ref<items::Item>& item : buybackItems) {
		std::string option = messages::Messages::get(
			&kHeapClass, "for_sale", item->value(),
			messages::Messages::titleCase(item->title())).str();
		if (static_cast<int>(option.length()) > maxLen) {
			option = option.substr(0, static_cast<size_t>(maxLen - 3)) + "...";
		}
		options.push_back(option);
	}
	// Java: CurrencyIndicator.showGold = true;
	ui::CurrencyIndicator::showGold = true;

	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Shopkeeper::interact(): this Shopkeeper has no shared owner; "
			"construct it with spd::makeRef or the class registry");
	}
	// Java: GameScene.show(new WndOptions(sprite(),
	//     Messages.titleCase(name()), description(), options) { ... });
	spd::Ref<watabou::noosa::Image> icon;
	if (spd::Ref<sprites::CharSprite> const fresh = newSprite()) {
		icon = fresh;
	}
	scenes::GameScene::show(spd::makeRef<ShopOptions>(
		icon,
		messages::Messages::titleCase(
			messages::Messages::get(&kShopkeeperClass, "name"))
			.str(),
		description().str(), options,
		std::static_pointer_cast<Shopkeeper>(shared_from_this())));

	return true;
}

// Java: @Override public String description() (Mob.java:1187-1189) --
// Messages.get(this, "desc"); with this Message chain that is the shopkeeper
// description. Mob's no-RTTI base body is a loud refusal, so the exact Java
// result is returned here.
spd::String Shopkeeper::description() {
	return messages::Messages::get(&kShopkeeperClass, "desc");
}

// Java: public String chatText() (:311-325).
spd::String Shopkeeper::chatText() {
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"Shopkeeper::chatText(): Dungeon.hero is null (Java NPE'd at "
			"hero.buff, Shopkeeper.java:312)");
	}
	if (Dungeon::hero->buff(kAscensionChallenge) != nullptr) {
		return messages::Messages::get(&kShopkeeperClass, "talk_ascent");
	}
	switch (Dungeon::depth) {
	case 11:
		return messages::Messages::get(&kShopkeeperClass, "talk_caves");
	case 16:
		return messages::Messages::get(&kShopkeeperClass, "talk_city");
	case 20:
		return messages::Messages::get(&kShopkeeperClass, "talk_halls");
	case 6:
	default:
		return messages::Messages::get(&kShopkeeperClass, "talk_prison_intro") +
		       "\n\n" +
		       messages::Messages::get(
		           &kShopkeeperClass,
		           spd::String("talk_prison_") +
		               spd::String(hero::heroClassName(
		                   Dungeon::hero->heroClass)));
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:331-336).
void Shopkeeper::storeInBundle(spd::Bundle& bundle) const {
	NPC::storeInBundle(bundle);

	std::vector<spd::Bundlable*> list;
	for (const spd::Ref<items::Item>& item : buybackItems) {
		list.push_back(item.get());
	}
	bundle.putCollection(BUYBACK_ITEMS, list);
	bundle.putInt(TURNS_SINCE_HARMED, turnsSinceHarmed);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:338-348).
void Shopkeeper::restoreFromBundle(spd::Bundle& bundle) {
	NPC::restoreFromBundle(bundle);

	buybackItems.clear();
	if (bundle.contains(BUYBACK_ITEMS)) {
		for (spd::Bundlable* const i : bundle.getCollection(BUYBACK_ITEMS)) {
			// Java: buybackItems.add((Item) i); -- the port's blind cast.
			buybackItems.add(spd::Ref<items::Item>(
				static_cast<items::Item*>(i)));
		}
	}
	turnsSinceHarmed =
		bundle.contains(TURNS_SINCE_HARMED) ? bundle.getInt(TURNS_SINCE_HARMED)
		                                   : -1;
}

const char* Shopkeeper::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper",
	Shopkeeper);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
