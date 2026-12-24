// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb
// (SPN v4.0.3), implementation. Bomb.h owns the port's scope, the guards and
// the ownership note; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

namespace {

namespace wutils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kFuseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$Fuse";
const char* const kConjuredName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$ConjuredBomb";
const char* const kDoubleName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$DoubleBomb";

// Java: private static final String FUSE = "fuse"; (:259)
const char* const FUSE = "fuse";

// Java dereferences Dungeon.level directly (Bomb.java:152, :300); the port
// names the missing level instead of reading through a null Ref.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: `ch == Dungeon.hero` (Bomb.java:203).
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

}  // namespace

// ---------------------------------------------------------------------------
// Bomb
// ---------------------------------------------------------------------------

// Java's instance initializer (:68-75).
Bomb::Bomb() {
	image_ = sprites::ItemSpriteSheet::BOMB;
	defaultAction_ = AC_LIGHTTHROW;
	usesTargeting = true;
	stackable = true;
}

// Java: private static boolean lightingFuse = false (:80).
bool Bomb::lightingFuse = false;

// Java (:84-87): super.isSimilar(item) && this.fuse == ((Bomb) item).fuse.
// The cast is Java's and is safe for the same reason: isSimilar compares the
// exact class first, so a true result means `item` is this same class.
bool Bomb::isSimilar(const Item& item) const {
	if (!Item::isSimilar(item)) {
		return false;
	}
	const Bomb& other = static_cast<const Bomb&>(item);
	return fuse == other.fuse;
}

// Java (:89-91).
bool Bomb::explodesDestructively() {
	return true;
}

// Java (:93-95).
int32_t Bomb::explosionRange() {
	return 1;
}

// PORT ADDITION: Bomb.h -- the public forwarder for Java's same-package
// Fuse access to the protected explosionRange().
int32_t Bomb::explosionRangeForFuse() {
	return explosionRange();
}

// Java (:97-102).
spd::ArrayList<spd::String> Bomb::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_LIGHTTHROW));
	return actions;
}

// Java (:104-114). LIGHTTHROW is not an Item action: it arms the fuse and
// lets the ordinary THROW path run. lightingFuse stays armed until the next
// execute(), exactly like Java's static field.
void Bomb::execute(actors::hero::Hero* hero, const spd::String& action) {
	if (action.equals(AC_LIGHTTHROW)) {
		lightingFuse = true;
		Item::execute(hero, spd::String(AC_THROW));
	} else {
		lightingFuse = false;
		Item::execute(hero, action);
	}
}

// Java (:116-118).
spd::Ref<Bomb::Fuse> Bomb::createFuse() {
	return spd::makeRef<Fuse>();
}

// Java (:120-126).
void Bomb::onThrow(int32_t cell) {
	levels::Level& level = requireLevel("Bomb::onThrow");
	// Java: if (!Dungeon.level.pit[cell] && lightingFuse)
	//           Actor.addDelayed(fuse = createFuse().ignite(this), 2);
	if (level.pit[static_cast<size_t>(cell)] == 0 && lightingFuse) {
		spd::Ref<Fuse> f = createFuse();
		f->ignite(*this);
		fuse = f;
		actors::Actor::addDelayed(f, 2);
	}
	Item::onThrow(cell);
}

// Java (:128-136). GLog.w(Messages.get(this, "snuff_fuse")) is text-only and
// GLog is unported; the fuse is still snuffed before the pickup.
bool Bomb::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (fuse != nullptr) {
		spd::Ref<Fuse> f = fuse;
		f->snuff();
		fuse = nullptr;
	}
	return Item::doPickUp(hero, pos);
}

// Java (:138-216).
void Bomb::explode(int32_t cell) {
	// Java: if (fuse != null) { fuse.snuff(); this.fuse = null; }
	if (fuse != nullptr) {
		spd::Ref<Fuse> f = fuse;
		f->snuff();
		fuse = nullptr;
	}

	// Java: Sample.INSTANCE.play(Assets.Sounds.BLAST); -- audio only.

	if (!explodesDestructively()) {
		return;
	}

	levels::Level& level = requireLevel("Bomb::explode");

	std::vector<int32_t> affectedCells;
	std::vector<actors::Char*> affectedChars;

	// Java: if (Dungeon.level.heroFOV[cell])
	//           CellEmitter.center(cell).burst(BlastParticle.FACTORY, 30);
	// -- VFX only.

	// Java: boolean[] explodable = new boolean[Dungeon.level.length()];
	//       BArray.not(Dungeon.level.solid, explodable);
	//       BArray.or(Dungeon.level.flamable, explodable, explodable);
	//       PathFinder.buildDistanceMap(cell, explodable, explosionRange());
	wutils::BoolArray explodable = wutils::BArray::not_(level.solid);
	wutils::BArray::or_(level.flamable, explodable, explodable);
	wutils::PathFinder::buildDistanceMap(cell, explodable, explosionRange());

	// Java: for (int i = 0; i < PathFinder.distance.length; i++)
	//           if (PathFinder.distance[i] != Integer.MAX_VALUE) {
	//               affectedCells.add(i);
	//               Char ch = Actor.findChar(i);
	//               if (ch != null) affectedChars.add(ch); }
	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] != spd::Integer::MAX_VALUE) {
			affectedCells.push_back(i);
			actors::Char* const ch = actors::Actor::findChar(i);
			if (ch != nullptr) {
				affectedChars.push_back(ch);
			}
		}
	}

	bool terrainAffected = false;
	for (const int32_t i : affectedCells) {
		// Java: if (Dungeon.level.heroFOV[i])
		//           CellEmitter.get(i).burst(SmokeParticle.FACTORY, 4);
		// -- VFX only.

		// Java: if (Dungeon.level.flamable[i]) {
		//           Dungeon.level.destroy(i);
		//           GameScene.updateMap(i);
		//           terrainAffected = true; }
		if (level.flamable[static_cast<size_t>(i)] != 0) {
			level.destroy(i);
			scenes::GameScene::updateMap(i);
			terrainAffected = true;
		}

		// Java: Heap heap = Dungeon.level.heaps.get(i);
		//       if (heap != null) heap.explode();
		const spd::Ref<Heap> heap = level.heaps.get(i);
		if (heap != nullptr) {
			heap->explode();
		}
	}

	for (actors::Char* const ch : affectedChars) {
		// Java: if (!ch.isAlive()) continue;
		if (!ch->isAlive()) {
			continue;
		}

		// Java: int dmg = Random.NormalIntRange(4 + Dungeon.scalingDepth(),
		//                                       12 + 3*Dungeon.scalingDepth());
		//       dmg -= ch.drRoll();
		//       if (dmg > 0) ch.damage(dmg, this);
		int32_t dmg = wutils::Random::NormalIntRange(
			4 + Dungeon::scalingDepth(), 12 + 3 * Dungeon::scalingDepth());
		dmg -= ch->drRoll();
		if (dmg > 0) {
			ch->damage(dmg, actors::Char::DamageSource(javaClassName()));
		}

		// Java: if (ch == Dungeon.hero && !ch.isAlive()) {
		//           if (this instanceof ConjuredBomb)
		//               Badges.validateDeathFromFriendlyMagic();
		//           GLog.n(Messages.get(this, "ondeath"));
		//           Dungeon.fail(this); }
		if (isDungeonHero(*ch) && !ch->isAlive()) {
			if (isInstanceOf(kConjuredName)) {
				Badges::validateDeathFromFriendlyMagic();
			}
			utils::GLog::n(
				messages::Messages::get(messageClass(), "ondeath"));
			Dungeon::fail(spd::findClass(javaClassName()));
		}
	}

	// Java: if (terrainAffected) Dungeon.observe();
	if (terrainAffected) {
		Dungeon::observe();
	}
}

// Java (:218-221).
bool Bomb::isUpgradable() {
	return false;
}

// Java (:223-226).
bool Bomb::isIdentified() {
	return true;
}

// Java (:228-236): switch (Random.Int(4)) { case 0: return new DoubleBomb();
//                                         default: return this; }
// The port's Item::random() returns a reference, so the fresh DoubleBomb is
// owned by this Bomb and handed back by reference (see randomResult_).
Item& Bomb::random() {
	if (wutils::Random::Int(4) == 0) {
		randomResult_ = spd::makeRef<DoubleBomb>();
		return *randomResult_;
	}
	return *this;
}

// Java (:243-246).
int Bomb::value() {
	return 15 * quantity();
}

// Java (:248-257).
spd::String Bomb::desc() {
	const int32_t depth = Dungeon::hero == nullptr ? 1 : Dungeon::scalingDepth();
	const spd::String desc =
		messages::Messages::get(messageClass(), "desc", 4 + depth, 12 + 3 * depth);
	if (fuse == nullptr) {
		return desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_fuse");
	}
	return desc + "\n\n" +
	       messages::Messages::get(messageClass(), "desc_burning");
}

// Java (:261-265).
void Bomb::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putBundlable(FUSE, fuse.get());
}

// Java (:267-272): if (bundle.contains(FUSE))
//                     Actor.add(fuse = ((Fuse) bundle.get(FUSE)).ignite(this));
void Bomb::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	if (bundle.contains(FUSE)) {
		spd::Bundlable* const raw = bundle.get(FUSE);
		if (raw == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Bomb::restoreFromBundle: the saved fuse did not restore "
				"(Bomb.java:271)");
		}
		const spd::Ref<Fuse> f(static_cast<Fuse*>(raw));
		f->ignite(*this);
		fuse = f;
		actors::Actor::add(f);
	}
}

const char* Bomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* Bomb::staticMessageClass() {
	static const messages::MessageClass kBombClass{
		kName, Item::staticMessageClass()};
	return &kBombClass;
}

const messages::MessageClass* Bomb::messageClass() const {
	return staticMessageClass();
}

bool Bomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Bomb::Fuse (Java :277-330)
// ---------------------------------------------------------------------------

// Java's instance initializer (:279-281): actPriority = BLOB_PRIO + 1,
// "after hero, before other actors".
Bomb::Fuse::Fuse() {
	actPriority_ = actors::Actor::BLOB_PRIO + 1;
}

// Java (:285-288).
Bomb::Fuse& Bomb::Fuse::ignite(Bomb& bomb) {
	bomb_ = &bomb;
	return *this;
}

// Java (:290-312).
bool Bomb::Fuse::act() {
	// Pin this fuse for the whole act: act() clears Bomb::fuse (and therefore
	// possibly the last owning Ref to *this), exactly like Java's local
	// `acting` reference kept the actor alive.
	const spd::Ref<Fuse> self = shared_from_this();
	(void)self;

	// Java: if (bomb.fuse != this) { snuff(); return true; }
	if (bomb_ == nullptr || bomb_->fuse.get() != this) {
		snuff();
		return true;
	}

	levels::Level& level = requireLevel("Bomb$Fuse::act");

	// Java: for (Heap heap : Dungeon.level.heaps.valueList())
	//           if (heap.items.contains(bomb)) { trigger(heap); return true; }
	// contains() is identity for Items (no equals override), so scan for the
	// same object instead of materializing a Ref from bomb_ (which would
	// require the Bomb to be managed at act time).
	for (const spd::Ref<Heap>& heap : level.heaps.valueList()) {
		if (heap == nullptr) {
			continue;
		}
		bool holdsBomb = false;
		for (const spd::Ref<Item>& item : heap->items) {
			if (item.get() == bomb_) {
				holdsBomb = true;
				break;
			}
		}
		if (holdsBomb) {
			trigger(*heap);
			return true;
		}
	}

	// Java: bomb.fuse = null; snuff(); return true;
	bomb_->fuse = nullptr;
	snuff();
	return true;
}

// Java (:314-319): heap.remove(bomb);
//                  Catalog.countUse(bomb.getClass());
//                  bomb.explode(heap.pos);
//                  snuff();
void Bomb::Fuse::trigger(Heap& heap) {
	// Pin the heap's own reference to the bomb across heap.remove(): after
	// the removal this local Ref is what keeps the Bomb alive for explode(),
	// exactly like Java's Fuse.bomb field did.
	spd::Ref<Item> pinned;
	for (const spd::Ref<Item>& item : heap.items) {
		if (item.get() == bomb_) {
			pinned = item;
			break;
		}
	}
	if (pinned == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Bomb$Fuse::trigger: the heap no longer holds the bomb");
	}
	heap.remove(pinned);
	// Java: Catalog.countUse(bomb.getClass()); -- Catalog is unported; it only
	// records journal/statistics discovery, like Runestone's skipped call.
	bomb_->explode(heap.pos);
	snuff();
}

// Java (:321-325).
bool Bomb::Fuse::freeze() {
	// Pin before clearing Bomb::fuse, which may be the last owning Ref.
	const spd::Ref<Fuse> self = shared_from_this();
	(void)self;
	if (bomb_ == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Bomb$Fuse::freeze: no bomb (Bomb.java:322)");
	}
	bomb_->fuse = nullptr;
	snuff();
	return true;
}

// Java (:327-329): Actor.remove(this).
void Bomb::Fuse::snuff() {
	actors::Actor::remove(shared_from_this());
}

const char* Bomb::Fuse::javaClassName() const {
	return kFuseName;
}

// ---------------------------------------------------------------------------
// Bomb::ConjuredBomb (Java :275)
// ---------------------------------------------------------------------------

const char* Bomb::ConjuredBomb::javaClassName() const {
	return kConjuredName;
}

const messages::MessageClass* Bomb::ConjuredBomb::staticMessageClass() {
	static const messages::MessageClass kConjuredClass{
		kConjuredName, Bomb::staticMessageClass()};
	return &kConjuredClass;
}

const messages::MessageClass* Bomb::ConjuredBomb::messageClass() const {
	return staticMessageClass();
}

bool Bomb::ConjuredBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kConjuredName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Bomb::DoubleBomb (Java :333-352)
// ---------------------------------------------------------------------------

// Java's instance initializer (:335-338): image = ItemSpriteSheet.DBL_BOMB
// (unported asset id); stackable = false.
Bomb::DoubleBomb::DoubleBomb() {
	image_ = sprites::ItemSpriteSheet::DBL_BOMB;
	stackable = false;
}

// Java (:340-351).
bool Bomb::DoubleBomb::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	const spd::Ref<Bomb> bomb = spd::makeRef<Bomb>();
	bomb->quantity(2);
	if (!bomb->doPickUp(hero, pos)) {
		return false;
	}
	// Java: if (SPDSettings.language() == Languages.ENGLISH)
	//           hero.sprite.showStatus(CharSprite.NEUTRAL, "1+1 free!");
	// CharSprite is ported; SPDSettings has no language() and Languages is a
	// stub that can only answer ENGLISH.
	unportedMethod("Bomb$DoubleBomb::doPickUp",
	               "SPDSettings::language and Languages");
}

const char* Bomb::DoubleBomb::javaClassName() const {
	return kDoubleName;
}

const messages::MessageClass* Bomb::DoubleBomb::staticMessageClass() {
	static const messages::MessageClass kDoubleClass{
		kDoubleName, Bomb::staticMessageClass()};
	return &kDoubleClass;
}

const messages::MessageClass* Bomb::DoubleBomb::messageClass() const {
	return staticMessageClass();
}

bool Bomb::DoubleBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDoubleName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Registry
// ---------------------------------------------------------------------------

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). Bomb$Fuse is required for
// the "fuse" save member to restore.
namespace {

const bool kRegisteredBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb", Bomb);
const bool kRegisteredFuse = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$Fuse",
	Bomb::Fuse);
const bool kRegisteredConjured = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$ConjuredBomb",
	Bomb::ConjuredBomb);
const bool kRegisteredDouble = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$DoubleBomb",
	Bomb::DoubleBomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
