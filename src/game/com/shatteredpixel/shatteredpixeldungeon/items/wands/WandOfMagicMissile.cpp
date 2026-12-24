// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfMagicMissile (SPN v4.0.3), implementation. WandOfMagicMissile.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";
const char* const kMagicChargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfMagicMissile$MagicCharge";
const char* const kChargerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";

// Java (:151): private static final String LEVEL = "level";
const char* const kLevel = "level";

// The Wand.Charger loop hands `this` (a Hero) to Buff.prolong, which takes a
// Ref<Char> in the port; an unmanaged Char has none (Wand.cpp's refOf rule).
spd::Ref<actors::Char> refOf(actors::Char& c) {
	if (c.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfMagicMissile: an unmanaged Char (%s) cannot be passed "
			"where Java passed `this`; construct it with spd::makeRef",
			c.javaClassName());
	}
	return c.shared_from_this();
}

}  // namespace

// Java (:43-45) and Wand's field initializers (:82-84). image is an unported
// asset id; maxCharges/curCharges re-apply Java's virtual initializer (see the
// header's VIRTUAL-IN-INITIALIZER NOTE).
WandOfMagicMissile::WandOfMagicMissile() {
	image_ = sprites::ItemSpriteSheet::WAND_MAGIC_MISSILE;
	maxCharges = initialCharges();
	curCharges = maxCharges;
}

// Java (:47-49).
int WandOfMagicMissile::min(int32_t lvl) {
	return 2 + lvl;
}

// Java (:51-53).
int WandOfMagicMissile::max(int32_t lvl) {
	return 8 + 2 * lvl;
}

// Java (:55-78).
void WandOfMagicMissile::onZap(const mechanics::Ballistica& bolt) {
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfMagicMissile::onZap: Ballistica.collisionPos is null "
			"(Java unboxed it, WandOfMagicMissile.java:58)");
	}
	const int32_t collisionPos = *bolt.collisionPos;

	actors::Char* const ch = actors::Actor::findChar(collisionPos);
	if (ch != nullptr) {
		wandProc(*ch, chargesPerCast());
		ch->damage(damageRoll(),
		           actors::Char::DamageSource(javaClassName()));
		watabou::noosa::Sample::instance().play(
			Assets::Sounds::HIT_MAGIC, 1.0f,
			com::watabou::utils::Random::Float(0.87f, 1.15f));

		if (ch->sprite != nullptr) {
			ch->sprite->burst(0xFFFFFFFF, buffedLvl() / 2 + 2);
		}

		// apply the magic charge buff if we have another wand in inventory of
		// a lower level, or already have the buff
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WandOfMagicMissile::onZap: curUser is null (Java NPE'd at "
				"curUser.buffs, WandOfMagicMissile.java:68)");
		}
		for (const spd::Ref<actors::buffs::Buff>& buff :
		     curUser->buffs(kChargerName)) {
			Wand::Charger* const wandCharger =
				static_cast<Wand::Charger*>(buff.get());
			if (wandCharger->wand().buffedLvl() < buffedLvl() ||
			    curUser->buff(kMagicChargeName) != nullptr) {
				actors::buffs::Buff::prolong<MagicCharge>(
					refOf(*curUser), kMagicChargeName,
					MagicCharge::DURATION)
					->setup(*this);
				break;
			}
		}
	} else {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WandOfMagicMissile::onZap: Dungeon.level is null (Java "
				"NPE'd at Dungeon.level.pressCell, WandOfMagicMissile.java:76)");
		}
		Dungeon::level->pressCell(collisionPos);
	}
}

// Java (:80-89). The MagesStaff parameter is reduced away; Java's body never
// reads it. SpellSprite.show is a no-op without a sprite, and the charge
// sharing runs over the Wand.Charger identity now.
void WandOfMagicMissile::onHit(actors::Char* attacker,
                               actors::Char* defender, int32_t damage) {
	(void)defender;
	(void)damage;
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfMagicMissile::onHit: attacker is null (Java NPE'd at "
			"SpellSprite.show, WandOfMagicMissile.java:82)");
	}
	effects::SpellSprite::show(*attacker, effects::SpellSprite::CHARGE);
	for (const spd::Ref<actors::buffs::Buff>& buff :
	     attacker->buffs(kChargerName)) {
		Wand::Charger* const c = static_cast<Wand::Charger*>(buff.get());
		if (&c->wand() != this) {
			c->gainCharge(0.5f * procChanceMultiplier(*attacker));
		}
	}
}

// Java (:91-93).
int WandOfMagicMissile::initialCharges() {
	return 3;
}

// ---------------------------------------------------------------------------
// MagicCharge (:95-164)
// ---------------------------------------------------------------------------

// Java's instance initializer (:97-100).
WandOfMagicMissile::MagicCharge::MagicCharge() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:107-112). Java calls wand.buffedLvl() twice; so does the port.
void WandOfMagicMissile::MagicCharge::setup(Wand& wand) {
	if (level_ < wand.buffedLvl()) {
		level_ = wand.buffedLvl();
		wandJustApplied_ = &wand;
	}
}

// Java (:114-118). updateQuickslot() is unqualified in Java (the enclosing
// WandOfMagicMissile inherits it from Item); a C++ nested class has no such
// implicit enclosing access, so it is qualified.
void WandOfMagicMissile::MagicCharge::detach() {
	actors::buffs::FlavourBuff::detach();
	items::Item::updateQuickslot();
}

// Java (:120-122).
int WandOfMagicMissile::MagicCharge::level() {
	return level_;
}

// Java (:124-129): read-once -- the wand is cleared so a later MagicCharge
// cannot be dropped by the wand that just applied it.
Wand* WandOfMagicMissile::MagicCharge::wandJustApplied() {
	Wand* const result = wandJustApplied_;
	wandJustApplied_ = nullptr;
	return result;
}

// Java (:131-134).
int32_t WandOfMagicMissile::MagicCharge::icon() {
	return ui::BuffIndicator::UPGRADE;
}

// Java (:136-139): icon.hardlight(0.2f, 0.6f, 1f). Visual::hardlight is
// ported, so this is real.
void WandOfMagicMissile::MagicCharge::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.2f, 0.6f, 1.0f);
}

// Java (:141-144).
float WandOfMagicMissile::MagicCharge::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:146-149).
spd::String WandOfMagicMissile::MagicCharge::desc() {
	return messages::Messages::get(messageClass(), "desc", level(),
	                               dispTurns());
}

// Java (:153-157).
void WandOfMagicMissile::MagicCharge::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(kLevel, level_);
}

// Java (:159-163). wandJustApplied is deliberately not restored (:105).
void WandOfMagicMissile::MagicCharge::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	level_ = bundle.getInt(kLevel);
}

const char* WandOfMagicMissile::MagicCharge::javaClassName() const {
	return kMagicChargeName;
}

bool WandOfMagicMissile::MagicCharge::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kMagicChargeName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
WandOfMagicMissile::MagicCharge::messageClass() const {
	static const messages::MessageClass kChain{
		kMagicChargeName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfMagicMissile::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfMagicMissile::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfMagicMissile::messageClass() const {
	return staticMessageClass();
}

bool WandOfMagicMissile::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py). MagicCharge is a static
// member class with a no-arg constructor, so Java's Bundle can restore it and
// so can the port.
namespace {

const bool kRegisteredWandOfMagicMissile = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile",
	WandOfMagicMissile);

const bool kRegisteredMagicCharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfMagicMissile$MagicCharge",
	WandOfMagicMissile::MagicCharge);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
