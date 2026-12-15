// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Stasis (SPN v4.0.3), implementation. Stasis.h owns the port's scope,
// its representation decisions and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"

#include <cmath>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LifeLink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

namespace wu = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Stasis";
const char* const kStasisBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Stasis$StasisBuff";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLink =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";

// Java: HeroIcon.STASIS (:57). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_STASIS = 66;
// Java: BuffIndicator.MANY_POWER (:136). The UI layer is unported; the id is
// Java's verbatim.
constexpr int32_t BUFF_INDICATOR_MANY_POWER = 83;

Stasis& stasisInstance() {
	static Stasis instance;
	return instance;
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

spd::Ref<Char> charRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly(const char* where) {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, where);
		}
	}
	return nullptr;
}

// Java's `(Mob) ally` cast: without RTTI the port finds the same object in
// Dungeon.level.mobs (the only place a powered ally can be owned) and takes
// that Ref, so identity and ownership are Java's. A char that is not a Mob
// makes the cast fail loudly, exactly like Java's ClassCastException.
spd::Ref<mobs::Mob> mobRefFor(Char& ally, const char* where) {
	levels::Level& level = requireLevel(where);
	for (const spd::Ref<mobs::Mob>& mob : level.mobs) {
		if (mob.get() == &ally) {
			return mob;
		}
	}
	spd::throwJavaException("ClassCastException",
	                        "%s: %s is not a Mob owned by Dungeon.level.mobs",
	                        where, ally.javaClassName());
}

}  // namespace

Stasis& Stasis::INSTANCE = stasisInstance();

// ---------------------------------------------------------------------------
// Stasis$StasisBuff (:128-195).
// ---------------------------------------------------------------------------

// Java's instance initializer (:130-132).
Stasis::StasisBuff::StasisBuff() {
	type = buffType::POSITIVE;
}

// Java (:134-137).
int32_t Stasis::StasisBuff::icon() {
	return BUFF_INDICATOR_MANY_POWER;
}

// Java (:139-143).
float Stasis::StasisBuff::iconFadePercent() {
	Hero& hero = requireHero("Stasis$StasisBuff::iconFadePercent");
	const int32_t duration = 30 + 30 * hero.pointsInTalent(Talent::STASIS);
	return spd::Math::max(
		0.0f, (static_cast<float>(duration) - visualcooldown()) /
		          static_cast<float>(duration));
}

// Java (:145-148).
spd::String Stasis::StasisBuff::desc() {
	if (stasisAlly == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Stasis$StasisBuff::desc: stasisAlly is null (Java NPE'd at "
			"stasisAlly.name())");
	}
	// Java: Messages.titleCase(stasisAlly.name()) -- Char::name() is unported.
	unportedMethod("Stasis$StasisBuff::desc", "Char::name()");
}

// Java (:150-178).
bool Stasis::StasisBuff::act() {
	levels::Level& level = requireLevel("Stasis$StasisBuff::act");
	if (stasisAlly == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Stasis$StasisBuff::act: stasisAlly is null (Java NPE'd at "
			"stasisAlly.flying)");
	}
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Stasis$StasisBuff::act: target is null (Java NPE'd at "
			"target.pos)");
	}

	spd::ArrayList<int32_t> spawnPoints;
	const std::vector<int32_t>& neighbours = wu::PathFinder::NEIGHBOURS8;
	for (size_t i = 0; i < neighbours.size(); i++) {
		const int32_t p = target->pos + neighbours[i];
		if (Actor::findChar(p) == nullptr &&
		    (boolAt(level.passable, p, "Stasis$StasisBuff::act") ||
		     (stasisAlly->flying &&
		      boolAt(level.avoid, p, "Stasis$StasisBuff::act")))) {
			spawnPoints.add(p);
		}
	}
	if (spawnPoints.isEmpty()) {
		spawnPoints.add(
			target->pos +
			neighbours[static_cast<size_t>(wu::Random::Int(8))]);
	}
	// Java: Random.element(spawnPoints) -- one Random.Int(size) draw.
	stasisAlly->pos = spawnPoints.get(wu::Random::Int(spawnPoints.size()));

	// Java: GameScene.add(stasisAlly) (:164). Headless: the mob joins the
	// level's set; with a real scene it is also scheduled and aligned to the
	// next whole turn (GameScene.java:1176-1185).
	level.mobs.add(stasisAlly);
	const float delay = std::ceil(Actor::now()) - Actor::now();
	if (scenes::GameScene::scene != nullptr) {
		// scene.addMobSprite(stasisAlly) -- the sprite layer.
		Actor::addDelayed(stasisAlly, delay);
		stasisAlly->spendToWhole();
	}

	// Java (:166-168): DirectableAlly.clearDefensingPos(). DirectableAlly is
	// unported, so there is no leader state to clear yet.

	// Java (:170-172).
	const spd::Ref<buffs::Buff> link = stasisAlly->buff(kLifeLink);
	if (link != nullptr) {
		buffs::Buff::prolong<buffs::LifeLink>(
			charRef(requireHero("Stasis$StasisBuff::act"), "Stasis$StasisBuff::act"),
			kLifeLink, link->cooldown())
			->object = stasisAlly->id();
	}

	// Java (:174): ScrollOfTeleportation.appear(stasisAlly, stasisAlly.pos).
	items::scrolls::ScrollOfTeleportation::appear(*stasisAlly, stasisAlly->pos);
	// Sample.INSTANCE.play(Assets.Sounds.TELEPORT) -- audio only.

	return buffs::FlavourBuff::act();
}

// Java (:182-194).
void Stasis::StasisBuff::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putBundlable("ally", stasisAlly.get());
}

void Stasis::StasisBuff::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	spd::Bundlable* const raw = bundle.get("ally");
	// Java's blind `(Mob) bundle.get(ALLY)` cast: the save wrote stasisAlly.
	stasisAlly = raw != nullptr
	                 ? spd::Ref<mobs::Mob>(static_cast<mobs::Mob*>(raw))
	                 : nullptr;
}

const char* Stasis::StasisBuff::javaClassName() const {
	return kStasisBuffName;
}

bool Stasis::StasisBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kStasisBuffName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Stasis::StasisBuff::messageClass() const {
	static const messages::MessageClass kChain{
		kStasisBuffName, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:51-197).
// ---------------------------------------------------------------------------

// Java (:55-58).
int32_t Stasis::icon() {
	return HERO_ICON_STASIS;
}

// Java (:60-63).
spd::String Stasis::desc() {
	Hero& hero = requireHero("Stasis::desc");
	return messages::Messages::get(
		       messageClass(), "desc",
		       30 + 30 * hero.pointsInTalent(Talent::STASIS)) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:65-70).
bool Stasis::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::STASIS) &&
	       (poweredAlly("Stasis::canCast(PowerOfMany)") != nullptr ||
	        hero.buff(kStasisBuffName) != nullptr);
}

// Java (:72-78).
float Stasis::chargeUse(Hero& hero) {
	if (hero.buff(kStasisBuffName) != nullptr) {
		return 0.0f;
	}
	return 2.0f;
}

// Java (:80-119).
void Stasis::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	onSpellCast(tome, hero);

	if (hero.buff(kStasisBuffName) != nullptr) {
		// hero.sprite.operate(hero.pos) -- the sprite layer.
		hero.buff(kStasisBuffName)->act();
		return;
	}

	const spd::Ref<Char> ally = poweredAlly("Stasis::onCast(PowerOfMany)");
	if (ally == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Stasis::onCast: no powered ally (Java NPE'd at ally.pos)");
	}
	const spd::Ref<mobs::Mob> allyMob = mobRefFor(*ally, "Stasis::onCast");

	// hero.sprite.zap(ally.pos) and MagicMissile.boltFromChar(...) -- VFX.

	// Java (:96): LinkedHashSet<Buff> buffs = ally.buffs(); -- a snapshot, the
	// ally's set is mutated below.
	const spd::LinkedHashSet<spd::Ref<buffs::Buff>> buffs = ally->buffs();
	Actor::remove(ally);
	// ally.sprite.killAndErase(); ally.sprite = null -- the sprite layer.
	requireLevel("Stasis::onCast").mobs.remove(allyMob);
	for (const spd::Ref<buffs::Buff>& b : buffs) {
		if (b->type == buffs::Buff::buffType::POSITIVE || b->revivePersists) {
			ally->add(b);
		}
	}
	ally->clearTime();

	buffs::Buff::prolong<StasisBuff>(
		charRef(hero, "Stasis::onCast"), kStasisBuffName,
		30.0f + 30.0f * static_cast<float>(
		                  hero.pointsInTalent(Talent::STASIS)))
		->stasisAlly = allyMob;
	// Sample.INSTANCE.play(Assets.Sounds.TELEPORT) -- audio only.

	// Java (:111-113).
	const spd::Ref<buffs::Buff> lifeLink = hero.buff(kLifeLink);
	if (lifeLink != nullptr && lifeLink->buffObject() == ally->id()) {
		lifeLink->detach();
	}

	hero.spendAndNext(Actor::TICK);
	Dungeon::observe();
	// GameScene.updateFog() -- the scene layer.
}

// Java (:121-126).
Char* Stasis::getStasisAlly() {
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kStasisBuffName) != nullptr) {
		return std::static_pointer_cast<StasisBuff>(
		           Dungeon::hero->buff(kStasisBuffName))
		    ->stasisAlly.get();
	}
	return nullptr;
}

const messages::MessageClass* Stasis::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredStasisBuff = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Stasis$StasisBuff",
	Stasis::StasisBuff);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
