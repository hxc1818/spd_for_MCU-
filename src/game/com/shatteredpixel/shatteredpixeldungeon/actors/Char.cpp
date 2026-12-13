// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.Char
// (SPN v4.0.3), HEADLESS CORE IMPLEMENTATION.
//
// Char.h owns the port's scope, the representation decisions and the full
// NOT-PORTED list; this file implements exactly the surface declared there,
// with the Java line numbers cited at every behaviour that could drift.
//
// NAMING: Java's add(Buff buff) declares a parameter named `buff` next to a
// method named buff(), which Java allows because fields, methods and locals
// live in different namespaces. C++ has one namespace for locals, so inside
// the member bodies the parameter hides the method and every query call is
// spelled this->buff(...) -- visually noisier, semantically identical, and
// the shadowing checker never sees a call site (it only flags param==
// method-name on Class::method definitions that call the name unqualified).
//
// Save keys and name queries: the exact dotted Java spellings, verbatim.
// The tracker/effect classes they name (Charm, Dread, Terror, SnipersMark,
// the talent trackers, DeathMarkTracker, Slow, Chill, Speed, timeFreeze,
// TimeBubble, Cleanse, SpectatorFreeze, LostInventory) have no C++ port yet
// and CANNOT be instantiated through the registry (their stub factories are
// fatal). A query answering "yes" therefore means a test double or a
// hand-registered subclass is attached, and the bodies below either model
// the interaction through a seam (buffObject(), :1099-1118) or refuse
// loudly (the time-math gates) -- never half-apply an unported behaviour.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"

#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

// ---------------------------------------------------------------------------
// Save keys (:332-337). Java declares TAG_SHLD = "SHLD" alongside these but
// the base Char never writes it (the shield bookkeeping that used it lives
// in the unported combat family), so it is not re-declared here; Hero's port
// can spell its own keys the day it lands.
//
// The dotted effect/tracker names: exactly Java's getClass().getName() with
// the port's dot convention for member classes (Java's binary names use '$';
// the generated registry and javaClassName() agree on dots -- a parent-wide
// property documented in Char.h's header). timeFreeze is a NON-static member
// class in Java (TimekeepersHourglass.java:350), so Java's own Bundle skips
// it in the registry -- but spendConstant() still queries it by name, and
// the port spells it the same way.
// ---------------------------------------------------------------------------

namespace {

const char* const POS = "pos";               // :332
const char* const PREV_POS = "prev_pos";     // :333
const char* const TAG_HP = "HP";             // :334
const char* const TAG_HT = "HT";             // :335
const char* const BUFFS = "buffs";           // :337

const char* const kCleanse =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCleansing.Cleanse";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kLostInventory =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
const char* const kSpectatorFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge.SpectatorFreeze";

const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kSnipersMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SnipersMark";
const char* const kFollowupStrikeTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent."
	"FollowupStrikeTracker";
const char* const kDeadlyFollowupTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent."
	"DeadlyFollowupTracker";
const char* const kDeathMarkTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark.DeathMarkTracker";

const char* const kSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kSpeed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Speed";
const char* const kTimeFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass.timeFreeze";
const char* const kTimeBubble =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle.TimeBubble";

// Java's `new HashSet<>(c)` dedups at merge time; the port's name lists are
// ArrayLists, so the merge reproduces the Set semantics with this helper.
// Every entry added to a resistance/immunity list goes through it.
void addAllDistinct(spd::ArrayList<spd::String>& dst,
                    const spd::ArrayList<spd::String>& src) {
	for (const spd::String& s : src) {
		if (!dst.contains(s)) {
			dst.add(s);
		}
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// The Actor seam.
// ---------------------------------------------------------------------------

// Java: `((Char) x).buffs()` (:280 upcast, :1183-1185 body). The hook's
// element type is Ref<Actor> because Actor.h only forward-declares Char;
// the upcast is the same blind cast Java performs.
std::vector<spd::Ref<Actor>> Char::charBuffs() const {
	std::vector<spd::Ref<Actor>> out;
	out.reserve(buffs_.vec().size());
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		out.push_back(b);
	}
	return out;
}

// ---------------------------------------------------------------------------
// Buff queries (:1183-1218).
// ---------------------------------------------------------------------------

// Java: public synchronized LinkedHashSet<Buff> buffs() (:1183-1185) -- a
// fresh LinkedHashSet copy, so callers iterate a snapshot.
spd::LinkedHashSet<spd::Ref<buffs::Buff>> Char::buffs() const {
	return buffs_;
}

// Java: buffs(Class<T>) (:1187-1197) -- every buff ASSIGNABLE FROM the class
// (c.isInstance(b)). The port's assignability test is the isInstanceOf()
// seam. Java returned a plain HashSet (order unspecified); the compat
// LinkedHashSet's insertion order is the port's pinned deterministic order,
// the same policy java_map.h applies to every translated HashSet.
spd::LinkedHashSet<spd::Ref<buffs::Buff>> Char::buffs(
	const char* buffName) const {
	spd::LinkedHashSet<spd::Ref<buffs::Buff>> filtered;
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		if (b->isInstanceOf(buffName)) {
			filtered.add(b);
		}
	}
	return filtered;
}

// Java: buff(Class<T>) (:1199-1208) -- the buff whose EXACT class is c, or
// null. Exact match: strcmp over the runtime javaClassName(), never
// isInstanceOf -- an attached subclass does not answer for its parent here.
spd::Ref<buffs::Buff> Char::buff(const char* buffName) const {
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		if (std::strcmp(b->javaClassName(), buffName) == 0) {
			return b;
		}
	}
	return spd::Ref<buffs::Buff>();
}

// Java: isCharmedBy(Char) (:1210-1218). The Charm-object read goes through
// the buffObject() seam, which models Java's `public int object` field
// (Charm.java:31). ch.id() lazily allocates, so the argument stays mutable.
bool Char::isCharmedBy(Char& ch) const {
	const int32_t chID = ch.id();
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		if (b->isInstanceOf(kCharm) && b->buffObject() == chID) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Membership (:1220-1281).
// ---------------------------------------------------------------------------

// Java: public synchronized boolean add(Buff) (:1220-1254), the three gates
// in their exact order.
bool Char::add(const spd::Ref<buffs::Buff>& buff) {

	// Gate 1 (:1222-1228): while Cleansed, NEGATIVE buffs are refused
	// unless they are an AllyBuff (abstract -- a name query only) or a
	// LostInventory.
	if (this->buff(kCleanse) != nullptr) {
		if (buff->type == buffs::Buff::buffType::NEGATIVE &&
		    !buff->isInstanceOf(kAllyBuff) &&
		    !buff->isInstanceOf(kLostInventory)) {
			return false;
		}
	}

	// Gate 2 (:1230-1232), verbatim: the freeze only bites when the game
	// is loaded (sprite != null). The port's sprite is only ever
	// null-tested; nothing dereferences it here.
	if (sprite != nullptr && this->buff(kSpectatorFreeze) != nullptr) {
		return false;  // can't add buffs while frozen and game is loaded
	}

	buffs_.add(buff);
	// Java: if (Actor.chars().contains(this)) Actor.add(buff) (:1235) --
	// a buff of an UNSCHEDULED char joins the set but not the scheduler;
	// Actor::add(char) later schedules the whole set via charBuffs().
	if (Actor::chars().contains(selfRefAsActor())) {
		Actor::add(buff);
	}

	// The announce block (:1237-1250): showStatus + Messages.titleCase on
	// the sprite. Unreachable in the headless port (sprite is null until
	// the sprites batch) -- and Java's condition also reads sprite.alive,
	// which has no ported equivalent. A non-null sprite with an announced
	// buff is therefore a loud refusal, not a silent skip: the visual
	// semantics do not exist here yet.
	if (sprite != nullptr && buff->announced) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Char::add(%s): announced buffs need the sprite path "
			"(CharSprite.showStatus + Messages.titleCase, Char.java:"
			"1237-1250), which the headless port does not have. Port "
			"CharSprite/Messages.titleCase first, or clear `announced`.",
			buff->javaClassName());
	}

	return true;
}

// Java: remove(Buff) (:1256-1262) -- always true, in Java's words.
bool Char::remove(const spd::Ref<buffs::Buff>& buff) {
	buffs_.remove(buff);
	Actor::remove(buff);
	return true;
}

// Java: remove(Class<? extends Buff>) (:1264-1268) -- detach every
// assignable buff. buffs(name) already returned a copy, so the iteration is
// a snapshot exactly like Java's.
void Char::remove(const char* buffName) {
	const spd::LinkedHashSet<spd::Ref<buffs::Buff>> matches =
		this->buffs(buffName);
	for (const spd::Ref<buffs::Buff>& b : matches) {
		remove(b);
	}
}

// Java: @Override protected synchronized void onRemove() (:1270-1275) --
// Actor::remove(char) lands here; detach every buff. The snapshot is
// Java's toArray() -- detach() mutates the set, so the live set cannot be
// iterated.
void Char::onRemove() {
	const spd::ArrayList<spd::Ref<buffs::Buff>> snapshot = buffs_.toArray();
	for (const spd::Ref<buffs::Buff>& b : snapshot) {
		b->detach();
	}
}

// Java: updateSpriteState() (:1277-1281) -- LIVE iteration over the set
// (Java's for-each, no copy). A fx() override that adds or removes buffs
// during the walk would have thrown ConcurrentModificationException in
// Java; the port does not check and the default fx() is a no-op, so the
// divergence only exists for future fx overrides, like Java's own CME did.
void Char::updateSpriteState() {
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		b->fx(true);
	}
}

// ---------------------------------------------------------------------------
// Death (:1094-1147).
// ---------------------------------------------------------------------------

// Java: destroy() (:1094-1120). The six tracker clauses (:1098-1119) are
// one loop over the exact same names: Java's clause does
// `ch.buff(X) != null && ch.buff(X).object == id()` and then
// `ch.buff(X).detach()` -- three lookups that cannot disagree (buff() is a
// pure read) -- so the single cached lookup is behaviour-identical.
// The chars() snapshot is Java's toArray(new Char[0]): detach() mutates
// chars_ through Actor::remove, so the live set cannot be iterated.
void Char::destroy() {
	HP = 0;
	Actor::remove(selfRefAsActor());

	const char* const kTrackers[] = {
		kCharm, kDread, kTerror, kSnipersMark,
		kFollowupStrikeTracker, kDeadlyFollowupTracker};

	const int32_t myId = id();
	const spd::ArrayList<spd::Ref<Actor>> charsSnapshot =
		Actor::chars().toArray();
	for (const spd::Ref<Actor>& chRef : charsSnapshot) {
		Char* const ch = chRef->asChar();
		// Every member of chars_ claimed asChar() != null on the way in
		// (Actor::add only joins chars on that branch, Actor.cpp:447).
		SPD_ASSERT(ch != nullptr, "chars() held a non-Char");
		for (const char* const tracker : kTrackers) {
			const spd::Ref<buffs::Buff> b = ch->buff(tracker);
			if (b != nullptr && b->buffObject() == myId) {
				b->detach();
			}
		}
	}
}

// Java: die(Object src) (:1122-1134). The src parameter picked between two
// falling visuals; the visual tail (:1128-1133) is unported (sprite.die,
// MobSprite.fall, Terrain.CHASM), so the parameter is gone -- Char.h
// documents the omission. The DeathMarkTracker block (:1123-1126) cannot be
// ported half-way: detachOnDeath() (DeathMark.java:210-224) mixes the two
// portable lines (super.detach(); target.deathMarked = false;) with sprite
// flashes, sounds and a talent lookup. FATAL ON MATCH -- a tracker attached
// in the headless port means the unported gameplay leaked in, and the
// refusal names what to port.
void Char::die() {
	if (this->buff(kDeathMarkTracker) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Char::die(): DeathMark.DeathMarkTracker is attached; its "
			"detachOnDeath() (DeathMark.java:210-224) needs sprites, "
			"Sample sounds and Talent points, none ported. Port "
			"DeathMark's batch to make die() take this branch.");
	}
	destroy();
}

// Java: isAlive() (:1141-1143) -- HP > 0 || deathMarked, with the flag
// cached so drawing never calls buff() (the perf comment at :1136-1138).
bool Char::isAlive() const {
	return HP > 0 || deathMarked;
}

// Java: isActive() (:1145-1147) -- isAlive(), nothing more.
bool Char::isActive() const {
	return isAlive();
}

// ---------------------------------------------------------------------------
// Time-math shadows (:1149-1181). C++ SHADOWS, NOT VIRTUAL OVERRIDES -- see
// the divergence note on the declarations in Char.h. Both gates are fatal
// on match for the same reason as die(): processTime() belongs to unported
// classes, and half-applying it (spending nothing, or the full time) would
// silently change the scheduler for a buff that cannot legally exist.
// ---------------------------------------------------------------------------

void Char::spendConstant(float time) {
	if (this->buff(kTimeFreeze) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Char::spendConstant(): timeFreeze is attached; its "
			"processTime() (TimekeepersHourglass.java) is not ported. "
			"Port TimekeepersHourglass.timeFreeze first.");
	}

	if (this->buff(kTimeBubble) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Char::spendConstant(): TimeBubble is attached; its "
			"processTime() (Swiftthistle.java) is not ported. Port "
			"Swiftthistle.TimeBubble first.");
	}

	Actor::spendConstant(time);
}

void Char::spend(float time) {
	float timeScale = 1.0f;
	if (this->buff(kSlow) != nullptr) {
		// Java (:1170-1172): a static 0.5, and the else-if is the
		// "slowed and chilled do not stack" comment made executable --
		// Slow suppressing the Chill branch IS the stacking rule.
		timeScale *= 0.5f;
	} else if (this->buff(kChill) != nullptr) {
		// Chill's factor is Chill.speedFactor(), which reads its own
		// level and the target's properties -- unported.
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Char::spend(): Chill is attached (without Slow); "
			"Chill.speedFactor() is not ported. Port Chill first.");
	}
	if (this->buff(kSpeed) != nullptr) {
		timeScale *= 2.0f;
	}

	Actor::spend(time / timeScale);
}

// ---------------------------------------------------------------------------
// Effectiveness (:1352-1394).
// ---------------------------------------------------------------------------

// Java: resist(Class effect) (:1356-1372). NOT CONSULTED (each omitted
// because it has no ported contribution, and each named for the batch that
// restores it):
//   * properties()' resistance tables (:1358-1360) -- Property enumerates
//     dozens of unported classes; resist()/isImmune() here document the
//     omission instead of half-porting it.
//   * RingOfElements.resist(this, effect) (:1371) -- gear; with no ring
//     equipped Java's factor is exactly 1f, so the headless result equals
//     Java's no-gear result. The day RingOfElements is ported, multiply
//     it back in here.
// Every matching distinct entry halves ONCE (Java's HashSet dedup);
// repeated halving of 0.5f is exact in binary floating point, so the
// product is bit-identical whatever order the merge produces.
float Char::resist(const buffs::Buff& effect) const {
	spd::ArrayList<spd::String> resists;
	addAllDistinct(resists, resistances);
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		addAllDistinct(resists, b->resistances());
	}

	float result = 1.0f;
	for (const spd::String& c : resists) {
		// Java: c.isAssignableFrom(effect) -- the effect instance answers.
		if (effect.isInstanceOf(c.c_str())) {
			result *= 0.5f;
		}
	}
	return result;
}

// Java: isImmune(Class effect) (:1376-1394). Same omissions as resist():
// the properties() loop (:1378-1380) and the glyphLevel(Brimstone) Burning
// clause (:1384-1386) -- glyph gear; with no glyph equipped the clause
// contributes nothing, and the headless answer matches Java's no-gear one.
bool Char::isImmune(const buffs::Buff& effect) const {
	spd::ArrayList<spd::String> immunes;
	addAllDistinct(immunes, immunities);
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		addAllDistinct(immunes, b->immunities());
	}

	for (const spd::String& c : immunes) {
		if (effect.isInstanceOf(c.c_str())) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Bundlable (:339-366).
// ---------------------------------------------------------------------------

// Java: storeInBundle (:339-349). Java writes the LinkedHashSet itself,
// which serialises in insertion order; putCollection receives the same
// order here. The Buff* upcast into Bundlable* is Java's own upcast.
void Char::storeInBundle(spd::Bundle& bundle) const {
	Actor::storeInBundle(bundle);

	bundle.putInt(POS, pos);
	bundle.putInt(PREV_POS, previousPos);
	bundle.putInt(TAG_HP, HP);
	bundle.putInt(TAG_HT, HT);

	std::vector<spd::Bundlable*> buffsOut;
	buffsOut.reserve(buffs_.vec().size());
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		buffsOut.push_back(b.get());
	}
	bundle.putCollection(BUFFS, buffsOut);
}

// Java: restoreFromBundle (:351-366). getCollection hands over OWNED raw
// Bundlable* (Java had GC, the port adopts into a Ref immediately), and
// each is adopted BEFORE attachTo so Char::add/Buff::selfRef can take the
// shared reference Java's GC always had. The Buff downcast is Java's blind
// cast `((Buff)b)` (:363) -- a save holding a non-Buff in "buffs" was a
// ClassCastException in Java; the registry only ever builds Bundlables the
// Java tree declared, so the cast is as blind and as safe as Java's.
// attachTo's result is ignored exactly like Java's; a refused buff dies
// with its Ref at the end of the loop iteration.
void Char::restoreFromBundle(spd::Bundle& bundle) {
	Actor::restoreFromBundle(bundle);

	pos = bundle.getInt(POS);
	previousPos = bundle.getInt(PREV_POS);
	HP = bundle.getInt(TAG_HP);
	HT = bundle.getInt(TAG_HT);

	for (spd::Bundlable* b : bundle.getCollection(BUFFS)) {
		if (b != nullptr) {
			const spd::Ref<buffs::Buff> buff(static_cast<buffs::Buff*>(b));
			buff->attachTo(*this);
		}
	}
}

// ---------------------------------------------------------------------------
// Ownership helper.
// ---------------------------------------------------------------------------

// The Ref the Java flows need wherever they passed `this` into
// Actor::add/remove (Java's GC always could). A Char that was never
// constructed through spd::makeRef/the registry has no control block, so
// no Ref can exist and the guard refuses loudly instead of handing out a
// dangling one -- the same rule Buff::selfRef() applies.
spd::Ref<Actor> Char::selfRefAsActor() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Char::selfRefAsActor(): this Char (%s) has no shared owner; "
			"construct it with spd::makeRef or the class registry. Java's "
			"GC could always produce this reference; the port's ownership "
			"contract requires one to exist.",
			javaClassName());
	}
	return shared_from_this();
}

}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
