// SPD-MCU -- port of ...actors.mobs.npcs.Blacksmith (SPN v4.0.3),
// implementation. Blacksmith.h owns the scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DarkGold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Pickaxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/BlacksmithRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBlacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndQuest.h"
#include "game/com/watabou/utils/Random.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Blacksmith";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";
const char* const kDarkGold =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold";
const char* const kPickaxe =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

// Java: private static final String NODE = "blacksmith"; and the node keys
// (:250-270). Save format, verbatim. (Java also declares ALTERNATIVE but never
// reads or writes it in this version.)
const char* const NODE = "blacksmith";
const char* const TYPE = "type";
const char* const SPAWNED = "spawned";
const char* const GIVEN = "given";
const char* const STARTED = "started";
const char* const BOSS_BEATEN = "boss_beaten";
const char* const COMPLETED = "completed";
const char* const FAVOR = "favor";
const char* const PICKAXE = "pickaxe";
const char* const FREE_PICKAXE = "free_pickaxe";
const char* const REFORGES = "reforges";
const char* const HARDENS = "hardens";
const char* const UPGRADES = "upgrades";
const char* const SMITHS = "smiths";
const char* const SMITH_REWARDS = "smith_rewards";
const char* const ENCHANT = "enchant";
const char* const GLYPH = "glyph";

int32_t& questScoreAt(size_t i) {
	if (i >= Statistics::questScores.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Statistics.questScores[%d], length %d",
		                        static_cast<int>(i),
		                        static_cast<int>(Statistics::questScores.size()));
	}
	return Statistics::questScores[i];
}

// The Messages class chain Blacksmith.java walks: Blacksmith -> NPC -> Mob ->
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
const messages::MessageClass kBlacksmithClass{kName, &kNpcClass};

// Messages.get(Dungeon.hero, ...) chain: Hero -> Char -> Actor -> Object.
const messages::MessageClass kHeroClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", &kCharClass};

// Java: Notes.remove(landmark()) -- landmark() is a dotted enum name or null.
// A null Landmark matches no record in Java, so it removes nothing.
void removeLandmark(const char* landmarkName) {
	if (landmarkName == nullptr) {
		return;
	}
	const char* const dot = std::strrchr(landmarkName, '.');
	journal::Notes::remove(
		journal::Notes::landmarkValueOf(dot != nullptr ? dot + 1 : landmarkName));
}

// Java's anonymous WndQuest subclass inside interact() (:114-134): on hide it
// marks the quest given, hands out the pickaxe and shows the second page.
class BlacksmithIntroWindow : public windows::WndQuest {
public:
	BlacksmithIntroWindow(Blacksmith& smith, const std::string& text,
	                      const std::string& nextText)
	    : WndQuest(smith, text), smith_(smith), nextText_(nextText) {}

	void hide() override {
		WndQuest::hide();

		Blacksmith::Quest::given_ = true;
		Blacksmith::Quest::completed_ = false;
		spd::Ref<items::Item> pick =
			Blacksmith::Quest::pickaxe != nullptr
				? Blacksmith::Quest::pickaxe
				: spd::Ref<items::Item>(spd::makeRef<items::quest::Pickaxe>());
		if (pick->doPickUp(Dungeon::hero.get())) {
			// Java: GLog.i( Messages.capitalize(Messages.get(
			//     Dungeon.hero, "you_now_have", pick.name()) ));
			utils::GLog::i(
				messages::Messages::capitalize(messages::Messages::get(
					&kHeroClass, "you_now_have", pick->name()))
					.str());
		} else {
			// Java: Dungeon.level.drop( pick, Dungeon.hero.pos ).sprite.drop();
			spd::Ref<items::Heap> dropped =
				Dungeon::level->drop(pick, Dungeon::hero->pos);
			if (dropped != nullptr && dropped->sprite != nullptr) {
				dropped->sprite->drop();
			}
		}
		Blacksmith::Quest::pickaxe = nullptr;

		if (!nextText_.empty()) {
			scenes::GameScene::show(
				spd::makeRef<windows::WndQuest>(smith_, nextText_));
		}
	}

private:
	Blacksmith& smith_;
	std::string nextText_;
};

}  // namespace

// ---------------------------------------------------------------------------
// Blacksmith.Quest state
// ---------------------------------------------------------------------------

int32_t Blacksmith::Quest::type = 0;
bool Blacksmith::Quest::spawned = false;
bool Blacksmith::Quest::given_ = false;
bool Blacksmith::Quest::started_ = false;
bool Blacksmith::Quest::bossBeaten_ = false;
bool Blacksmith::Quest::completed_ = false;
int32_t Blacksmith::Quest::favor = 0;
spd::Ref<items::Item> Blacksmith::Quest::pickaxe;
bool Blacksmith::Quest::freePickaxe = false;
int32_t Blacksmith::Quest::reforges = 0;
int32_t Blacksmith::Quest::hardens = 0;
int32_t Blacksmith::Quest::upgrades = 0;
int32_t Blacksmith::Quest::smiths = 0;
spd::ArrayList<spd::Ref<items::Item>> Blacksmith::Quest::smithRewards;
spd::Ref<items::weapon::Weapon::Enchantment> Blacksmith::Quest::smithEnchant;
spd::Ref<items::armor::Armor::Glyph> Blacksmith::Quest::smithGlyph;

// Java: public static void reset() (:228-248).
void Blacksmith::Quest::reset() {
	type = 0;

	spawned = false;
	given_ = false;
	started_ = false;
	bossBeaten_ = false;
	completed_ = false;

	favor = 0;
	// Java: pickaxe = new Pickaxe().identify(false);
	pickaxe = spd::makeRef<items::quest::Pickaxe>();
	pickaxe->identify(false);
	freePickaxe = false;
	reforges = 0;
	hardens = 0;
	upgrades = 0;
	smiths = 0;

	smithRewards.clear();
	smithEnchant = nullptr;
	smithGlyph = nullptr;
}

// Java: public static void storeInBundle( Bundle bundle ) (:272-304).
void Blacksmith::Quest::storeInBundle(spd::Bundle& bundle) {
	spd::Bundle node;

	node.putBool(SPAWNED, spawned);

	if (spawned) {
		node.putInt(TYPE, type);

		node.putBool(GIVEN, given_);
		node.putBool(STARTED, started_);
		node.putBool(BOSS_BEATEN, bossBeaten_);
		node.putBool(COMPLETED, completed_);

		node.putInt(FAVOR, favor);
		if (pickaxe != nullptr) node.putBundlable(PICKAXE, pickaxe.get());
		node.putBool(FREE_PICKAXE, freePickaxe);
		node.putInt(REFORGES, reforges);
		node.putInt(HARDENS, hardens);
		node.putInt(UPGRADES, upgrades);
		node.putInt(SMITHS, smiths);

		if (!smithRewards.isEmpty()) {
			std::vector<spd::Bundlable*> rewards;
			for (const spd::Ref<items::Item>& i : smithRewards) {
				rewards.push_back(i.get());
			}
			node.putCollection(SMITH_REWARDS, rewards);
			if (smithEnchant != nullptr) {
				node.putBundlable(ENCHANT, smithEnchant.get());
				node.putBundlable(GLYPH, smithGlyph.get());
			}
		}
	}

	bundle.putBundle(NODE, node);
}

// Java: public static void restoreFromBundle( Bundle bundle ) (:306-345).
void Blacksmith::Quest::restoreFromBundle(spd::Bundle& bundle) {
	spd::Bundle node = bundle.getBundle(NODE);

	if (!node.isNull() && (spawned = node.getBoolean(SPAWNED))) {
		type = node.getInt(TYPE);

		given_ = node.getBoolean(GIVEN);
		started_ = node.getBoolean(STARTED);
		bossBeaten_ = node.getBoolean(BOSS_BEATEN);
		completed_ = node.getBoolean(COMPLETED);

		favor = node.getInt(FAVOR);
		if (node.contains(PICKAXE)) {
			// Java: pickaxe = (Item) node.get(PICKAXE); -- the registry stub for
			// Pickaxe aborts here, which is the documented seam.
			spd::Bundlable* const raw = node.get(PICKAXE);
			pickaxe = raw != nullptr
			              ? spd::Ref<items::Item>(
			                    static_cast<items::Item*>(raw))
			              : nullptr;
		} else {
			pickaxe = nullptr;
		}
		if (node.contains(FREE_PICKAXE)) {
			freePickaxe = node.getBoolean(FREE_PICKAXE);
		}
		reforges = node.getInt(REFORGES);
		hardens = node.getInt(HARDENS);
		upgrades = node.getInt(UPGRADES);
		smiths = node.getInt(SMITHS);

		if (node.contains(SMITH_REWARDS)) {
			smithRewards.clear();
			for (spd::Bundlable* const b : node.getCollection(SMITH_REWARDS)) {
				smithRewards.add(
					spd::Ref<items::Item>(static_cast<items::Item*>(b)));
			}
			if (node.contains(ENCHANT)) {
				spd::Bundlable* const rawEnchant = node.get(ENCHANT);
				smithEnchant = rawEnchant != nullptr
				                   ? spd::Ref<items::weapon::Weapon::Enchantment>(
				                         static_cast<items::weapon::Weapon::
				                                         Enchantment*>(
				                             rawEnchant))
				                   : nullptr;
				spd::Bundlable* const rawGlyph = node.get(GLYPH);
				smithGlyph = rawGlyph != nullptr
				                 ? spd::Ref<items::armor::Armor::Glyph>(
				                       static_cast<items::armor::Armor::Glyph*>(
				                           rawGlyph))
				                 : nullptr;
			}
		} else {
			smithRewards.clear();
		}
	} else {
		reset();
	}
}

// Java: public static ArrayList<Room> spawn( ArrayList<Room> rooms )
// (:347-361).
spd::ArrayList<spd::Ref<levels::rooms::Room>>& Blacksmith::Quest::spawn(
	spd::ArrayList<spd::Ref<levels::rooms::Room>>& rooms) {
	if (!spawned && Dungeon::depth > 11 &&
	    watabou::utils::Random::Int(15 - Dungeon::depth) == 0) {
		// Java: rooms.add(new BlacksmithRoom()); spawned = true;
		// type = Random.IntRange(1, 2); given = false; generateRewards(true);
		rooms.add(spd::makeRef<levels::rooms::quest::BlacksmithRoom>());
		spawned = true;

		// Currently cannot roll the fungi quest, as it is not fully implemented
		type = watabou::utils::Random::IntRange(1, 2);

		given_ = false;
		generateRewards(true);
	}
	return rooms;
}

// Java: public static void generateRewards( boolean useDecks )
// (:363-413).
void Blacksmith::Quest::generateRewards(bool useDecks) {
	smithRewards.clear();
	smithRewards.add(items::Generator::randomWeapon(3, useDecks));
	smithRewards.add(items::Generator::randomWeapon(3, useDecks));
	spd::ArrayList<spd::Ref<items::Item>> toUndo;
	while (smithRewards.get(0)->isSimilar(*smithRewards.get(1))) {
		if (useDecks) toUndo.add(smithRewards.get(1));
		smithRewards.remove(1);
		smithRewards.add(items::Generator::randomWeapon(3, useDecks));
	}
	for (const spd::Ref<items::Item>& i : toUndo) {
		items::Generator::undoDrop(*i);
	}
	smithRewards.add(items::Generator::randomMissile(3, useDecks));
	smithRewards.add(items::Generator::randomArmor(3));

	// 30%:+0, 45%:+1, 20%:+2, 5%:+3
	int32_t rewardLevel;
	const float itemLevelRoll = watabou::utils::Random::Float();
	if (itemLevelRoll < 0.3f) {
		rewardLevel = 0;
	} else if (itemLevelRoll < 0.75f) {
		rewardLevel = 1;
	} else if (itemLevelRoll < 0.95f) {
		rewardLevel = 2;
	} else {
		rewardLevel = 3;
	}

	for (const spd::Ref<items::Item>& i : smithRewards) {
		i->level(rewardLevel);
		if (i->isInstanceOf(kWeapon)) {
			static_cast<items::weapon::Weapon*>(i.get())->enchant(nullptr);
		} else if (i->isInstanceOf(kArmor)) {
			static_cast<items::armor::Armor*>(i.get())->inscribe(nullptr);
		}
		i->cursed = false;
	}

	// 30% base chance to be enchanted, stored separately so status isn't
	// revealed early. We generate first so the outcome doesn't affect the
	// number of RNG rolls.
	// Both factories are loud stubs in this build (no enchantment/glyph is
	// ported), which is the documented seam.
	smithEnchant = items::weapon::Weapon::Enchantment::random();
	smithGlyph = items::armor::Armor::Glyph::random();

	const float enchantRoll = watabou::utils::Random::Float();
	// Java: if (enchantRoll > 0.3f * ParchmentScrap.enchantChanceMultiplier())
	// ParchmentScrap is unported; the branch is part of the same seam.
	if (enchantRoll > 0.3f * 1.0f) {
		smithEnchant = nullptr;
		smithGlyph = nullptr;
	}
}

// Java: public static int Type() (:415-417)
int32_t Blacksmith::Quest::Type() {
	return type;
}

// Java: public static boolean given() (:419-421)
bool Blacksmith::Quest::given() {
	return given_;
}

// Java: public static boolean started() (:423-425)
bool Blacksmith::Quest::started() {
	return started_;
}

// Java: public static void start() (:427-429)
void Blacksmith::Quest::start() {
	started_ = true;
}

// Java: public static boolean beatBoss() (:431-433) -- return bossBeaten_ = true;
bool Blacksmith::Quest::beatBoss() {
	bossBeaten_ = true;
	return bossBeaten_;
}

// Java: public static boolean bossBeaten() (:435-437)
bool Blacksmith::Quest::bossBeaten() {
	return bossBeaten_;
}

// Java: public static boolean completed() (:439-441) -- return given && completed;
bool Blacksmith::Quest::completed() {
	return given_ && completed_;
}

// Java: public static void complete() (:443-470).
void Blacksmith::Quest::complete() {
	completed_ = true;

	favor = 0;
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"Blacksmith::Quest::complete(): Dungeon.hero is null "
			"(Blacksmith.java:447)");
	}
	const spd::Ref<items::Item> gold =
		Dungeon::hero->belongings.getItem(kDarkGold);
	if (gold != nullptr) {
		const int64_t bonus = static_cast<int64_t>(gold->quantity()) * 50;
		favor += static_cast<int32_t>(bonus > 2000 ? 2000 : bonus);
		// Java: gold.detachAll(Dungeon.hero.belongings.backpack);
		gold->detachAll(&Dungeon::hero->belongings.backpack);
	}

	const spd::Ref<items::quest::Pickaxe> pick =
		std::static_pointer_cast<items::quest::Pickaxe>(
			Dungeon::hero->belongings.getItem(kPickaxe));
	if (pick == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Blacksmith::Quest::complete(): the hero has no Pickaxe "
			"(Java NPE'd at pick.isEquipped, Blacksmith.java:454)");
	}
	if (pick->isEquipped(Dungeon::hero.get())) {
		const bool wasCursed = pick->cursed;
		pick->cursed = false;  // so that it can always be removed
		// Java: pick.doUnequip(Dungeon.hero, false);
		pick->doUnequip(Dungeon::hero.get(), false);
		pick->cursed = wasCursed;
	}
	pick->detach(&Dungeon::hero->belongings.backpack);
	Quest::pickaxe = pick;

	if (bossBeaten_) favor += 1000;

	questScoreAt(2) += favor;

	if (favor >= 2500) {
		freePickaxe = true;
	}
}

// Java: public static boolean rewardsAvailable() (:472-476).
bool Blacksmith::Quest::rewardsAvailable() {
	return favor > 0 || (!smithRewards.isEmpty() && smiths > 0) ||
	       (pickaxe != nullptr && freePickaxe);
}

// ---------------------------------------------------------------------------
// Blacksmith
// ---------------------------------------------------------------------------

// Java's instance initializer (:55-59).
Blacksmith::Blacksmith() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.BlacksmithSprite";

	properties_.add(Char::Property::IMMOVABLE);
}

// Java: @Override public Notes.Landmark landmark() (:61-64)
const char* Blacksmith::landmark() {
	return (!Quest::completed() || Quest::rewardsAvailable())
	           ? "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	             "Landmark.TROLL"
	           : nullptr;
}

// Java: @Override protected boolean act() (:66-76).
bool Blacksmith::act() {
	Char* const hero = Dungeon::heroChar();
	// Java: if (Dungeon.hero.buff(AscensionChallenge.class) != null)
	// No hero -> no ascension buff (the Mob.cpp headless policy).
	if (hero != nullptr && hero->buff(kAscensionChallenge) != nullptr) {
		die();
		// Java: Notes.remove( landmark() );
		removeLandmark(landmark());
		return true;
	} else if (!Quest::rewardsAvailable() && Quest::completed()) {
		// Java: Notes.remove( landmark() );
		removeLandmark(landmark());
	}
	return NPC::act();
}

// Java: @Override public boolean interact(Char c) (:78-169).
bool Blacksmith::interact(Char* c) {
	// Java: sprite.turnTo( pos, c.pos ); -- real with a linked sprite.
	if (static_cast<Char&>(*this).sprite != nullptr && c != nullptr) {
		static_cast<Char&>(*this).sprite->turnTo(pos, c->pos);
	}

	if (c != Dungeon::hero.get()) {
		return true;
	}

	if (!Quest::given_) {
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"Blacksmith::interact(): Dungeon.hero is null (Java NPE'd at "
				"hero.heroClass, Blacksmith.java:92)");
		}
		spd::String msg1;
		spd::String msg2;

		switch (Dungeon::hero->heroClass) {
		case hero::HeroClass::WARRIOR:
			msg1 = msg1 +
			       messages::Messages::get(&kBlacksmithClass,
			                               "intro_quest_warrior");
			break;
		case hero::HeroClass::MAGE:
			msg1 = msg1 +
			       messages::Messages::get(&kBlacksmithClass,
			                               "intro_quest_mage");
			break;
		case hero::HeroClass::ROGUE:
			msg1 = msg1 +
			       messages::Messages::get(&kBlacksmithClass,
			                               "intro_quest_rogue");
			break;
		case hero::HeroClass::HUNTRESS:
			msg1 = msg1 +
			       messages::Messages::get(&kBlacksmithClass,
			                               "intro_quest_huntress");
			break;
		case hero::HeroClass::DUELIST:
			msg1 = msg1 +
			       messages::Messages::get(&kBlacksmithClass,
			                               "intro_quest_duelist");
			break;
		case hero::HeroClass::CLERIC:
			msg1 = msg1 +
			       messages::Messages::get(&kBlacksmithClass,
			                               "intro_quest_cleric");
			break;
		}

		msg1 = msg1 + "\n\n" +
		       messages::Messages::get(&kBlacksmithClass, "intro_quest_start");

		switch (Quest::type) {
		case Quest::CRYSTAL:
			msg2 = msg2 + messages::Messages::get(&kBlacksmithClass,
			                                      "intro_quest_crystal");
			break;
		case Quest::GNOLL:
			msg2 = msg2 + messages::Messages::get(&kBlacksmithClass,
			                                      "intro_quest_gnoll");
			break;
		case Quest::FUNGI:
			msg2 = msg2 + messages::Messages::get(&kBlacksmithClass,
			                                      "intro_quest_fungi");
			break;
		}

		// Java: Game.runOnRenderThread(... GameScene.show(new WndQuest(...)
		//     { hide() { ... } }) ...); -- inline; the hide override is
		// BlacksmithIntroWindow.
		scenes::GameScene::show(spd::makeRef<BlacksmithIntroWindow>(
			*this, msg1.str(), msg2.str()));
	} else if (!Quest::completed_) {
		spd::String msg =
			messages::Messages::get(&kBlacksmithClass, "reminder") + "\n\n";
		switch (Quest::type) {
		case Quest::CRYSTAL:
			msg = msg + messages::Messages::get(&kBlacksmithClass,
			                                    "reminder_crystal");
			break;
		case Quest::GNOLL:
			msg = msg +
			      messages::Messages::get(&kBlacksmithClass, "reminder_gnoll");
			break;
		case Quest::FUNGI:
			msg = msg +
			      messages::Messages::get(&kBlacksmithClass, "reminder_fungi");
			break;
		}
		tell(msg);
	} else if (Quest::rewardsAvailable()) {
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"Blacksmith::interact(): Dungeon.hero is null "
				"(Blacksmith.java:155)");
		}
		// Java: Game.runOnRenderThread(... if (Quest.smithRewards != null &&
		//     Quest.smiths > 0) GameScene.show(new WndBlacksmith.WndSmith(...));
		//     else GameScene.show(new WndBlacksmith(...)); ...); -- inline.
		// The port's empty list stands for Java's null smithRewards.
		if (!Quest::smithRewards.isEmpty() && Quest::smiths > 0) {
			scenes::GameScene::show(
				spd::makeRef<windows::WndBlacksmith::WndSmith>(
					*this, *Dungeon::hero));
		} else {
			scenes::GameScene::show(spd::makeRef<windows::WndBlacksmith>(
				*this, *Dungeon::hero));
		}
	} else {
		tell(messages::Messages::get(&kBlacksmithClass, "get_lost"));
	}

	return true;
}

// Java: private void tell( String text ) (:171-178).
void Blacksmith::tell(const spd::String& text) {
	// Java: Game.runOnRenderThread(... GameScene.show(new WndQuest(
	//     Blacksmith.this, text)) ...); -- inline in the port.
	scenes::GameScene::show(
		spd::makeRef<windows::WndQuest>(*this, text.str()));
}

// Java: @Override public int defenseSkill( Char enemy ) (:180-183)
int32_t Blacksmith::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public void damage( int dmg, Object src ) (:185-188)
void Blacksmith::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
	// do nothing
}

// Java: @Override public boolean add( Buff buff ) (:190-193)
bool Blacksmith::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:195-198)
bool Blacksmith::reset() {
	return true;
}

const char* Blacksmith::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Blacksmith",
	Blacksmith);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
