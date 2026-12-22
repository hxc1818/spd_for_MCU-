// SPD-MCU -- port of ...actors.mobs.npcs.Ghost (SPN v4.0.3), implementation.
// Ghost.h owns the scope and the guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Ghost.h"

#include <cstddef>
#include <cstdint>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FetidRat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollTrickster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GreatCrab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/generated_armor_pieces.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndQuest.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSadGhost.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Callback.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Ghost";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";

// Java: private static final String NODE = "sadGhost"; and node keys
// (:241-251). Save format, verbatim.
const char* const NODE = "sadGhost";
const char* const SPAWNED = "spawned";
const char* const TYPE = "type";
const char* const GIVEN = "given";
const char* const PROCESSED = "processed";
const char* const DEPTH = "depth";
const char* const WEAPON = "weapon";
const char* const ARMOR = "armor";
const char* const ENCHANT = "enchant";
const char* const GLYPH = "glyph";

// The Messages class chain Ghost.java walks: Ghost -> NPC -> Mob -> Char ->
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
const messages::MessageClass kGhostClass{kName, &kNpcClass};

// Java: process()/interact()'s anonymous Callback that replays the level music
// once the 1s fade-out completes.
class ReplayLevelMusicCallback : public watabou::utils::Callback {
public:
	void call() override {
		if (Dungeon::level != nullptr) {
			Dungeon::level->playLevelMusic();
		}
	}
};

// Java's anonymous WndQuest subclass in interact() (:193-206): on hide it
// fades the music out and replays the level music.
class QuestIntroWindow : public windows::WndQuest {
public:
	QuestIntroWindow(Ghost& ghost, const std::string& text)
	    : WndQuest(ghost, text) {}

	void hide() override {
		WndQuest::hide();
		watabou::noosa::Music::instance().fadeOut(
			1.0f, spd::makeRef<ReplayLevelMusicCallback>());
	}
};

levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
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

bool boolAt(const watabou::utils::BoolArray& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// Ghost.Quest
// ---------------------------------------------------------------------------

bool Ghost::Quest::spawned = false;
int32_t Ghost::Quest::type = 0;
bool Ghost::Quest::given = false;
bool Ghost::Quest::processed_ = false;
int32_t Ghost::Quest::depth = 0;
spd::Ref<items::weapon::Weapon> Ghost::Quest::weapon;
spd::Ref<items::armor::Armor> Ghost::Quest::armor;
spd::Ref<items::weapon::Weapon::Enchantment> Ghost::Quest::enchant;
spd::Ref<items::armor::Armor::Glyph> Ghost::Quest::glyph;

// Java: public static void reset() (:232-239).
void Ghost::Quest::reset() {
	spawned = false;

	weapon = nullptr;
	armor = nullptr;
	enchant = nullptr;
	glyph = nullptr;
}

// Java: public static void storeInBundle( Bundle bundle ) (:253-277).
void Ghost::Quest::storeInBundle(spd::Bundle& bundle) {
	spd::Bundle node;

	node.putBool(SPAWNED, spawned);

	if (spawned) {
		node.putInt(TYPE, type);

		node.putBool(GIVEN, given);
		node.putInt(DEPTH, depth);
		node.putBool(PROCESSED, processed_);

		node.putBundlable(WEAPON, weapon.get());
		node.putBundlable(ARMOR, armor.get());

		if (enchant != nullptr) {
			node.putBundlable(ENCHANT, enchant.get());
			node.putBundlable(GLYPH, glyph.get());
		}
	}

	bundle.putBundle(NODE, node);
}

// Java: public static void restoreFromBundle( Bundle bundle ) (:279-301).
void Ghost::Quest::restoreFromBundle(spd::Bundle& bundle) {
	spd::Bundle node = bundle.getBundle(NODE);

	if (!node.isNull() && (spawned = node.getBoolean(SPAWNED))) {
		type = node.getInt(TYPE);
		given = node.getBoolean(GIVEN);
		processed_ = node.getBoolean(PROCESSED);

		depth = node.getInt(DEPTH);

		// Java: weapon = (Weapon)node.get( WEAPON ); armor = (Armor)node.get( ARMOR );
		// A missing key is Java's null.
		if (node.contains(WEAPON)) {
			spd::Bundlable* const raw = node.get(WEAPON);
			weapon = raw != nullptr
			             ? spd::Ref<items::weapon::Weapon>(
			                   static_cast<items::weapon::Weapon*>(raw))
			             : nullptr;
		} else {
			weapon = nullptr;
		}
		if (node.contains(ARMOR)) {
			spd::Bundlable* const raw = node.get(ARMOR);
			armor = raw != nullptr
			            ? spd::Ref<items::armor::Armor>(
			                  static_cast<items::armor::Armor*>(raw))
			            : nullptr;
		} else {
			armor = nullptr;
		}

		if (node.contains(ENCHANT)) {
			spd::Bundlable* const rawEnchant = node.get(ENCHANT);
			enchant = rawEnchant != nullptr
			              ? spd::Ref<items::weapon::Weapon::Enchantment>(
			                    static_cast<items::weapon::Weapon::Enchantment*>(
			                        rawEnchant))
			              : nullptr;
			spd::Bundlable* const rawGlyph = node.get(GLYPH);
			glyph = rawGlyph != nullptr
			            ? spd::Ref<items::armor::Armor::Glyph>(
			                  static_cast<items::armor::Armor::Glyph*>(rawGlyph))
			            : nullptr;
		} else {
			enchant = nullptr;
			glyph = nullptr;
		}
	} else {
		reset();
	}
}

// Java: public static void spawn( SewerLevel level, Room room ) (:303-365).
void Ghost::Quest::spawn(levels::SewerLevel& level, levels::rooms::Room& room) {
	if (!spawned && Dungeon::depth > 1 &&
	    watabou::utils::Random::Int(5 - Dungeon::depth) == 0) {
		const spd::Ref<Ghost> ghost = spd::makeRef<Ghost>();
		do {
			ghost->pos = level.pointToCell(room.random());
		} while (ghost->pos == -1 ||
		         boolAt(level.solid, ghost->pos, "Ghost::Quest::spawn(solid)") ||
		         !boolAt(level.openSpace, ghost->pos,
		                 "Ghost::Quest::spawn(openSpace)") ||
		         ghost->pos == level.exit());
		level.mobs.add(ghost);

		spawned = true;
		// dungeon depth determines type of quest.
		// depth2=fetid rat, 3=gnoll trickster, 4=great crab
		type = Dungeon::depth - 1;

		given = false;
		processed_ = false;
		depth = Dungeon::depth;

		// 50%:tier2, 30%:tier3, 15%:tier4, 5%:tier5
		float armorWeights[] = {0, 0, 10, 6, 3, 1};
		switch (watabou::utils::Random::chances(armorWeights, 6)) {
		case 3:
			armor = spd::makeRef<items::armor::MailArmor>();
			break;
		case 4:
			armor = spd::makeRef<items::armor::ScaleArmor>();
			break;
		case 5:
			armor = spd::makeRef<items::armor::PlateArmor>();
			break;
		default:
		case 2:
			armor = spd::makeRef<items::armor::LeatherArmor>();
			break;
		}
		// 50%:tier2, 30%:tier3, 15%:tier4, 5%:tier5
		const int32_t wepTier = watabou::utils::Random::chances(armorWeights, 6);
		const std::array<items::Generator::Category, 5>& tiers =
			items::Generator::wepTiers();
		if (wepTier < 1 || static_cast<size_t>(wepTier) > tiers.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Ghost::Quest::spawn: Generator.wepTiers[%d], length %d",
				wepTier - 1, static_cast<int>(tiers.size()));
		}
		weapon = std::static_pointer_cast<items::weapon::Weapon>(
			items::Generator::random(
				tiers[static_cast<size_t>(wepTier - 1)]));

		// clear weapon's starting properties
		weapon->level(0);
		weapon->enchant(nullptr);
		weapon->cursed = false;

		// 50%:+0, 30%:+1, 15%:+2, 5%:+3
		const float itemLevelRoll = watabou::utils::Random::Float();
		int32_t itemLevel;
		if (itemLevelRoll < 0.5f) {
			itemLevel = 0;
		} else if (itemLevelRoll < 0.8f) {
			itemLevel = 1;
		} else if (itemLevelRoll < 0.95f) {
			itemLevel = 2;
		} else {
			itemLevel = 3;
		}
		weapon->upgrade(itemLevel);
		armor->upgrade(itemLevel);

		// 20% base chance to be enchanted, stored separately so status isn't
		// revealed early. We generate first so that the outcome doesn't
		// affect the number of RNG rolls.
		// Both factories are loud stubs in this build (no enchantment/glyph
		// is ported), which is the documented seam.
		enchant = items::weapon::Weapon::Enchantment::random();
		glyph = items::armor::Armor::Glyph::random();

		const float enchantRoll = watabou::utils::Random::Float();
		// Java: if (enchantRoll > 0.2f * ParchmentScrap.enchantChanceMultiplier())
		// ParchmentScrap is unported; the branch is part of the same seam.
		if (enchantRoll > 0.2f * 1.0f) {
			enchant = nullptr;
			glyph = nullptr;
		}
	}
}

// Java: public static void process() (:367-388).
void Ghost::Quest::process() {
	if (spawned && given && !processed_ && (depth == Dungeon::depth)) {
		// Java: GLog.n( Messages.get(Ghost.class, "find_me") );
		utils::GLog::n(messages::Messages::get(&kGhostClass, "find_me"));
		// Java: Sample.INSTANCE.play(Assets.Sounds.GHOST);
		watabou::noosa::Sample::instance().play(Assets::Sounds::GHOST);
		processed_ = true;
		questScoreAt(0) += 1000;

		// Java: Game.runOnRenderThread(... Music.INSTANCE.fadeOut(1f, ...)); --
		// render-thread callbacks run inline in the port.
		watabou::noosa::Music::instance().fadeOut(
			1.0f, spd::makeRef<ReplayLevelMusicCallback>());
	}
}

// Java: public static boolean active() (:390-392).
bool Ghost::Quest::active() {
	return spawned && given && !processed_ && depth == Dungeon::depth;
}

// Java: public static void complete() (:394-399).
void Ghost::Quest::complete() {
	weapon = nullptr;
	armor = nullptr;

	// Java: Notes.remove( Notes.Landmark.GHOST );
	journal::Notes::remove(journal::Notes::Landmark::GHOST);
}

// Java: public static boolean processed() (:401-403)
bool Ghost::Quest::processed() {
	return spawned && processed_;
}

// Java: public static boolean completed() (:405-407)
bool Ghost::Quest::completed() {
	return processed() && weapon == nullptr && armor == nullptr;
}

// ---------------------------------------------------------------------------
// Ghost
// ---------------------------------------------------------------------------

// Java's instance initializer (:60-70).
Ghost::Ghost() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GhostSprite";

	flying = true;

	WANDERING = spd::makeRef<Wandering>(*this);
	state = WANDERING;

	// not actually large of course, but this makes the ghost stick to the
	// exit room
	properties_.add(Char::Property::LARGE);
}

// Java: private class Wandering extends Mob.Wandering (:72-82).
Ghost::Wandering::Wandering(Ghost& ghost) : Mob::Wandering(ghost) {}

// Java: @Override protected int randomDestination() (:74-81).
int Ghost::Wandering::randomDestination() {
	const int pos = Mob::Wandering::randomDestination();
	// cannot wander onto heaps or the level exit
	levels::Level& level = levelOrThrow("Ghost$Wandering::randomDestination()");
	if (level.heaps.get(pos) != nullptr || pos == level.exit()) {
		return -1;
	}
	return pos;
}

// Java: @Override public Notes.Landmark landmark() (:84-87)
const char* Ghost::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".GHOST";
}

// Java: @Override protected boolean act() (:89-97).
bool Ghost::act() {
	Char* const hero = Dungeon::heroChar();
	// Java: if (Dungeon.hero.buff(AscensionChallenge.class) != null)
	if (hero != nullptr && hero->buff(kAscensionChallenge) != nullptr) {
		die();
		// Java: Notes.remove( landmark() );
		journal::Notes::remove(journal::Notes::Landmark::GHOST);
		return true;
	}
	return NPC::act();
}

// Java: @Override public int defenseSkill( Char enemy ) (:99-102)
int32_t Ghost::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public float speed() (:104-107)
float Ghost::speed() {
	return 0.5f;
}

// Java: @Override protected Char chooseEnemy() (:109-112) -- return null;
Char* Ghost::chooseEnemy() {
	return nullptr;
}

// Java: @Override public void damage( int dmg, Object src ) (:114-117)
void Ghost::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
	// do nothing
}

// Java: @Override public boolean add( Buff buff ) (:119-122)
bool Ghost::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean reset() (:124-127)
bool Ghost::reset() {
	return true;
}

// Java: @Override public boolean interact(Char c) (:129-214).
bool Ghost::interact(Char* c) {
	// Java: sprite.turnTo( pos, c.pos ); -- real with a linked sprite.
	if (static_cast<Char&>(*this).sprite != nullptr && c != nullptr) {
		static_cast<Char&>(*this).sprite->turnTo(pos, c->pos);
	}

	// Java: Sample.INSTANCE.play( Assets.Sounds.GHOST );
	watabou::noosa::Sample::instance().play(Assets::Sounds::GHOST);

	if (c != Dungeon::hero.get()) {
		return NPC::interact(c);
	}

	if (Quest::given) {
		if (Quest::weapon != nullptr) {
			if (Quest::processed_) {
				// Java: GameScene.show(new WndSadGhost(Ghost.this, Quest.type));
				scenes::GameScene::show(
					spd::makeRef<windows::WndSadGhost>(*this, Quest::type));
			} else {
				// Java: GameScene.show(new WndQuest(Ghost.this, ...));
				switch (Quest::type) {
				case 2:
					scenes::GameScene::show(spd::makeRef<windows::WndQuest>(
						*this,
						messages::Messages::get(&kGhostClass, "gnoll_2")
							.str()));
					break;
				case 3:
					scenes::GameScene::show(spd::makeRef<windows::WndQuest>(
						*this,
						messages::Messages::get(&kGhostClass, "crab_2")
							.str()));
					break;
				case 1:
				default:
					scenes::GameScene::show(spd::makeRef<windows::WndQuest>(
						*this,
						messages::Messages::get(&kGhostClass, "rat_2")
							.str()));
					break;
				}
			}
		}
	} else {
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"Ghost::interact(): Dungeon.hero is null (Ghost.java:176)");
		}
		// Hero::name() is not ported (Hero.h); className() is Java's name()
		// whenever no disguise buff is active.
		spd::Ref<Mob> questBoss;
		spd::String txtQuest;
		switch (Quest::type) {
		case 2:
			questBoss = spd::makeRef<GnollTrickster>();
			txtQuest = messages::Messages::get(
				&kGhostClass, "gnoll_1",
				messages::Messages::titleCase(Dungeon::hero->className()));
			break;
		case 3:
			questBoss = spd::makeRef<GreatCrab>();
			txtQuest = messages::Messages::get(
				&kGhostClass, "crab_1",
				messages::Messages::titleCase(Dungeon::hero->className()));
			break;
		case 1:
		default:
			questBoss = spd::makeRef<FetidRat>();
			txtQuest = messages::Messages::get(
				&kGhostClass, "rat_1",
				messages::Messages::titleCase(Dungeon::hero->className()));
			break;
		}

		questBoss->pos =
			levelOrThrow("Ghost::interact()").randomRespawnCell(this);

		if (questBoss->pos != -1) {
			// Java: GameScene.add(questBoss); Quest.given = true;
			scenes::GameScene::add(questBoss);
			Quest::given = true;
			// Java: Game.runOnRenderThread(... GameScene.show(new WndQuest(...)
			//     { hide() { ... Music ... } }) ...) -- inline in the port.
			scenes::GameScene::show(
				spd::makeRef<QuestIntroWindow>(*this, txtQuest.str()));
		}
	}

	return true;
}

const char* Ghost::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Ghost", Ghost);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
