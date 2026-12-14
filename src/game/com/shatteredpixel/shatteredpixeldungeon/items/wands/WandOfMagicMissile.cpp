// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfMagicMissile (SPN v4.0.3), implementation. WandOfMagicMissile.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";
const char* const kMagicChargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfMagicMissile$MagicCharge";

// Java (:151): private static final String LEVEL = "level";
const char* const kLevel = "level";

}  // namespace

// Java (:43-45) and Wand's field initializers (:82-84). image is an unported
// asset id; maxCharges/curCharges re-apply Java's virtual initializer (see the
// header's VIRTUAL-IN-INITIALIZER NOTE).
WandOfMagicMissile::WandOfMagicMissile() {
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

// Java (:55-78). LOUD STUB -- see the header.
void WandOfMagicMissile::onZap() {
	unportedMethod("WandOfMagicMissile::onZap",
	               "Ballistica (the bolt's collisionPos is not ported)");
}

// Java (:80-89). LOUD STUB -- see the header.
void WandOfMagicMissile::onHit(actors::Char* attacker, actors::Char* defender,
                               int32_t damage) {
	(void)attacker;
	(void)defender;
	(void)damage;
	unportedMethod("WandOfMagicMissile::onHit",
	               "SpellSprite and Wand::Charger's identity seams "
	               "(Char::buffs cannot find a Charger)");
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
