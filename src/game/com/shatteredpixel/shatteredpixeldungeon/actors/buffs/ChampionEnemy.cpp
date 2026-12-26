// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ChampionEnemy (SPN v4.0.3), implementation. ChampionEnemy.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ChampionEnemy.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using PathFinder = spd::game::com::watabou::utils::PathFinder;
using Random = spd::game::com::watabou::utils::Random;
using BoolArray = spd::game::com::watabou::utils::BoolArray;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";
const char* const kBlazingName = "com.shatteredpixel.shatteredpixeldungeon."
                                "actors.buffs.ChampionEnemy$Blazing";
const char* const kProjectingName = "com.shatteredpixel.shatteredpixeldungeon."
                                   "actors.buffs.ChampionEnemy$Projecting";
const char* const kAntiMagicName = "com.shatteredpixel.shatteredpixeldungeon."
                                  "actors.buffs.ChampionEnemy$AntiMagic";
const char* const kGiantName = "com.shatteredpixel.shatteredpixeldungeon."
                              "actors.buffs.ChampionEnemy$Giant";
const char* const kBlessedName = "com.shatteredpixel.shatteredpixeldungeon."
                                "actors.buffs.ChampionEnemy$Blessed";
const char* const kGrowingName = "com.shatteredpixel.shatteredpixeldungeon."
                                "actors.buffs.ChampionEnemy$Growing";

const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

// The mob names the champion roll treats specially. Exact -fno-rtti names,
// DwarfKing's convention, with this tree's known subclasses spelled out.
const char* const kCrab = "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab";
const char* const kGreatCrab = "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GreatCrab";
const char* const kThief = "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief";
const char* const kBandit = "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit";
const char* const kGuard = "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Guard";
const char* const kBat = "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bat";

// Java's HashSet.addAll: union, no duplicates (the port's lists are
// ArrayLists).
void addAllDistinct(spd::ArrayList<spd::String>& dst,
                    const spd::ArrayList<spd::String>& src) {
	for (const spd::String& s : src) {
		if (!dst.contains(s)) {
			dst.add(s);
		}
	}
}

// Java's Ref-the-flows-need: a Char passed to Buff::affect must be owned.
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: the char is not Ref-owned; Java's GC always produced one",
			where);
	}
	return ref;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Dungeon.level is null (Java NPE'd at Dungeon.level)", where);
	}
	return *Dungeon::level;
}

// Java's array index on a char position: out of range was an
// ArrayIndexOutOfBoundsException, never UB.
void checkCell(int32_t cell, int32_t length, const char* where) {
	if (cell < 0 || cell >= length) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the level (length %d)", where, cell, length);
	}
}

// Java: Dungeon.scalingDepth() (Dungeon.java:447-453). Dungeon.cpp's stub
// refuses while a hero exists (it predates AscensionChallenge), so the exact
// body is reproduced here.
int32_t scalingDepth() {
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kAscensionChallenge) != nullptr) {
		return 26;
	}
	return Dungeon::depth;
}

bool isOneOf(const mobs::Mob& m, const char* const* names, size_t count) {
	const char* const n = m.javaClassName();
	for (size_t i = 0; i < count; i++) {
		if (std::strcmp(n, names[i]) == 0) {
			return true;
		}
	}
	return false;
}

bool isCrab(const mobs::Mob& m) {
	static const char* const kNames[] = {kCrab, kGreatCrab};
	return isOneOf(m, kNames, 2);
}

bool isThief(const mobs::Mob& m) {
	static const char* const kNames[] = {kThief, kBandit};
	return isOneOf(m, kNames, 2);
}

bool isGuard(const mobs::Mob& m) {
	static const char* const kNames[] = {kGuard};
	return isOneOf(m, kNames, 1);
}

bool isBat(const mobs::Mob& m) {
	static const char* const kNames[] = {kBat};
	return isOneOf(m, kNames, 1);
}

// PathFinder.distance[pos] with Java's AIOOBE for an out-of-range position.
int32_t distanceAt(int32_t pos) {
	if (pos < 0 || static_cast<size_t>(pos) >= PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ChampionEnemy: PathFinder.distance[%d] is out of range", pos);
	}
	return PathFinder::distance[static_cast<size_t>(pos)];
}

// Java: BArray.not(level.solid, null) followed by the char pass, which marks
// the champion's own tile passable and every other occupied tile blocked.
BoolArray passableIgnoringChars(levels::Level& level, const Char* target) {
	BoolArray passable = spd::game::com::watabou::utils::BArray::not_(
		level.solid, nullptr);
	for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
		Char* const ch = actorRef->asChar();
		if (ch == nullptr) {
			continue;
		}
		checkCell(ch->pos, level.length(), "ChampionEnemy::canAttackWithExtraReach");
		passable[static_cast<size_t>(ch->pos)] = ch == target ? 1 : 0;
	}
	return passable;
}

}  // namespace

// Java's instance initializer (:44-47) plus the AllyBuff immunity (:85-87).
ChampionEnemy::ChampionEnemy() {
	type = buffType::POSITIVE;
	revivePersists = true;
	immunities_.add(spd::String(kAllyBuff));
}

// Java (:49-52).
int32_t ChampionEnemy::icon() {
	return ui::BuffIndicator::CORRUPT;
}

// Java (:54-57).
void ChampionEnemy::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(color);
}

// Java (:59-64). CharSprite is unported: with the headless null sprite the
// aura calls cannot happen (Java would NPE), a real sprite refuses loudly.
void ChampionEnemy::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->aura(color, rays);
	} else {
		target->sprite->clearAura();
	}
}

// Java (:66-68).
void ChampionEnemy::onAttackProc(Char& enemy) {
	(void)enemy;
}

// Java (:70-72).
bool ChampionEnemy::canAttackWithExtraReach(Char& enemy) {
	(void)enemy;
	return false;
}

// Java (:74-76) / (:78-80) / (:82-84).
float ChampionEnemy::meleeDamageFactor() {
	return 1.0f;
}

float ChampionEnemy::damageTakenFactor() {
	return 1.0f;
}

float ChampionEnemy::evasionAndAccuracyFactor() {
	return 1.0f;
}

// Java (:90-123).
void ChampionEnemy::rollForChampion(mobs::Mob& m) {
	Dungeon::mobsToChampion--;

	// We roll for a champion enemy even if we aren't spawning one, so that
	// mobsToChampion does not affect levelgen RNG (the number of Random.Int()
	// calls is constant).
	const char* buffCls = nullptr;
	switch (Random::Int(6)) {
	case 0:
	default:
		buffCls = kBlazingName;
		break;
	case 1:
		buffCls = kProjectingName;
		break;
	case 2:
		buffCls = kAntiMagicName;
		break;
	case 3:
		buffCls = kGiantName;
		break;
	case 4:
		buffCls = kBlessedName;
		break;
	case 5:
		buffCls = kGrowingName;
		break;
	}

	if (Dungeon::mobsToChampion <= 0.0f &&
	    Dungeon::isChallenged(Challenges::CHAMPION_ENEMIES)) {
		const int32_t depth = scalingDepth();

		// Block certain standout enemies on the early floors.
		if (isCrab(m) && depth <= 3) return;
		if (isThief(m) && depth <= 4) return;
		if (isGuard(m) && depth <= 7) return;
		if (isBat(m) && depth <= 9) return;

		Buff::affect<ChampionEnemy>(
			requireCharRef(m, "ChampionEnemy::rollForChampion"), buffCls);
		// Mobs until a champion scales from 1/8 to 1/6 as depth increases.
		Dungeon::mobsToChampion +=
			8.0f - static_cast<float>(spd::Math::min(20, depth - 1)) / 10.0f;
		if (m.state != m.PASSIVE) {
			m.state = m.WANDERING;
		}
	}
}

const char* ChampionEnemy::javaClassName() const {
	return kName;
}

bool ChampionEnemy::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChampionEnemy::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ChampionEnemy$Blazing (:125-160).
// ---------------------------------------------------------------------------

class ChampionEnemy::Blazing : public ChampionEnemy {
public:
	Blazing();
	void onAttackProc(Char& enemy) override;
	void detach() override;
	float meleeDamageFactor() override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

ChampionEnemy::Blazing::Blazing() {
	color = 0xFF8800;
	rays = 4;
	immunities_.add(spd::String(kBurning));
}

// Java (:133-138): set the enemy on fire unless it stands in water.
void ChampionEnemy::Blazing::onAttackProc(Char& enemy) {
	levels::Level& level = requireLevel("ChampionEnemy$Blazing::onAttackProc");
	checkCell(enemy.pos, level.length(),
	          "ChampionEnemy$Blazing::onAttackProc");
	if (!level.water[static_cast<size_t>(enemy.pos)]) {
		const spd::Ref<Char> enemyRef =
			requireCharRef(enemy, "ChampionEnemy$Blazing::onAttackProc");
		Buff::affect<Burning>(enemyRef, kBurning)->reignite(enemy);
	}
}

// Java (:140-151): seed Fire around the corpse unless it fell into a pit.
void ChampionEnemy::Blazing::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ChampionEnemy$Blazing::detach: target is null (Java NPE'd at "
			"target.flying, ChampionEnemy.java:142)");
	}
	levels::Level& level = requireLevel("ChampionEnemy$Blazing::detach");
	checkCell(target->pos, level.length(), "ChampionEnemy$Blazing::detach");
	if (target->flying ||
	    !level.pit[static_cast<size_t>(target->pos)]) {
		for (const int32_t offset : PathFinder::NEIGHBOURS9) {
			const int32_t cell = target->pos + offset;
			checkCell(cell, level.length(),
			          "ChampionEnemy$Blazing::detach");
			if (!level.solid[static_cast<size_t>(cell)] &&
			    !level.water[static_cast<size_t>(cell)]) {
				spd::Class* const fire = spd::findClass(kFire);
				if (fire == nullptr) {
					spd::throwJavaException(
						"ClassNotFoundException",
						"ChampionEnemy$Blazing::detach: Fire is not "
						"registered");
				}
				// Java: GameScene.add(Blob.seed(cell, 2, Fire.class));
				const spd::Ref<blobs::Blob> gas =
					blobs::Blob::seed(cell, 2, fire);
				if (gas != nullptr) {
					scenes::GameScene::add(gas);
				}
			}
		}
	}
	Buff::detach();
}

// Java (:153-156).
float ChampionEnemy::Blazing::meleeDamageFactor() {
	return 1.25f;
}

const char* ChampionEnemy::Blazing::javaClassName() const {
	return kBlazingName;
}

bool ChampionEnemy::Blazing::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBlazingName) == 0 ||
	       ChampionEnemy::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChampionEnemy::Blazing::messageClass() const {
	static const messages::MessageClass kChain{kBlazingName,
	                                            ChampionEnemy::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ChampionEnemy$Projecting (:162-191).
// ---------------------------------------------------------------------------

class ChampionEnemy::Projecting : public ChampionEnemy {
public:
	Projecting();
	float meleeDamageFactor() override;
	bool canAttackWithExtraReach(Char& enemy) override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

ChampionEnemy::Projecting::Projecting() {
	color = 0x8800FF;
	rays = 4;
}

// Java (:173-176).
float ChampionEnemy::Projecting::meleeDamageFactor() {
	return 1.25f;
}

// Java (:178-190): reach 4 through passable cells.
bool ChampionEnemy::Projecting::canAttackWithExtraReach(Char& enemy) {
	levels::Level& level =
		requireLevel("ChampionEnemy$Projecting::canAttackWithExtraReach");
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ChampionEnemy$Projecting::canAttackWithExtraReach: target is "
			"null (Java NPE'd at target.pos, ChampionEnemy.java:179)");
	}
	if (level.distance(target->pos, enemy.pos) > 4) {
		return false;
	} else {
		BoolArray passable = passableIgnoringChars(level, target);
		PathFinder::buildDistanceMap(enemy.pos, passable, 4);
		return distanceAt(target->pos) <= 4;
	}
}

const char* ChampionEnemy::Projecting::javaClassName() const {
	return kProjectingName;
}

bool ChampionEnemy::Projecting::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kProjectingName) == 0 ||
	       ChampionEnemy::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChampionEnemy::Projecting::messageClass() const {
	static const messages::MessageClass kChain{
		kProjectingName, ChampionEnemy::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ChampionEnemy$AntiMagic (:193-210).
// ---------------------------------------------------------------------------

class ChampionEnemy::AntiMagic : public ChampionEnemy {
public:
	AntiMagic();
	float damageTakenFactor() override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

ChampionEnemy::AntiMagic::AntiMagic() {
	color = 0x00FF00;
	rays = 5;
	addAllDistinct(immunities_, items::armor::glyphs::AntiMagic::RESISTS);
}

// Java (:201-204).
float ChampionEnemy::AntiMagic::damageTakenFactor() {
	return 0.5f;
}

const char* ChampionEnemy::AntiMagic::javaClassName() const {
	return kAntiMagicName;
}

bool ChampionEnemy::AntiMagic::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kAntiMagicName) == 0 ||
	       ChampionEnemy::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChampionEnemy::AntiMagic::messageClass() const {
	static const messages::MessageClass kChain{kAntiMagicName,
	                                            ChampionEnemy::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ChampionEnemy$Giant (:212-240).
// ---------------------------------------------------------------------------

class ChampionEnemy::Giant : public ChampionEnemy {
public:
	Giant();
	float damageTakenFactor() override;
	bool canAttackWithExtraReach(Char& enemy) override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

ChampionEnemy::Giant::Giant() {
	color = 0x0088FF;
	rays = 5;
}

// Java (:222-225).
float ChampionEnemy::Giant::damageTakenFactor() {
	return 0.25f;
}

// Java (:227-239): reach 2 through passable cells.
bool ChampionEnemy::Giant::canAttackWithExtraReach(Char& enemy) {
	levels::Level& level =
		requireLevel("ChampionEnemy$Giant::canAttackWithExtraReach");
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ChampionEnemy$Giant::canAttackWithExtraReach: target is null "
			"(Java NPE'd at target.pos, ChampionEnemy.java:228)");
	}
	if (level.distance(target->pos, enemy.pos) > 2) {
		return false;
	} else {
		BoolArray passable = passableIgnoringChars(level, target);
		PathFinder::buildDistanceMap(enemy.pos, passable, 2);
		return distanceAt(target->pos) <= 2;
	}
}

const char* ChampionEnemy::Giant::javaClassName() const {
	return kGiantName;
}

bool ChampionEnemy::Giant::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kGiantName) == 0 ||
	       ChampionEnemy::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChampionEnemy::Giant::messageClass() const {
	static const messages::MessageClass kChain{kGiantName,
	                                            ChampionEnemy::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ChampionEnemy$Blessed (:242-253).
// ---------------------------------------------------------------------------

class ChampionEnemy::Blessed : public ChampionEnemy {
public:
	Blessed();
	float evasionAndAccuracyFactor() override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

ChampionEnemy::Blessed::Blessed() {
	color = 0xFFFF00;
	rays = 6;
}

// Java (:251-253).
float ChampionEnemy::Blessed::evasionAndAccuracyFactor() {
	return 4.0f;
}

const char* ChampionEnemy::Blessed::javaClassName() const {
	return kBlessedName;
}

bool ChampionEnemy::Blessed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBlessedName) == 0 ||
	       ChampionEnemy::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChampionEnemy::Blessed::messageClass() const {
	static const messages::MessageClass kChain{kBlessedName,
	                                            ChampionEnemy::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ChampionEnemy$Growing (:255-305).
// ---------------------------------------------------------------------------

class ChampionEnemy::Growing : public ChampionEnemy {
public:
	Growing();
	bool act() override;
	float meleeDamageFactor() override;
	float damageTakenFactor() override;
	float evasionAndAccuracyFactor() override;
	spd::String desc() override;
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float multiplier = 1.19f; (:264)
	float multiplier = 1.19f;
};

ChampionEnemy::Growing::Growing() {
	color = 0xFF2222;  // a little white helps it stick out from background
	rays = 6;
}

// Java (:271-276): grows every turn and spends a bit more time each turn.
bool ChampionEnemy::Growing::act() {
	multiplier += 0.01f;
	// 4/5/6/7/8 turns at 1.2/1.5/1.83/2.17/2.5, etc.
	spend(static_cast<float>(spd::Math::round(3.0f * multiplier)));
	return true;
}

// Java (:278-281) / (:283-286) / (:288-291).
float ChampionEnemy::Growing::meleeDamageFactor() {
	return multiplier;
}

float ChampionEnemy::Growing::damageTakenFactor() {
	return 1.0f / multiplier;
}

float ChampionEnemy::Growing::evasionAndAccuracyFactor() {
	return multiplier;
}

// Java (:293-296).
spd::String ChampionEnemy::Growing::desc() {
	return messages::Messages::get(
		messageClass(), "desc",
		spd::Math::toInt(100.0f * (multiplier - 1.0f)),
		spd::Math::toInt(100.0f * (1.0f - 1.0f / multiplier)));
}

// Java (:298-305).
void ChampionEnemy::Growing::storeInBundle(spd::Bundle& bundle) const {
	ChampionEnemy::storeInBundle(bundle);
	bundle.putFloat("multiplier", multiplier);
}

void ChampionEnemy::Growing::restoreFromBundle(spd::Bundle& bundle) {
	ChampionEnemy::restoreFromBundle(bundle);
	multiplier = bundle.getFloat("multiplier");
}

const char* ChampionEnemy::Growing::javaClassName() const {
	return kGrowingName;
}

bool ChampionEnemy::Growing::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kGrowingName) == 0 ||
	       ChampionEnemy::isInstanceOf(javaClassName);
}

const messages::MessageClass* ChampionEnemy::Growing::messageClass() const {
	static const messages::MessageClass kChain{kGrowingName,
	                                            ChampionEnemy::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy",
	ChampionEnemy);
const bool kBlazingRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Blazing",
	ChampionEnemy::Blazing);
const bool kProjectingRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Projecting",
	ChampionEnemy::Projecting);
const bool kAntiMagicRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$AntiMagic",
	ChampionEnemy::AntiMagic);
const bool kGiantRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Giant",
	ChampionEnemy::Giant);
const bool kBlessedRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Blessed",
	ChampionEnemy::Blessed);
const bool kGrowingRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Growing",
	ChampionEnemy::Growing);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
