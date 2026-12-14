// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Buff (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Buff.java (214 lines)
// including the static factory family (:161-207) over the class-registry
// reflection replacement (Bundle.h).
//
// PORTED IN THIS BATCH:
//   * the DOTbuff interface (:211-213) -- implemented by the damage-over-time
//     buffs (Bleeding, Corrosion, Corruption, Ooze, Poison) so Char's
//     incomingDOT() can sum them. -fno-rtti has no `instanceof` against an
//     interface, so Buff exposes the asDOTbuff() seam: a DOTbuff returns
//     itself, every other buff returns null (the same pattern as asChar()).
//
// NOT PORTED (documented, none has a ported call site):
//   * Java's per-instance `object` int (Charm.java:31, Terror, Dread,
//     SnipersMark, the talent trackers) -- modelled as the buffObject()
//     virtual seam instead of a public field: five classes have it, every
//     other buff must NOT (Java's field is absent there, so the default
//     answers 0).
//
// REPRESENTATION DECISIONS (pinned where they happen):
//   * `target` stays a raw non-owning Char* (Java: a GC reference). The
//     ownership edge runs the other way -- Char::buffs_ pins the buff, the
//     buff borrows its char -- exactly the parent->child-owning direction
//     compat.h pins for the whole port, and the same shape Actor.cpp's
//     current_ uses.
//   * Java names both a field and a method `resistances`/`immunities`
//     (:55/:57, :61/:63); C++ cannot, so the FIELDS get the underscore and
//     the methods keep the Java name (they are what other classes call).
//     Char's own fields keep the Java spelling (Char has no such method).
//     The HashSet<Class> element type becomes ArrayList of dotted Java
//     names: there is no std::hash<spd::String> anywhere in this tree, and
//     the merge helper in Char.cpp reproduces the Set dedup at collection
//     time, so the observable semantics stay Java's.
//   * act() keeps Java's access WIDENING (Actor declares it protected,
//     Buff's override is public, :88) -- legal in C++ too; only Actor's own
//     scheduler code ever calls it, through the protected Actor-typed name.
//   * Java's instance initializer `{ actPriority = BUFF_PRIO; }` (:41-43)
//     becomes the Buff constructor -- every subclass constructor chain runs
//     it, exactly like Java's initializer block.
//   * Java's every-method-is-virtual means the game's buffs override any of
//     these members; the port marks them all virtual so subclass ports
//     dispatch the same way. Only the seams the current callers need are
//     const: isInstanceOf()/buffObject()/messageClass()/resistances()/
//     immunities() and CounterBuff::count(). Everything else keeps Java's
//     non-const shape, because several real overrides call cooldown()
//     (non-const in the frozen Actor.h).
//
// OWNERSHIP: Buff derives enable_shared_from_this; construct with
// spd::makeRef or the registry factory, never on the stack. Char::add takes
// the Ref, and Buff::attachTo/detach hand out selfRef() where Java passed
// `this` into Char's methods -- the shared ownership Java's GC provided.
#pragma once

#include <memory>
#include <type_traits>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {

// com.watabou.noosa.Image -- the icon tint hook takes it by reference and
// does nothing with it (Java :99-101); the sprites package is unported, so
// the declaration is all this port needs.
namespace watabou {
namespace noosa {
class Image;
}  // namespace noosa
}  // namespace watabou

namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

// The static factory templates below carry Java's generic bounds as
// static_asserts; the declarations make the names resolvable.
class FlavourBuff;
class CounterBuff;

class Buff : public Actor, public std::enable_shared_from_this<Buff> {
public:
	// Java: public interface DOTbuff { int totalIncomingDMG(); } (:211-213).
	// Nested exactly like Java's. The virtual destructor is C++'s (Java's
	// interface needs none).
	class DOTbuff {
	public:
		virtual ~DOTbuff() = default;
		virtual int32_t totalIncomingDMG() = 0;
	};

	// -fno-rtti seam for `b instanceof Buff.DOTbuff` (Char::incomingDOT):
	// a DOTbuff returns itself, every other buff null. Implemented next to
	// the concrete DOT buffs.
	virtual DOTbuff* asDOTbuff() { return nullptr; }

	// Java: public Char target (:36). See the header comment for the
	// ownership direction; null until attachTo succeeds.
	Char* target = nullptr;

	// Java: public boolean mnemonicExtended = false (:39) -- whether the
	// mnemonic prayer spell already extended this buff. A SAVE field.
	bool mnemonicExtended = false;

	// Java: public enum buffType {POSITIVE, NEGATIVE, NEUTRAL} (:46) and
	// `public buffType type = buffType.NEUTRAL;` (:47). The enum keeps
	// Java's lowercase class name so `Buff.buffType.NEUTRAL` reads the
	// same; inside the class it is spelled buffType::NEUTRAL.
	enum class buffType { POSITIVE, NEGATIVE, NEUTRAL };
	buffType type = buffType::NEUTRAL;

	// Java: public boolean announced = false (:50) -- whether add()
	// announces the buff's name on the sprite. The announce block is a
	// loud refusal in the headless port (Char.cpp).
	bool announced = false;

	// Java: public boolean revivePersists = false (:53). State only; the
	// revive flows that read it are unported.
	bool revivePersists = false;

	// Java's instance initializer (:41-43).
	Buff();

	// -----------------------------------------------------------------
	// Attach/detach (:67-86).
	// -----------------------------------------------------------------

	// Java: public boolean attachTo(Char) (:67-82). The port takes Char&
	// -- Java's null argument NPE'd at target.isImmune, and the null-Ref
	// guard lives in the static factories that own the target Refs.
	// Java's parameter shares the field's name; C++ spells the assignments
	// this->target.
	virtual bool attachTo(Char& target);

	// Java: public void detach() (:84-86). A null target is Java's NPE
	// (the body dereferences target unconditionally); the port refuses
	// loudly instead of UB.
	virtual void detach();

	// Java: @Override public boolean act() (:88-92) -- diactivate + true,
	// the whole default buff behaviour.
	bool act() override;

	// -----------------------------------------------------------------
	// The icon/UI surface (:94-116). BuffIndicator::NONE is Buff.cpp's
	// only use of the unported indicators package (BuffIndicator.h
	// carries the constant and nothing else).
	// -----------------------------------------------------------------
	virtual int32_t icon();
	virtual void tintIcon(watabou::noosa::Image& icon);
	virtual float iconFadePercent();
	virtual spd::String iconTextDisplay();

	// Java: public void fx(boolean) (:114-116) -- the sprite effect hook.
	// Called with true by attachTo when the char has a sprite (null in
	// the headless port, so never), with false by detach, and with true
	// by Char::updateSpriteState.
	virtual void fx(bool on);

	// -----------------------------------------------------------------
	// The Messages surface (:118-143), on the ported Messages text layer
	// (Messages.h). get(this, key) resolves to
	//   <binary name minus "com.shatteredpixel.shatteredpixeldungeon.">
	//   + "." + key, lower-cased,
	// then walks the superclass chain on a miss, exactly like Java's
	// get(Class, ...).
	//
	// heroMessage(): Java returns null when the heromsg translation is
	// empty (:118-125). C++ has no null String, so the port returns the
	// EMPTY String and the caller tests isEmpty() -- Java's
	// `msg.length() == 0` branch, spelled the same way. NO_TEXT_FOUND
	// stays reserved for a key no class in the chain defines.
	// -----------------------------------------------------------------
	virtual spd::String heroMessage();
	virtual spd::String name();
	virtual spd::String desc();

	// The Java class chain Messages.get walks: this class's binary name,
	// then its superclasses, ending at java.lang.Object (nullptr
	// superclass). Each ported subclass overrides it and links its own
	// name onto the parent's chain -- the -fno-rtti replacement for
	// Java's getClass().getSuperclass() walk.
	virtual const messages::MessageClass* messageClass() const;

	// Java: public float visualcooldown() (:140-143) -- cooldown()+1, for
	// display, because buffs act after the hero.
	virtual float visualcooldown();

	// -----------------------------------------------------------------
	// SEAMS for -fno-rtti dispatch. Java answers class questions with
	// getClass()/instanceof/Class.isInstance; the port answers them with
	// the object's dotted name:
	//
	//   * isInstanceOf(name) models `Class.forName(name).isInstance(b)`:
	//     true iff the object's class is `name` or a subclass. The BASE
	//     body compares Buff's OWN static name (NOT the virtual
	//     javaClassName(), which a subclass overrides), so the subclass
	//     idiom is exactly:
	//
	//       bool Sub::isInstanceOf(const char* n) const {
	//           return std::strcmp(n, kSubName) == 0 ||
	//                  Buff::isInstanceOf(n);
	//       }
	//
	//   * buffObject() models Java's public int `object` field on
	//     Charm/Terror/Dread/SnipersMark and the two talent trackers:
	//     the id of the char the effect points at. Default 0 -- most
	//     buffs never had the field.
	// -----------------------------------------------------------------
	virtual bool isInstanceOf(const char* javaClassName) const;
	virtual int32_t buffObject() const;

	// Java: public HashSet<Class> resistances()/immunities()
	// (:57-59/:63-65) -- fresh copies every call, like Java's. Virtual like
	// every Java method: MagicImmune and Paralysis$ParalysisResist override
	// immunities(), and Char::isImmune reaches the override through Buff*.
	// (An earlier revision of this file left them non-virtual; the concrete
	// buffs needed Java's dispatch.)
	virtual spd::ArrayList<spd::String> resistances() const;
	virtual spd::ArrayList<spd::String> immunities() const;

	// -----------------------------------------------------------------
	// Bundlable (:145-159). Java writes MNEMONIC_EXTENDED only when true
	// and restores it only when the key is present -- the port keeps both
	// conditionals; a Buff saved by Java never carries the key unless it
	// was true, so round-trips are bit-compatible.
	// -----------------------------------------------------------------
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	const char* javaClassName() const override;

	// -----------------------------------------------------------------
	// Statics (:161-207). Java's Class<T> parameter becomes the dotted
	// Java name the registry is keyed by; Reflection.newInstance becomes
	// the registry lookup with a loud refusal for an unknown name; the
	// generic bounds become static_asserts, so a mismatched T fails the
	// BUILD the way it failed javac. The target comes as a Ref<Char>
	// because Char is Ref-owned; an empty Ref is Java's null target and
	// refuses loudly at the same place Java's NPE fired.
	//
	// Every overload takes the buff's own Java class name -- the
	// discipline Java's generics enforced is now the caller's: pass
	// T's own name, exactly once, spelled like javaClassName() spells it.
	// -----------------------------------------------------------------

	// Java: append(Char, Class<T>) (:161-166) -- fresh instance, attach,
	// return the buff EVEN IF attachTo failed (Java ignores the bool).
	template <class T>
	static spd::Ref<T> append(const spd::Ref<Char>& target,
	                          const char* buffClass) {
		static_assert(std::is_base_of<Buff, T>::value,
		              "Buff::append: T must extend Buff (Java: <T extends "
		              "Buff>, Buff.java:162)");
		if (!target) {
			spd::throwJavaException(
				"NullPointerException",
				"Buff::append with a null target (Java NPE'd at "
				"target.isImmune, Buff.java:69)");
		}
		const spd::Ref<T> buff = newInstanceChecked<T>(buffClass);
		buff->attachTo(*target);
		return buff;
	}

	// Java: append(Char, Class<T>, float) (:168-172) -- spend with the
	// resistance factor. Called even when attachTo failed, exactly like
	// Java (the unattached instance is simply dropped later).
	template <class T>
	static spd::Ref<T> append(const spd::Ref<Char>& target,
	                          const char* buffClass, float duration) {
		static_assert(std::is_base_of<FlavourBuff, T>::value,
		              "Buff::append(duration): T must extend FlavourBuff "
		              "(Java: <T extends FlavourBuff>, Buff.java:168)");
		const spd::Ref<T> buff = append<T>(target, buffClass);
		buff->spend(duration * target->resist(*buff));
		return buff;
	}

	// Java: affect(Char, Class<T>) (:174-182) -- reuse the exact-class
	// buff if present, else append. Java's (T) cast on the return of
	// buff() is unchecked; the port's static_pointer_cast is the same
	// blind cast -- safe exactly when buffClass is T's own name, the
	// discipline the Java generics assumed.
	template <class T>
	static spd::Ref<T> affect(const spd::Ref<Char>& target,
	                          const char* buffClass) {
		static_assert(std::is_base_of<Buff, T>::value,
		              "Buff::affect: T must extend Buff (Java: <T extends "
		              "Buff>, Buff.java:175)");
		if (!target) {
			spd::throwJavaException(
				"NullPointerException",
				"Buff::affect with a null target (Java NPE'd at "
				"target.buff, Buff.java:176)");
		}
		const spd::Ref<T> buff =
			std::static_pointer_cast<T>(target->buff(buffClass));
		if (buff != nullptr) {
			return buff;
		}
		return append<T>(target, buffClass);
	}

	// Java: affect(Char, Class<T>, float) (:184-188).
	template <class T>
	static spd::Ref<T> affect(const spd::Ref<Char>& target,
	                          const char* buffClass, float duration) {
		static_assert(std::is_base_of<FlavourBuff, T>::value,
		              "Buff::affect(duration): T must extend FlavourBuff "
		              "(Java: <T extends FlavourBuff>, Buff.java:184)");
		const spd::Ref<T> buff = affect<T>(target, buffClass);
		buff->spend(duration * target->resist(*buff));
		return buff;
	}

	// Java: prolong(Char, Class<T>, float) (:190-195) -- postpone instead
	// of spend, so an already-active buff's remaining time extends to
	// now+duration, never resets.
	template <class T>
	static spd::Ref<T> prolong(const spd::Ref<Char>& target,
	                            const char* buffClass, float duration) {
		static_assert(std::is_base_of<FlavourBuff, T>::value,
		              "Buff::prolong: T must extend FlavourBuff (Java: "
		              "<T extends FlavourBuff>, Buff.java:191)");
		const spd::Ref<T> buff = affect<T>(target, buffClass);
		buff->postpone(duration * target->resist(*buff));
		return buff;
	}

	// Java: count(Char, Class<T>, float) (:197-201) -- the parameter
	// keeps Java's name; inside this static the name cannot collide with
	// a call (nothing calls count() here).
	template <class T>
	static spd::Ref<T> count(const spd::Ref<Char>& target,
	                         const char* buffClass, float count) {
		static_assert(std::is_base_of<CounterBuff, T>::value,
		              "Buff::count: T must extend CounterBuff (Java: <T "
		              "extends CounterBuff>, Buff.java:197)");
		const spd::Ref<T> buff = affect<T>(target, buffClass);
		buff->countUp(count);
		return buff;
	}

	// Java: detach(Char, Class<? extends Buff>) (:203-207) -- detach
	// every assignable buff. buffs(name) returned a copy, so mutation
	// during the walk is safe, like Java's.
	static void detach(const spd::Ref<Char>& target, const char* buffClass);

protected:
	// Java: protected HashSet<Class> resistances (:55) / immunities
	// (:61). Renamed with the trailing underscore: Java also names a
	// METHOD resistances()/immunities() and C++ cannot have both
	// spellings on one class. Fill through Char.cpp's addAllDistinct
	// only (it reproduces the HashSet dedup).
	spd::ArrayList<spd::String> resistances_;
	spd::ArrayList<spd::String> immunities_;

	// Java: protected String dispTurns(float) (:136-138) -- the common
	// "%d turns remain" description helper, on the Messages seam's
	// decimalFormat.
	virtual spd::String dispTurns(float input);

private:
	// The Ref-the-Java-flows-need helper: Java passed `this` into
	// Char::add/remove; the port passes the shared reference the
	// ownership contract guarantees exists. An unmanaged (stack/static)
	// Buff has none, and the guard refuses loudly rather than fabricate
	// a dangling one.
	spd::Ref<Buff> selfRef();

	// Reflection.newInstance (:163) with the port's registry and the
	// Java generic bound checked. Unknown name: Java's newInstance
	// reported and returned null, and the next line NPE'd; the port
	// makes the single loud refusal carry both pieces of information.
	// The Bundlable* -> T* cast is Java's blind (T) on a freshly
	// constructed instance -- the registry built it from the same name
	// the caller asserts is T's.
	template <class T>
	static spd::Ref<T> newInstanceChecked(const char* javaName) {
		static_assert(std::is_base_of<Buff, T>::value,
		              "Buff::newInstanceChecked: T must extend Buff");
		spd::Bundlable* const raw = spd::newInstance(javaName);
		if (raw == nullptr) {
			spd::throwJavaException(
				"ClassNotFoundException",
				"Buff factory: no C++ class is registered under the Java "
				"name \"%s\". The registry is generated from the Java "
				"tree, so the name is misspelled here, or the class's "
				"C++ port does not exist yet.", javaName);
		}
		return spd::Ref<T>(static_cast<T*>(raw));
	}
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
