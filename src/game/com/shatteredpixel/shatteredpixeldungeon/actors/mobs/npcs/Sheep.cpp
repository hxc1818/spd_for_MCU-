// SPD-MCU -- port of ...actors.mobs.npcs.Sheep (SPN v4.0.3), implementation.
// Sheep.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"

#include <cstddef>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/audio/Sample.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep";

// Java: private static final String LIFESPAN = "lifespan"; (:93). The
// spelling is the save format.
const char* const kLifespan = "lifespan";

// Java: private static final String[] LINE_KEYS = {"Baa!", "Baa?", "Baa.",
// "Baa..."}; (:38). The order is the Random.element draw order.
const char* LINE_KEYS[] = {"Baa!", "Baa?", "Baa.", "Baa..."};

// The Messages class chain Sheep.java walks: Sheep -> NPC -> Mob -> Char ->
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
const messages::MessageClass kSheepClass{kName, &kNpcClass};

// Dungeon.level for Java's direct dereference. Named levelOrThrow, never
// requireLevel: Mob's private requireLevel() would hide a same-named helper.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java's instance initializer (:40-42). NPC's initializer ran first.
Sheep::Sheep() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SheepSprite";
}

// Java: @Override protected boolean act() (:46-56)
bool Sheep::act() {
	levels::Level& level = levelOrThrow("Sheep::act()");
	if (heroFovAt(level, pos, "Sheep::act()")) {
		// Java: Bestiary.setSeen(getClass());
		journal::Bestiary::setSeen(spd::findClass(javaClassName()));
	}

	HP = 0;

	destroy();
	// Java: sprite.die(); -- the sprite is null only in the headless world
	// (Char.h's non-owning back-reference policy); CharSprite::die() is ported.
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->die();
	}
	return true;
}

// Java: public void initialize(float lifespan) (:58-61)
void Sheep::initialize(float lifespan) {
	this->lifespan = lifespan;
	spend(lifespan + spd::game::com::watabou::utils::Random::Float(-2.0f, 2.0f));
}

// Java: @Override public int defenseSkill(Char enemy) (:63-66)
int32_t Sheep::defenseSkill(Char* enemy) {
	(void)enemy;
	return INFINITE_EVASION;
}

// Java: @Override public void damage( int dmg, Object src ) (:68-71) -- the
// empty body: a sheep absorbs any damage without a scratch.
void Sheep::damage(int32_t dmg, const Char::DamageSource& src) {
	(void)dmg;
	(void)src;
}

// Java: @Override public boolean add( Buff buff ) (:73-76)
bool Sheep::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean interact(Char c) (:78-91)
bool Sheep::interact(Char* c) {
	// Java: Bestiary.setSeen(getClass());
	journal::Bestiary::setSeen(spd::findClass(javaClassName()));

	// Java: sprite.showStatus( CharSprite.NEUTRAL, Messages.get(this,
	//         Random.element( LINE_KEYS )) ); (:81). Both the message and the
	// Random draw are real; the sprite is null only headless.
	const spd::String line = messages::Messages::get(
		&kSheepClass,
		spd::game::com::watabou::utils::Random::element(LINE_KEYS, 4));
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->showStatus(
			sprites::CharSprite::NEUTRAL, line);
	}

	// Java: if (c == Dungeon.hero) (:82)
	if (c == Dungeon::hero.get()) {
		if (!Dungeon::hero) {
			// Only a null c with a null hero can get here; Java NPEs at
			// Dungeon.hero.spendAndNext.
			spd::throwJavaException(
				"NullPointerException",
				"Sheep::interact(): Dungeon.hero is null (Sheep.java:83)");
		}
		// Java: Dungeon.hero.spendAndNext(1f); (:83)
		Dungeon::hero->spendAndNext(1.0f);

		// Java: Sample.INSTANCE.play( Assets.Sounds.SHEEP, 1,
		//         Random.Float(0.91f, 1.1f) ); (:84). The pitch draw is kept
		// even when audio is disabled so the RNG sequence matches Java.
		watabou::noosa::Sample::instance().play(
			Assets::Sounds::SHEEP, 1.0f,
			spd::game::com::watabou::utils::Random::Float(0.91f, 1.1f));

		// Java: if (lifespan >= 20) spend(-cooldown()); (:86-88) -- a
		// woolly-bomb sheep can be dispelled by interacting.
		if (lifespan >= 20.0f) {
			spend(-cooldown());
		}
	}
	return true;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:95-99)
void Sheep::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putFloat(kLifespan, lifespan);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:101-105)
void Sheep::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	// Java stores a float but reads it back with getInt() -- org.json's
	// optInt truncates toward zero. Kept verbatim (the C++ Bundle::getInt
	// applies the same truncation to a numeric member).
	lifespan = static_cast<float>(bundle.getInt(kLifespan));
}

const char* Sheep::javaClassName() const {
	return kName;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep", Sheep);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
