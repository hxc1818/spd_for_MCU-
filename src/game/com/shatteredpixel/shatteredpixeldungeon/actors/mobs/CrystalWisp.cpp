// SPD-MCU -- port of ...actors.mobs.CrystalWisp. See CrystalWisp.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalWisp.h"

#include <cstddef>
#include <cstring>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalWisp";

// Java: public static final String SPRITE = "sprite"; (:150)
const char* const SPRITE = "sprite";

// -fno-rtti: the exact JVM name of the nested marker class stands in for
// `new LightBeam()`'s class literal.
const char* const kLightBeam =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalWisp$LightBeam";

// The three sprite variants the constructor can select (CrystalWisp.java:
// 55-65). Only visual selectors; the sprite package is unported.
const char* const kSpriteBase =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalWispSprite";
const char* const kSpriteBlue =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalWispSprite$Blue";
const char* const kSpriteGreen =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalWispSprite$Green";
const char* const kSpriteRed =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalWispSprite$Red";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalWisp",
	CrystalWisp);

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: bundle.put(SPRITE, spriteClass) writes Class.toString(), "class X".
// The registry does not know sprite classes (they are not Bundlable), so the
// port keeps Java's exact JSON spelling with a plain string instead.
void putClassObject(spd::Bundle& bundle, const char* key, const char* name) {
	if (name == nullptr) return;  // Java's Bundle.put(key, null) removes it
	bundle.putString(key, std::string("class ") + name);
}

// Java: bundle.getClass(SPRITE) strips "class " and resolves through
// Reflection. Sprites are unported and unregistered, so the port resolves the
// saved name against the finite set the constructor can produce; anything else
// is ignored (a sprite class only selects a visual).
const char* knownWispSprite(const std::string& saved) {
	static const char* const kSprites[] = {kSpriteBase, kSpriteBlue,
	                                      kSpriteGreen, kSpriteRed};
	for (const char* const s : kSprites) {
		if (saved == s) return s;
	}
	return nullptr;
}

}  // namespace

// Java's instance initializer (:39-51) and the constructor's variant switch
// (:53-66).
CrystalWisp::CrystalWisp() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalWispSprite";

	HP = HT = 30;
	defenseSkill_ = 16;

	EXP = 7;
	maxLvl = -2;

	flying = true;

	properties_.add(Char::Property::INORGANIC);

	switch (Random::Int(3)) {
	case 0:
	default:
		spriteClass = kSpriteBlue;
		break;
	case 1:
		spriteClass = kSpriteGreen;
		break;
	case 2:
		spriteClass = kSpriteRed;
		break;
	}
}

const char* CrystalWisp::javaClassName() const {
	return kName;
}

// Java: @Override public boolean[] modifyPassable(boolean[] passable)
// (:68-74)
spd::game::com::watabou::utils::BoolArray& CrystalWisp::modifyPassable(
	spd::game::com::watabou::utils::BoolArray& passable) {
	levels::Level& level = levelOrThrow("CrystalWisp::modifyPassable()");
	for (int32_t i = 0; i < level.length(); i++) {
		const std::size_t cell = static_cast<std::size_t>(i);
		if (cell >= passable.size() || cell >= level.map.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"CrystalWisp::modifyPassable(): cell %d outside the arrays "
				"(CrystalWisp.java:70-71)", i);
		}
		passable[cell] = (passable[cell] != 0 ||
		                  level.map[cell] == levels::Terrain::MINE_CRYSTAL)
		                     ? 1
		                     : 0;
	}
	return passable;
}

// Java: return Random.NormalIntRange( 5, 10 ); (:78)
int32_t CrystalWisp::damageRoll() {
	return Random::NormalIntRange(5, 10);
}

// Java: return 18; (:83)
int32_t CrystalWisp::attackSkill(Char* target) {
	(void)target;
	return 18;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 5); (:88)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right. Mob does not override
// drRoll(), so super.drRoll() is Char's.
int32_t CrystalWisp::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 5);
}

// Java: @Override protected boolean canAttack( Char enemy ) (:91-95)
bool CrystalWisp::canAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CrystalWisp::canAttack(): enemy is null (Java NPEs at "
			"enemy.pos, CrystalWisp.java:93)");
	}
	if (Mob::canAttack(enemy)) return true;

	const mechanics::Ballistica bolt(pos, enemy->pos,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	if (!bolt.collisionPos.has_value()) {
		// Java compares a null Integer to an int, which unboxes to an NPE.
		spd::throwJavaException(
			"NullPointerException",
			"CrystalWisp::canAttack(): Ballistica.collisionPos is null "
			"(CrystalWisp.java:94)");
	}
	return *bolt.collisionPos == enemy->pos;
}

// Java: protected boolean doAttack(Char enemy) (:97-114)
bool CrystalWisp::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CrystalWisp::doAttack(): enemy is null (Java NPEs at "
			"enemy.pos, CrystalWisp.java:99)");
	}

	levels::Level& level = levelOrThrow("CrystalWisp::doAttack()");
	const mechanics::Ballistica bolt(pos, enemy->pos,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	const bool collidesOnEnemy =
		bolt.collisionPos.has_value() && *bolt.collisionPos == enemy->pos;

	if (level.adjacent(pos, enemy->pos) || !collidesOnEnemy) {
		return Mob::doAttack(enemy);
	}

	// Java: if (sprite != null && (sprite.visible || enemy.sprite.visible))
	//         { sprite.zap(enemy.pos); return false; }
	// The field is read through Char because Mob::sprite() hides it.
	sprites::CharSprite* const selfSprite = static_cast<Char&>(*this).sprite;
	if (selfSprite != nullptr) {
		bool visible = selfSprite->visible;
		if (!visible) {
			if (enemy->sprite == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"CrystalWisp::doAttack(): enemy.sprite is null (Java NPEs "
					"at enemy.sprite.visible, CrystalWisp.java:106)");
			}
			visible = enemy->sprite->visible;
		}
		if (visible) {
			selfSprite->zap(enemy->pos);
			return false;
		}
	}
	// The else branch: zap() and return true.
	zap();
	return true;
}

// Java: @Override public void die(Object cause) (:116-120)
void CrystalWisp::die() {
	flying = false;
	Mob::die();
}

// Java: private void zap() (:125-143)
void CrystalWisp::zap() {
	spend(1.0f);

	buffs::Invisibility::dispel(*this);

	Char* const foe = enemy;
	if (foe == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CrystalWisp::zap(): enemy is null (Java NPEs in Char.hit, "
			"CrystalWisp.java:130)");
	}

	if (Char::hit(this, foe, true)) {
		const int32_t dmg = Random::NormalIntRange(5, 10);
		foe->damage(dmg, Char::DamageSource(kLightBeam));

		if (!foe->isAlive() && foe == Dungeon::heroChar()) {
			// Java: Badges.validateDeathFromEnemyMagic();
			//       Dungeon.fail( this ); GLog.n( ... ); (:135-139)
			Badges::validateDeathFromEnemyMagic();
			Dungeon::fail(spd::findClass(javaClassName()));
			utils::GLog::n(messages::Messages::get(messageClass(),
			                                    "beam_kill"));
		}
	} else {
		// Java: enemy.sprite.showStatus( CharSprite.NEUTRAL,
		//                                enemy.defenseVerb() );
		if (foe->sprite != nullptr) {
			foe->sprite->showStatus(sprites::CharSprite::NEUTRAL,
			                        foe->defenseVerb());
		}
	}
}

// Java: public void onZapComplete() (:145-148)
void CrystalWisp::onZapComplete() {
	zap();
	next();
}

// Java: @Override public void storeInBundle(Bundle bundle) (:152-156)
void CrystalWisp::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	putClassObject(bundle, SPRITE, spriteClass);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:158-162)
void CrystalWisp::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	std::string saved = bundle.getString(SPRITE);
	const std::string prefix = "class ";
	if (saved.compare(0, prefix.size(), prefix) == 0) {
		saved.erase(0, prefix.size());
	}
	if (const char* const known = knownWispSprite(saved)) {
		spriteClass = known;
	}
	// Unknown sprite names are ignored: the sprite package is unported and a
	// sprite class only selects a visual (see the header note).
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
