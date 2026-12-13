// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroAction (SPN v4.0.3), HEADLESS CORE. See HeroAction.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroAction.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

HeroAction::Type HeroAction::type() const {
	return Type::BASE;
}

HeroAction::Move::Move(int32_t dst) {
	this->dst = dst;
}

HeroAction::Type HeroAction::Move::type() const {
	return Type::MOVE;
}

HeroAction::PickUp::PickUp(int32_t dst) {
	this->dst = dst;
}

HeroAction::Type HeroAction::PickUp::type() const {
	return Type::PICKUP;
}

HeroAction::OpenChest::OpenChest(int32_t dst) {
	this->dst = dst;
}

HeroAction::Type HeroAction::OpenChest::type() const {
	return Type::OPEN_CHEST;
}

HeroAction::Buy::Buy(int32_t dst) {
	this->dst = dst;
}

HeroAction::Type HeroAction::Buy::type() const {
	return Type::BUY;
}

HeroAction::Interact::Interact(Char* ch) {
	this->ch = ch;
}

HeroAction::Type HeroAction::Interact::type() const {
	return Type::INTERACT;
}

HeroAction::Unlock::Unlock(int32_t door) {
	this->dst = door;
}

HeroAction::Type HeroAction::Unlock::type() const {
	return Type::UNLOCK;
}

HeroAction::LvlTransition::LvlTransition(int32_t stairs) {
	this->dst = stairs;
}

HeroAction::Type HeroAction::LvlTransition::type() const {
	return Type::LVL_TRANSITION;
}

HeroAction::Mine::Mine(int32_t wall) {
	this->dst = wall;
}

HeroAction::Type HeroAction::Mine::type() const {
	return Type::MINE;
}

HeroAction::Alchemy::Alchemy(int32_t pot) {
	this->dst = pot;
}

HeroAction::Type HeroAction::Alchemy::type() const {
	return Type::ALCHEMY;
}

HeroAction::Attack::Attack(Char* target) {
	this->target = target;
}

HeroAction::Type HeroAction::Attack::type() const {
	return Type::ATTACK;
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
