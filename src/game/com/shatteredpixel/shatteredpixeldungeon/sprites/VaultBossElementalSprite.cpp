// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.VaultBossElementalSprite.
// See VaultBossElementalSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultBossElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public VaultBossElementalSprite() (:55-61)
VaultBossElementalSprite::VaultBossElementalSprite() {
	// Java instance initializer: it's already huge and floats, so tiny raise.
	perspectiveRaise = 2 / 16.0f;

	// Java: texture( Assets.Sprites.VAULT_BOSS_ELEMENTAL );
	updateAnimations();
}

// Java's switch(form) on a null form is an NPE.
VaultBossElementalSprite::ElementalForm
VaultBossElementalSprite::currentForm() const {
	if (!form.has_value()) {
		spd::throwJavaException(
		    "NullPointerException",
		    "VaultBossElementalSprite: form is null (Java switched on it)");
	}
	return *form;
}

// Java: public void setForm(VaultBossElemental.ElementalForm form) (:63-66)
void VaultBossElementalSprite::setForm(ElementalForm form) {
	this->form = form;
	updateAnimations();
}

// Java: @Override public void linkVisuals(Char ch) (:68-76)
void VaultBossElementalSprite::linkVisuals(Char& ch) {
	CharSprite::linkVisuals(ch);
	// Java: if (ch instanceof VaultBossElemental &&
	//           ((VaultBossElemental) ch).curForm() != null){
	//           form = ((VaultBossElemental) ch).curForm(); }
	// VaultBossElemental is unported, so no Char can be one: the branch is
	// unreachable.
	updateAnimations();
}

// Java: public void updateForm() (:78-83)
void VaultBossElementalSprite::updateForm() {
	// Java: the same unreachable VaultBossElemental branch as linkVisuals().
	updateAnimations();
}

// Java: private void updateAnimations() (:85-128)
void VaultBossElementalSprite::updateAnimations() {
	// pick a random form if we have none
	if (!form.has_value()) {
		form = static_cast<ElementalForm>(watabou::utils::Random::Int(3));
	}

	const int c = 16 * static_cast<int>(*form);

	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::VAULT_BOSS_ELEMENTAL, 31, 30);

	idle_ = headless::animation(10, true, frames, {c + 0, c + 1, c + 2, c + 3});

	run_ = headless::animation(12, true, frames, {c + 0, c + 1, c + 2, c + 3});

	attack_ = headless::animation(12, false, frames, {c + 4, c + 5, c + 6});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(
	    15, false, frames,
	    {c + 7, c + 8, c + 9, c + 10, c + 11, c + 12, c + 13, c + 12});

	operate_ = headless::clone(attack_);

	play(idle_);

	if (particles != nullptr) {
		particles->killAndErase();
		particles = createEmitter();
	}
	if (doorLockVfx.has_value()) {
		(*doorLockVfx)[0]->killAndErase();
		(*doorLockVfx)[1]->killAndErase();
		doorLockVfx = createDoorEmitters();
	}
}

// Java: @Override public void onComplete( Animation anim ) (:130-136)
void VaultBossElementalSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public void zap(int cell) (:138-168)
void VaultBossElementalSprite::zap(int cell) {
	CharSprite::zap(cell, nullptr);

	switch (currentForm()) {
		case ElementalForm::FIRE:
		default:
			// Java: MagicMissile.boltFromChar( parent, MagicMissile.FIRE,
			//     this, cell, callback { ((VaultBossElemental) ch)
			//     .onZapComplete(); } ); Sample.INSTANCE.play(ZAP);
			// The mob cast, bolt and Sample are unported.
			break;
		case ElementalForm::FROST:
			// Java: ((VaultBossElemental) ch).onZapComplete();
			//     Sample.INSTANCE.play(SHATTER);
			// The mob cast and Sample are unported.
			break;
		case ElementalForm::SHOCK:
			// Java: zap( cell, null );
			CharSprite::zap(cell, nullptr);

			// Java: Ballistica b = new Ballistica( ch.pos, cell,
			//     Ballistica.STOP_SOLID ); cell = b.collisionPos;
			//     ((VaultBossElemental)ch).onZapComplete();
			//     parent.add( new Lightning( center(), cell, null ) );
			//     Sample.INSTANCE.play( LIGHTNING );
			// The lightning is a visual and the two state calls need the
			// unported mob.
			break;
	}
}

// Java: private Emitter createEmitter() (:170-186)
watabou::noosa::particles::Emitter*
VaultBossElementalSprite::createEmitter() {
	watabou::noosa::particles::Emitter* const emitter = this->emitter();
	if (emitter == nullptr) {
		return nullptr;
	}
	// centered on the core sprite region
	emitter->pos(this, 8, 8, 16, 16);
	emitter->fillTarget = false;
	switch (currentForm()) {
		case ElementalForm::FIRE:
		default:
			emitter->pour(effects::particles::FlameParticle::FACTORY, 0.03f);
			break;
		case ElementalForm::FROST:
			emitter->pour(effects::MagicMissile::MagicParticle::FACTORY,
			              0.03f);
			break;
		case ElementalForm::SHOCK:
			emitter->pour(effects::particles::SparkParticle::STATIC, 0.03f);
			break;
	}
	return emitter;
}

// Java: private Emitter[] createDoorEmitters() (:188-204)
std::optional<std::array<watabou::noosa::particles::Emitter*, 2>>
VaultBossElementalSprite::createDoorEmitters() {
	// Java: Room room = ((RegularLevel)Dungeon.level).room(ch.pos);
	//       if (room instanceof VaultFinalRoom) { ... }
	//       else return null;
	// VaultFinalRoom is unported, so no room can be one: Java's else branch
	// (null) is the only representable result.
	return std::nullopt;
}

// Java: @Override public void link( Char ch ) (:206-216)
void VaultBossElementalSprite::link(Char& ch) {
	CharSprite::link(ch);

	if (particles == nullptr) {
		particles = createEmitter();
	}
	if (!doorLockVfx.has_value()) {
		doorLockVfx = createDoorEmitters();
	}
}

// Java: @Override public void update() (:218-226)
void VaultBossElementalSprite::update() {
	MobSprite::update();

	if (particles != nullptr) {
		particles->visible = visible;
	}
}

// Java: @Override public void die() (:228-237)
void VaultBossElementalSprite::die() {
	MobSprite::die();
	if (particles != nullptr) {
		particles->on = false;
	}
	if (doorLockVfx.has_value()) {
		(*doorLockVfx)[0]->on = false;
		(*doorLockVfx)[1]->on = false;
	}
}

// Java: @Override public void kill() (:239-249)
void VaultBossElementalSprite::kill() {
	MobSprite::kill();
	if (particles != nullptr) {
		particles->killAndErase();
	}
	if (doorLockVfx.has_value()) {
		(*doorLockVfx)[0]->killAndErase();
		(*doorLockVfx)[1]->killAndErase();
	}
}

// Java: @Override public int blood() (:251-261)
int VaultBossElementalSprite::blood() {
	switch (currentForm()) {
		case ElementalForm::FIRE:
		default:
			return 0xFFFFBB33;
		case ElementalForm::FROST:
			return 0xFF8EE3FF;
		case ElementalForm::SHOCK:
			return 0xFFFFFF85;
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
