// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Buff (SPN v4.0.3), implementation. Buff.h owns the port's scope and its
// representation decisions; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

// Java: private static final String MNEMONIC_EXTENDED (:145). Private in
// Java -- hidden from subclasses -- so file-local here too; CounterBuff's
// COUNT follows the same rule in its own file.
const char* const MNEMONIC_EXTENDED = "mnemonic_extended";

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

}  // namespace

// Java's instance initializer (:41-43): actPriority = BUFF_PRIO -- "low
// priority, towards the end of a turn".
Buff::Buff() {
	actPriority_ = BUFF_PRIO;
}

// ---------------------------------------------------------------------------
// Attach/detach (:67-86).
// ---------------------------------------------------------------------------

// Java (:67-82), the order verbatim: the immunity gate first (a refused
// buff never gets a target), then the set/scheduler insert through
// Char::add, then the fx(true) for a visible char.
bool Buff::attachTo(Char& target) {

	if (target.isImmune(*this)) {
		return false;
	}

	this->target = &target;

	if (target.add(selfRef())) {
		if (target.sprite != nullptr) fx(true);
		return true;
	} else {
		this->target = nullptr;
		return false;
	}
}

// Java (:84-86): target.remove(this) -- which ALWAYS returns true in Java
// (Char.java:1261) -- and only then the sprite check. A null target is
// Java's unconditional dereference NPE; the port makes it a loud refusal.
void Buff::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Buff::detach() with a null target (Java dereferenced "
			"target.remove() unconditionally, Buff.java:85)");
	}
	if (target->remove(selfRef()) && target->sprite != nullptr) {
		fx(false);
	}
}

// Java: @Override public boolean act() (:88-92) -- a plain buff acts once,
// parks itself at Float.MAX_VALUE and lets the turn go on.
bool Buff::act() {
	diactivate();
	return true;
}

// ---------------------------------------------------------------------------
// The icon/UI surface (:94-116). All defaults are Java's: NONE (the
// indicators header carries the constant), no tint, no fade, no desktop
// counter text, no sprite effect.
// ---------------------------------------------------------------------------

int32_t Buff::icon() {
	return ui::BuffIndicator::NONE;
}

void Buff::tintIcon(watabou::noosa::Image& icon) {
	// Java (:99-101): do nothing by default.
}

float Buff::iconFadePercent() {
	return 0.0f;
}

spd::String Buff::iconTextDisplay() {
	return spd::String("");
}

void Buff::fx(bool on) {
	// Java (:114-116): do nothing by default.
}

// ---------------------------------------------------------------------------
// The Messages surface (:118-143), on the ported Messages text layer.
// ---------------------------------------------------------------------------

// Java (:118-125): an empty heromsg translation means "no hero message"
// and Java returns null. The port returns the empty String instead (the
// caller tests isEmpty()); NO_TEXT_FOUND is only what the lookup returns
// when no class in the chain defines the key.
spd::String Buff::heroMessage() {
	return messages::Messages::get(messageClass(), "heromsg");
}

spd::String Buff::name() {
	return messages::Messages::get(messageClass(), "name");
}

spd::String Buff::desc() {
	return messages::Messages::get(messageClass(), "desc");
}

// The Java chain for this class: Buff -> Actor -> java.lang.Object
// (Object's superclass is null, so the chain ends there). Subclasses link
// their own binary name onto the parent's chain -- see FlavourBuff.cpp.
const messages::MessageClass* Buff::messageClass() const {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
	static const messages::MessageClass kBuffClass{kName, &kActorClass};
	return &kBuffClass;
}

// Java: public float visualcooldown() (:140-143) -- cooldown()+1f, float
// arithmetic end to end.
float Buff::visualcooldown() {
	return cooldown() + 1.0f;
}

// ---------------------------------------------------------------------------
// The -fno-rtti seams.
// ---------------------------------------------------------------------------

// The BASE body compares Buff's OWN name -- deliberately NOT the virtual
// javaClassName(), which every subclass overrides -- so the subclass idiom
// (see Buff.h) walks its own chain. An instance answers "yes" for Buff
// itself and for nothing above it; Java's isInstance would also answer
// yes for Actor, but no ported query ever asks a buff "are you an Actor",
// and the registry is keyed by names that all live at or below Buff.
bool Buff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0;
}

// Default for Java's absent `object` field; the five classes that had it
// override this (see Buff.h).
int32_t Buff::buffObject() const {
	return 0;
}

// Java (:57-59/:63-65): a fresh copy every call.
spd::ArrayList<spd::String> Buff::resistances() const {
	return resistances_;
}

spd::ArrayList<spd::String> Buff::immunities() const {
	return immunities_;
}

// ---------------------------------------------------------------------------
// Bundlable (:145-159).
// ---------------------------------------------------------------------------

// Java (:147-151): super first, then the mnemonic flag ONLY when true --
// a Java save with a default Buff carries no "mnemonic_extended" key, and
// the port's saves match byte-for-byte.
void Buff::storeInBundle(spd::Bundle& bundle) const {
	Actor::storeInBundle(bundle);
	if (mnemonicExtended) {
		bundle.putBool(MNEMONIC_EXTENDED, mnemonicExtended);
	}
}

// Java (:153-159): super first, then the flag only when the key exists
// (restoring from a pre-mnemonic save leaves it false).
void Buff::restoreFromBundle(spd::Bundle& bundle) {
	Actor::restoreFromBundle(bundle);
	if (bundle.contains(MNEMONIC_EXTENDED)) {
		mnemonicExtended = bundle.getBoolean(MNEMONIC_EXTENDED);
	}
}

const char* Buff::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// dispTurns (:136-138): the "#.##" display format. The float widens to
// double exactly like Java's argument; any other pattern is a fatal in
// Messages (only "#.##" has a ported call site).
// ---------------------------------------------------------------------------

spd::String Buff::dispTurns(float input) {
	return messages::Messages::decimalFormat("#.##", input);
}

// ---------------------------------------------------------------------------
// Static detach(target, class) (:203-207).
// ---------------------------------------------------------------------------

void Buff::detach(const spd::Ref<Char>& target, const char* buffClass) {
	if (!target) {
		spd::throwJavaException(
			"NullPointerException",
			"Buff::detach(target, class) with a null target (Java NPE'd "
			"at target.buffs(cl), Buff.java:204)");
	}
	for (const spd::Ref<Buff>& b : target->buffs(buffClass)) {
		b->detach();
	}
}

// ---------------------------------------------------------------------------
// Ownership helper.
// ---------------------------------------------------------------------------

// The Ref Java passed as `this`. Unmanaged instance -> loud refusal, the
// same rule Char::selfRefAsActor() applies.
spd::Ref<Buff> Buff::selfRef() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Buff::selfRef() on an unmanaged Buff (%s): construct it with "
			"spd::makeRef or the class registry. Java's GC could always "
			"produce this reference; the port's shared ownership must be "
			"able to.", javaClassName());
	}
	return shared_from_this();
}

// ---------------------------------------------------------------------------
// Registry: the generated table drops its unportedClass() stub for this
// name when this registration exists (tools/gen_class_registry.py), and a
// save referencing "...actors.buffs.Buff" constructs the port's class.
// ---------------------------------------------------------------------------

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff", Buff);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
