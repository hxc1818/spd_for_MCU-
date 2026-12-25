// SPD-MCU -- port of ...actors.mobs.Monk. See Monk.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Monk.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk";

// The JVM binary name of the static nested class: '$', not '.'.
const char* const kFocusName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk$Focus";

// Java: private static String FOCUS_COOLDOWN = "focus_cooldown"; (:129)
const char* const FOCUS_COOLDOWN = "focus_cooldown";

// Java's Messages.get(this, ...) walks getClass()'s superclass chain. The
// port has no class object (-fno-rtti), so the chain is spelled out once:
// Monk -> Mob -> Char -> Actor -> Object, exactly the Java hierarchy.
const messages::MessageClass* monkMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char",
		&kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kMonkClass{kName, &kMobClass};
	return &kMonkClass;
}

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through kName/kFocusName):
// tools/gen_class_registry.py recognises registrations by their string
// literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk", Monk);
// Focus lives in this same TU, so Buff::affect<Focus> below needs no linker
// anchor of its own: Monk.cpp is the TU that defines Focus's out-of-line
// members and its registration.
const bool kFocusRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk$Focus",
	Monk::Focus);

}  // namespace

// Java's instance initializer (:39-52).
Monk::Monk() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.MonkSprite";

	HP = HT = 70;
	defenseSkill_ = 30;

	EXP = 11;
	maxLvl = 21;

	loot = "com.shatteredpixel.shatteredpixeldungeon.items.food.Food";
	lootChance_ = 0.083f;

	properties_.add(Char::Property::UNDEAD);
}

const char* Monk::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 12, 25 ); (:56)
int32_t Monk::damageRoll() {
	return Random::NormalIntRange(12, 25);
}

// Java: return 30; (:61)
int32_t Monk::attackSkill(Char* target) {
	(void)target;
	return 30;
}

// Java: return super.attackDelay()*0.5f; (:66)
float Monk::attackDelay() {
	return Mob::attackDelay() * 0.5f;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 2); (:71)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right.
int32_t Monk::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 2);
}

// Java: @Override public void rollToDropLoot() (:74-79)
//   Imp.Quest.oldProcess( this );
//   super.rollToDropLoot();
//
// Imp is unported (the npcs package has no C++ port), and this build has no
// Imp quest state at all, so oldProcess's guard -- spawned && oldQuest &&
// given && !completed && Dungeon.depth != 20, and the mob an instance of
// Monk/Golem -- can never hold here. The call is therefore a documented
// no-op, exactly like Rat::act's Ratmogrify branch; if the Imp quest is ever
// ported, wire it in before the super call.
void Monk::rollToDropLoot() {
	Mob::rollToDropLoot();
}

// Java: @Override protected boolean act() (:83-90)
//   boolean result = super.act();
//   if (buff(Focus.class) == null && state == HUNTING && focusCooldown <= 0) {
//       Buff.affect( this, Focus.class );
//   }
//   return result;
bool Monk::act() {
	const bool result = Mob::act();
	if (buff(kFocusName) == nullptr && state == HUNTING &&
	    focusCooldown <= 0.0f) {
		// Buff::affect takes a Ref<Char>; an unmanaged instance cannot yield
		// one (shared_from_this would hit bad_weak_ptr and terminate).
		if (weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"Monk::act(): this Monk has no shared owner; construct it "
				"with spd::makeRef or the class registry");
		}
		buffs::Buff::affect<Focus>(shared_from_this(), kFocusName);
	}
	return result;
}

// Java: @Override protected void spend( float time ) (:92-96)
//   focusCooldown -= time;
//   super.spend( time );
//
// C++ SHADOW: see Monk.h. Actor-typed and Mob-typed calls bind Char::spend and
// skip the cooldown tick, where Java's virtual dispatch would run this body.
void Monk::spend(float time) {
	focusCooldown -= time;
	Char::spend(time);
}

// Java: @Override public void move( int step, boolean travelling ) (:98-104)
// moving reduces cooldown by an additional 0.67, giving a total reduction of
// 1.67f (the other 1f is the ordinary turn spend).
void Monk::move(int step, bool travelling) {
	if (travelling) focusCooldown -= 0.67f;
	Mob::move(step, travelling);
}

// Java: @Override public int defenseSkill( Char enemy ) (:106-112)
int32_t Monk::defenseSkill(Char* enemy) {
	if (buff(kFocusName) != nullptr && paralysed == 0 && state != SLEEPING) {
		return INFINITE_EVASION;
	}
	return Mob::defenseSkill(enemy);
}

// Java: @Override public String defenseVerb() (:114-127)
//   Focus f = buff(Focus.class);
//   if (f == null) return super.defenseVerb();
//   else {
//       f.detach();
//       if (sprite != null && sprite.visible) Sample...;
//       focusCooldown = Random.NormalFloat( 6, 7 );
//       return Messages.get(this, "parried");
//   }
spd::String Monk::defenseVerb() {
	const spd::Ref<Focus> f =
		std::static_pointer_cast<Focus>(buff(kFocusName));
	if (f == nullptr) {
		// Java: super.defenseVerb() -- Char's body is Messages.get(this,
		// "def_verb"), and `this` is still the runtime Monk/Senior class.
		// Char's own port uses a static Char chain (documented in Char.cpp),
		// which would answer "dodged" and skip Monk's "blocked"; the dynamic
		// lookup is reproduced here through messageClass() instead.
		return messages::Messages::get(messageClass(), "def_verb");
	}

	f->detach();

	// Java reads Char's `sprite` field; Mob::sprite() hides it, so the field
	// is read through a base-qualified cast (never the method).
	if (static_cast<Char&>(*this).sprite != nullptr &&
	    static_cast<Char&>(*this).sprite->visible) {
		watabou::noosa::Sample::instance().play(
			Assets::Sounds::HIT_PARRY, 1.0f,
			Random::Float(0.96f, 1.05f));
	}

	focusCooldown = Random::NormalFloat(6, 7);
	return messages::Messages::get(messageClass(), "parried");
}

const messages::MessageClass* Monk::messageClass() const {
	return monkMessageClass();
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:131-135)
void Monk::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putFloat(FOCUS_COOLDOWN, focusCooldown);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:137-141)
// Java writes the float with put and reads it back with getInt: org.json's
// optInt narrows a Number to int, so the fraction is truncated. The port
// keeps that exactly (Bundle::getInt follows org.json).
void Monk::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	focusCooldown = static_cast<float>(bundle.getInt(FOCUS_COOLDOWN));
}

// ---------------------------------------------------------------------------
// Monk$Focus (:143-159).
// ---------------------------------------------------------------------------

// Java's instance initializer (:145-148).
Monk::Focus::Focus() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java: return BuffIndicator.MIND_VISION; (:150-153)
int32_t Monk::Focus::icon() {
	return ui::BuffIndicator::MIND_VISION;
}

// Java (:155-158): icon.hardlight(0.25f, 1.5f, 1f). Image is unported;
// refuse loudly like the other buffs.
void Monk::Focus::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.25f, 1.5f, 1.0f);
}

const char* Monk::Focus::javaClassName() const {
	return kFocusName;
}

bool Monk::Focus::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFocusName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Monk::Focus::messageClass() const {
	static const messages::MessageClass kChain{kFocusName,
	                                           Buff::messageClass()};
	return &kChain;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
