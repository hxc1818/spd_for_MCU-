// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.VaultBossElementalSprite.
// See VaultBossElementalSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultBossElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultBossElemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultFinalRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// The dotted JVM name of the boss (VaultBossElemental.cpp kName).
constexpr const char* kVaultBossName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
    "VaultBossElemental";

// -fno-rtti `ch instanceof VaultBossElemental` (exact class: the boss has no
// Char subclasses).
mobs::quest::vault::VaultBossElemental* vaultBossOf(Char* ch) {
	if (ch == nullptr || std::strcmp(ch->javaClassName(), kVaultBossName) != 0) {
		return nullptr;
	}
	return static_cast<mobs::quest::vault::VaultBossElemental*>(ch);
}

// Java's `(VaultBossElemental) ch`: a null char NPEs, a non-boss casts.
mobs::quest::vault::VaultBossElemental* asVaultBoss(Char* ch,
                                                   const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null", where);
	}
	mobs::quest::vault::VaultBossElemental* const boss = vaultBossOf(ch);
	if (boss == nullptr) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not a VaultBossElemental (Java's cast would "
		    "throw)",
		    where, ch->javaClassName());
	}
	return boss;
}

// Java's anonymous Callback in zap(): ((VaultBossElemental)ch).onZapComplete().
class VaultBossZapCallback : public watabou::utils::Callback {
public:
	explicit VaultBossZapCallback(Char* ch) : ch_(ch) {}

	void call() override {
		asVaultBoss(ch_, "VaultBossElementalSprite zap callback")
		    ->onZapComplete();
	}

private:
	Char* ch_;
};

}  // namespace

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
	mobs::quest::vault::VaultBossElemental* const boss = vaultBossOf(&ch);
	const std::optional<
	    mobs::quest::vault::VaultBossElemental::ElementalForm>
	    bossForm = boss != nullptr ? boss->curForm() : std::nullopt;
	if (bossForm.has_value()) {
		// Same declaration order, so the ordinal is the mapping.
		form = static_cast<ElementalForm>(static_cast<int>(*bossForm));
	}
	updateAnimations();
}

// Java: public void updateForm() (:78-83)
void VaultBossElementalSprite::updateForm() {
	// Java: if (ch instanceof VaultBossElemental &&
	//           ((VaultBossElemental) ch).curForm() != null){
	//           form = ((VaultBossElemental) ch).curForm(); }
	mobs::quest::vault::VaultBossElemental* const boss = vaultBossOf(ch);
	const std::optional<
	    mobs::quest::vault::VaultBossElemental::ElementalForm>
	    bossForm = boss != nullptr ? boss->curForm() : std::nullopt;
	if (bossForm.has_value()) {
		form = static_cast<ElementalForm>(static_cast<int>(*bossForm));
	}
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
			//     .onZapComplete(); } );
			if (parent == nullptr) {
				spd::throwJavaException(
				    "NullPointerException",
				    "VaultBossElementalSprite::zap(): parent is null (Java "
				    "NPE'd at MagicMissile.boltFromChar, "
				    "VaultBossElementalSprite.java:139)");
			}
			effects::MagicMissile::boltFromChar(
			    *parent, effects::MagicMissile::FIRE, this, cell,
			    spd::makeRef<VaultBossZapCallback>(ch));
			// Java: Sample.INSTANCE.play( Assets.Sounds.ZAP );
			watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
			break;
		case ElementalForm::FROST:
			// Java: ((VaultBossElemental) ch).onZapComplete();
			asVaultBoss(ch, "VaultBossElementalSprite::zap(frost)")
			    ->onZapComplete();
			// Java: Sample.INSTANCE.play( Assets.Sounds.SHATTER );
			watabou::noosa::Sample::instance().play(Assets::Sounds::SHATTER);
			break;
		case ElementalForm::SHOCK: {
			// Java: zap( cell, null );
			CharSprite::zap(cell, nullptr);

			if (ch == nullptr) {
				spd::throwJavaException(
				    "NullPointerException",
				    "VaultBossElementalSprite::zap(): ch is null (Java "
				    "NPE'd at ch.pos, VaultBossElementalSprite.java:158)");
			}
			// Java: Ballistica b = new Ballistica( ch.pos, cell,
			//     Ballistica.STOP_SOLID ); cell = b.collisionPos;
			const mechanics::Ballistica b(ch->pos, cell,
			                              mechanics::Ballistica::STOP_SOLID);
			if (!b.collisionPos.has_value()) {
				// The Ballistica constructor always sets collisionPos; this
				// mirrors DM200::zap's null check.
				spd::throwJavaException(
				    "NullPointerException",
				    "VaultBossElementalSprite::zap(): "
				    "Ballistica.collisionPos is null");
			}
			cell = *b.collisionPos;

			// Java: ((VaultBossElemental) ch).onZapComplete();
			asVaultBoss(ch, "VaultBossElementalSprite::zap(shock)")
			    ->onZapComplete();

			// Java: parent.add( new Lightning( center(), cell, null ) );
			if (parent != nullptr) {
				parent->add(spd::makeRef<effects::Lightning>(
				    center(), cell, spd::Ref<watabou::utils::Callback>()));
			}
			// Java: Sample.INSTANCE.play( Assets.Sounds.LIGHTNING );
			watabou::noosa::Sample::instance().play(
			    Assets::Sounds::LIGHTNING);
			break;
		}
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
	if (Dungeon::level == nullptr || ch == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "VaultBossElementalSprite::createDoorEmitters(): level/ch is "
		    "null (Java NPE'd at Dungeon.level.room(ch.pos), "
		    "VaultBossElementalSprite.java:190)");
	}
	levels::RegularLevel* const level =
	    Dungeon::level->asRegularLevel();
	if (level == nullptr) {
		spd::throwJavaException(
		    "ClassCastException",
		    "VaultBossElementalSprite::createDoorEmitters(): level is not a "
		    "RegularLevel (Java's cast would throw)");
	}
	const levels::RegularLevel::RoomRef room = level->room(ch->pos);
	// Java: if (room instanceof VaultFinalRoom) { ... } else return null;
	if (room == nullptr ||
	    !room->isInstanceOf(
	        levels::rooms::quest::vault::VaultFinalRoom::JAVA_CLASS_NAME)) {
		return std::nullopt;
	}
	const levels::rooms::quest::vault::VaultFinalRoom* const finalRoom =
	    static_cast<levels::rooms::quest::vault::VaultFinalRoom*>(room.get());
	if (!finalRoom->entryDoor.has_value() ||
	    !finalRoom->lockedDoor.has_value()) {
		spd::throwJavaException(
		    "NullPointerException",
		    "VaultBossElementalSprite::createDoorEmitters(): a door point is "
		    "null (Java NPE'd at pointToCell, "
		    "VaultBossElementalSprite.java:193-194)");
	}

	std::array<watabou::noosa::particles::Emitter*, 2> emitters{};
	emitters[0] = effects::CellEmitter::get(
	    Dungeon::level->pointToCell(*finalRoom->entryDoor));
	emitters[1] = effects::CellEmitter::get(
	    Dungeon::level->pointToCell(*finalRoom->lockedDoor));
	// Java's CellEmitter never returns null (a live GameScene always backs
	// it); without a scene the port has no emitter to manage.
	if (emitters[0] == nullptr || emitters[1] == nullptr) {
		return std::nullopt;
	}
	switch (currentForm()) {
		case ElementalForm::FIRE:
		default:
			if (emitters[0] != nullptr)
				emitters[0]->pour(effects::particles::FlameParticle::FACTORY,
				                  0.1f);
			if (emitters[1] != nullptr)
				emitters[1]->pour(effects::particles::FlameParticle::FACTORY,
				                  0.1f);
			break;
		case ElementalForm::FROST:
			if (emitters[0] != nullptr)
				emitters[0]->pour(
				    effects::MagicMissile::MagicParticle::FACTORY, 0.1f);
			if (emitters[1] != nullptr)
				emitters[1]->pour(
				    effects::MagicMissile::MagicParticle::FACTORY, 0.1f);
			break;
		case ElementalForm::SHOCK:
			if (emitters[0] != nullptr)
				emitters[0]->pour(effects::particles::SparkParticle::STATIC,
				                  0.1f);
			if (emitters[1] != nullptr)
				emitters[1]->pour(effects::particles::SparkParticle::STATIC,
				                  0.1f);
			break;
	}
	return emitters;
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
