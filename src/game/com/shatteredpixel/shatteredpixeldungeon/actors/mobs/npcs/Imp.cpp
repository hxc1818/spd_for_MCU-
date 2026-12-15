// SPD-MCU -- port of ...actors.mobs.npcs.Imp (SPN v4.0.3), implementation.
// Imp.h owns the scope, the representation decisions and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DwarfToken.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";
const char* const kDwarfToken =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";

// Java: private static final String NODE = "demon"; and the node keys
// (:234-248). Save format, verbatim.
const char* const NODE = "demon";
const char* const SPAWNED = "spawned";
const char* const OLD_QUEST = "old_quest";
const char* const ALTERNATIVE = "alternative";
const char* const REWARD = "reward";
const char* const GIVEN = "given";
const char* const COMPLETED = "completed";
const char* const HAZRD_FREEBIES = "hazard_freebies";
const char* const SCORE = "score";
const char* const REWARD_OPTIONS = "reward_options";
const char* const MIRROR_USED = "mirror_used";

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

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

bool visitedAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.visited.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: visited[%d], length %d",
			where, cell, static_cast<int>(level.visited.size()));
	}
	return level.visited[static_cast<size_t>(cell)] != 0;
}

int32_t& questScoreAt(size_t i) {
	if (i >= Statistics::questScores.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Statistics.questScores[%d], length %d",
		                        static_cast<int>(i),
		                        static_cast<int>(Statistics::questScores.size()));
	}
	return Statistics::questScores[i];
}

bool nameIn(const Char& ch, std::initializer_list<const char*> names) {
	for (const char* const name : names) {
		if (std::strcmp(ch.javaClassName(), name) == 0) return true;
	}
	return false;
}

// instanceof Monk / instanceof Golem. The lists cover the Java subclasses at
// the pinned version; the vault family is out of this batch and documented.
bool isMonk(const Char& ch) {
	return nameIn(
		ch,
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Senior",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
		 "DKMonk"});
}

bool isGolem(const Char& ch) {
	return nameIn(
		ch,
		{"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem",
		 "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
		 "DKGolem"});
}

// The Messages class chain Imp.java walks: Imp -> NPC -> Mob -> Char ->
// Actor -> java.lang.Object.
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
const messages::MessageClass kImpClass{kName, &kNpcClass};

}  // namespace

// ---------------------------------------------------------------------------
// Imp.Quest state
// ---------------------------------------------------------------------------

bool Imp::Quest::spawned = false;
bool Imp::Quest::oldQuest = false;
bool Imp::Quest::alternative = false;
bool Imp::Quest::given_ = false;
bool Imp::Quest::completed = false;
spd::Ref<items::Item> Imp::Quest::reward;
spd::ArrayList<spd::Ref<items::Item>> Imp::Quest::rewardOptions;
int32_t Imp::Quest::hazardFreebies = 0;
bool Imp::Quest::mirrorUsed = false;
int32_t Imp::Quest::score = 0;

// Java: public static void reset() (:223-232).
void Imp::Quest::reset() {
	spawned = false;
	given_ = false;
	completed = false;

	reward = nullptr;
	hazardFreebies = 2;
	mirrorUsed = false;
	score = 0;
}

// Java: public static void storeInBundle( Bundle bundle ) (:251-272).
void Imp::Quest::storeInBundle(spd::Bundle& bundle) {
	spd::Bundle node;

	node.putBool(SPAWNED, spawned);

	if (spawned) {
		node.putBool(OLD_QUEST, oldQuest);
		node.putBool(ALTERNATIVE, alternative);

		node.putBool(GIVEN, given_);
		node.putBool(COMPLETED, completed);
		node.putBundlable(REWARD, reward.get());

		node.putInt(HAZRD_FREEBIES, hazardFreebies);
		node.putInt(SCORE, score);

		std::vector<spd::Bundlable*> options;
		for (const spd::Ref<items::Item>& i : rewardOptions) {
			options.push_back(i.get());
		}
		node.putCollection(REWARD_OPTIONS, options);
		node.putBool(MIRROR_USED, mirrorUsed);
	}

	bundle.putBundle(NODE, node);
}

// Java: public static void restoreFromBundle( Bundle bundle ) (:274-303).
void Imp::Quest::restoreFromBundle(spd::Bundle& bundle) {
	spd::Bundle node = bundle.getBundle(NODE);

	if (!node.isNull() && (spawned = node.getBoolean(SPAWNED))) {
		if (node.contains(OLD_QUEST)) {
			oldQuest = node.getBoolean(OLD_QUEST);
		} else {
			oldQuest = true;
		}
		if (oldQuest) {
			alternative = node.getBoolean(ALTERNATIVE);
			score = 0;
			rewardOptions.clear();
			mirrorUsed = false;
		} else {
			alternative = false;
			hazardFreebies = node.getInt(HAZRD_FREEBIES);
			mirrorUsed = node.getBoolean(MIRROR_USED);
			score = node.getInt(SCORE);
			rewardOptions.clear();
			for (spd::Bundlable* const b : node.getCollection(REWARD_OPTIONS)) {
				rewardOptions.add(
					spd::Ref<items::Item>(static_cast<items::Item*>(b)));
			}
		}

		// Java: reward = (Item)node.get( REWARD ); -- a missing key is null
		// (Bundle.put wrote nothing for a null reward).
		reward = nullptr;
		if (node.contains(REWARD)) {
			spd::Bundlable* const raw = node.get(REWARD);
			if (raw != nullptr) {
				reward = spd::Ref<items::Item>(static_cast<items::Item*>(raw));
			}
		}

		given_ = node.getBoolean(GIVEN);
		completed = node.getBoolean(COMPLETED);
	}
}

// Java: public static ArrayList<Room> spawn( ArrayList<Room> rooms )
// (:305-357).
spd::ArrayList<spd::Ref<levels::rooms::Room>>& Imp::Quest::spawn(
	spd::ArrayList<spd::Ref<levels::rooms::Room>>& rooms) {
	if (!spawned && Dungeon::depth > 16 &&
	    watabou::utils::Random::Int(20 - Dungeon::depth) == 0) {
		// Java: rooms.add(new AmbitiousImpRoom()); then the artifact/ring/
		// weapon/armor/wand reward generation. The room class and most of the
		// reward items are unported.
		unportedMethod("Imp::Quest::spawn()",
		               "levels.rooms.quest.AmbitiousImpRoom and the quest "
		               "reward generation (Imp.java:308-353)");
	}

	return rooms;
}

// Java: public static boolean given() (:359-361)
bool Imp::Quest::given() {
	return given_;
}

// Java: public static boolean isOld() (:363-365)
bool Imp::Quest::isOld() {
	return oldQuest;
}

// Java: public static void oldProcess( Mob mob ) (:367-375).
void Imp::Quest::oldProcess(mobs::Mob& mob) {
	if (spawned && oldQuest && given_ && !completed && Dungeon::depth != 20) {
		if ((alternative && isMonk(mob)) || (!alternative && isGolem(mob))) {
			// Java: Dungeon.level.drop( new DwarfToken(), mob.pos ).sprite.drop();
			levelOrThrow("Imp::Quest::oldProcess()")
				.drop(spd::makeRef<items::quest::DwarfToken>(), mob.pos);
		}
	}
}

// Java: public static void oldComplete() (:377-383).
void Imp::Quest::oldComplete() {
	reward = nullptr;
	completed = true;

	questScoreAt(3) = 4000;
	// Java: Notes.remove( Notes.Landmark.IMP ); -- journal bookkeeping.
}

// Java: public static void complete( int score ) (:385-391). The parameter
// shadows the field in Java; C++ forbids that, so it is scoreValue here.
void Imp::Quest::complete(int32_t scoreValue) {
	completed = true;

	Imp::Quest::score = scoreValue;
	questScoreAt(3) += scoreValue;
	// Java: Notes.remove( Notes.Landmark.IMP ); -- journal bookkeeping.
}

// Java: public static boolean isCompleted() (:393-395)
bool Imp::Quest::isCompleted() {
	return spawned && completed;
}

// Java: public static boolean earnedShop() (:397-399)
bool Imp::Quest::earnedShop() {
	return completed && (oldQuest || score >= 1000);
}

// ---------------------------------------------------------------------------
// Imp
// ---------------------------------------------------------------------------

// Java's instance initializer (:57-61).
Imp::Imp() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ImpSprite";

	properties_.add(Char::Property::IMMOVABLE);
}

// Java: @Override public Notes.Landmark landmark() (:65-68)
const char* Imp::landmark() {
	return Quest::isCompleted()
	           ? nullptr
	           : "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	             "Landmark.IMP";
}

// Java: @Override protected boolean act() (:70-97).
bool Imp::act() {
	Char* const hero = Dungeon::heroChar();
	levels::Level& level = levelOrThrow("Imp::act()");

	// Java: if (Dungeon.hero.buff(AscensionChallenge.class) != null)
	// With no hero there is no ascension buff (the Mob.cpp headless policy).
	if (hero != nullptr && hero->buff(kAscensionChallenge) != nullptr) {
		die();
		return true;
	}

	// extra logic in case imp is holding the quest reward
	if (Quest::isCompleted() && Quest::reward != nullptr) {
		level.drop(Quest::reward, pos);
		throwItems();
		Quest::reward = nullptr;
	}

	// The flee gate reads Dungeon.hero.pos; without a hero the condition is
	// skipped (Java would NPE). An out-of-range pos is Java's AIOOB, kept loud.
	bool heroInFov = true;
	if (hero != nullptr && !fieldOfView.empty()) {
		if (hero->pos < 0 ||
		    static_cast<size_t>(hero->pos) >= fieldOfView.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Imp::act(): fieldOfView[%d], length %d", hero->pos,
				static_cast<int>(fieldOfView.size()));
		}
		heroInFov = fieldOfView[static_cast<size_t>(hero->pos)] != 0;
	}
	if (Quest::isCompleted() && Quest::score >= 1000 && hero != nullptr &&
	    !fieldOfView.empty() && !heroInFov) {
		flee();
	} else if (!Quest::given() &&
	           visitedAt(level, pos, "Imp::act()")) {
		if (!seenBefore && heroFovAt(level, pos, "Imp::act()")) {
			if (hero != nullptr) {
				// Java: yell( Messages.get(this, "hey",
				//     Messages.titleCase(Dungeon.hero.name())) );
				unportedMethod("Imp::act()",
				               "GLog (yell) and Hero::name() (Imp.java:89)");
			}
			// With no hero there is nobody to greet; Java NPE'd on the name.
		}
	} else {
		seenBefore = false;
	}

	return NPC::act();
}

// Java: @Override public int defenseSkill( Char enemy ) (:99-102)
int32_t Imp::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public void damage( int dmg, Object src ) (:104-107)
void Imp::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
	// do nothing
}

// Java: @Override public boolean add( Buff buff ) (:109-112)
bool Imp::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:114-117)
bool Imp::reset() {
	return true;
}

// Java: @Override public boolean interact(Char c) (:119-185).
bool Imp::interact(Char* c) {
	// Java: sprite.turnTo( pos, Dungeon.hero.pos ); -- VFX only; a null
	// sprite is the headless state, a real one refuses.
	if (static_cast<Char&>(*this).sprite != nullptr) {
		unportedMethod("Imp::interact()",
		               "CharSprite::turnTo (Imp.java:122)");
	}

	if (c != Dungeon::hero.get()) {
		return true;
	}

	// pre v4.4.0 logic
	if (Quest::oldQuest) {
		if (Quest::given_) {
			if (!Dungeon::hero) {
				spd::throwJavaException(
					"NullPointerException",
					"Imp::interact(): Dungeon.hero is null (Imp.java:132)");
			}
			const spd::Ref<items::Item> tokens =
				Dungeon::hero->belongings.getItem(kDwarfToken);
			if (tokens != nullptr &&
			    (tokens->quantity() >= 5 ||
			     (!Quest::alternative && tokens->quantity() >= 4))) {
				// Java: Game.runOnRenderThread(... WndImpOld ...);
				unportedMethod("Imp::interact()",
				               "WndImpOld (Imp.java:137)");
			} else {
				tell(messages::Messages::get(
					&kImpClass,
					Quest::alternative ? "old_monks_2" : "old_golems_2"));
			}
		} else {
			tell(messages::Messages::get(&kImpClass, "old_intro"));
			Quest::given_ = true;
			Quest::completed = false;
		}
	} else {
		if (!Quest::given()) {
			// Java: Game.runOnRenderThread(... WndQuest ...);
			unportedMethod("Imp::interact()", "WndQuest (Imp.java:158)");
		} else if (!Quest::isCompleted()) {
			tell(messages::Messages::get(&kImpClass, "quest_in_progress"));
		} else {
			if (Quest::score < 1000) {
				tell(messages::Messages::get(&kImpClass,
				                             "quest_completed_bad"));
			} else if (Quest::score < 4000) {
				tell(messages::Messages::get(&kImpClass,
				                             "quest_completed_good"));
			} else {
				tell(messages::Messages::get(&kImpClass,
				                             "quest_completed_great"));
			}
		}
	}

	return true;
}

// Java: public void flee() (:196-202).
void Imp::flee() {
	// Java: yell( Messages.get(this, "cya", Messages.titleCase(
	//     Dungeon.hero.name())) );
	// The first statement already needs GLog and the hero name.
	unportedMethod("Imp::flee()", "GLog (yell) and Hero::name() (Imp.java:198)");
}

// Java: private void tell( String text ) (:187-194).
void Imp::tell(const spd::String& text) {
	(void)text;
	unportedMethod("Imp::tell()", "WndQuest (Imp.java:191)");
}

const char* Imp::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Imp", Imp);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
