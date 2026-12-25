// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.AttackIndicator.
// See AttackIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"

#include <algorithm>
#include <cstddef>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndKeyBindings.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

AttackIndicator* AttackIndicator::instance = nullptr;

// Java: public AttackIndicator() (:54-65)
AttackIndicator::AttackIndicator() : Tag(DangerIndicator::COLOR) {
	instance = this;
	lastTarget = nullptr;

	setSize(SIZE, SIZE);
	enable(false);
}

AttackIndicator::~AttackIndicator() {
	if (instance == this) instance = nullptr;
	lastTarget = nullptr;
	sprite = nullptr;
	candidates.clear();
}

void AttackIndicator::destroy() {
	Tag::destroy();
	if (instance == this) instance = nullptr;
	lastTarget = nullptr;
	sprite = nullptr;
	candidates.clear();
}

spd::Ref<AttackIndicator> AttackIndicator::create() {
	auto indicator = spd::makeRef<AttackIndicator>();
	indicator->init();
	return indicator;
}

// Java: @Override public GameAction keyAction() (:67-70)
watabou::input::GameAction AttackIndicator::keyAction() {
	return SPDAction::TAG_ATTACK();
}

// Java: @Override protected void createChildren() (:72-75)
void AttackIndicator::createChildren() {
	Tag::createChildren();
	tagVisible(false);
}

// Java: @Override protected synchronized void layout() (:77-87)
void AttackIndicator::layout() {
	Tag::layout();

	if (sprite != nullptr) {
		if (!flipped) {
			sprite->x = x_ + (SIZE - sprite->widthScaled()) / 2.0f + 1;
		} else {
			sprite->x = x_ + width_ - (SIZE + sprite->widthScaled()) / 2.0f - 1;
		}
		sprite->y = y_ + (height_ - sprite->heightScaled()) / 2.0f;
		scenes::PixelScene::align(sprite);
	}
}

// Java: @Override public synchronized void update() (:89-112)
void AttackIndicator::update() {
	Tag::update();

	if (!bg || !bg->visible) {
		if (sprite != nullptr) sprite->visible = false;
		enable(false);
		if (delay > 0.0f) delay -= watabou::noosa::Game::elapsed;
		if (delay <= 0.0f) active = false;
	} else {
		delay = 0.75f;
		active = true;
		if (bg->width > 0 && sprite != nullptr) sprite->visible = true;

		if (Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
			enable(Dungeon::hero->ready_);
		} else {
			tagVisible(false);
			enable(false);
		}
	}
}

// Java: private synchronized void checkEnemies() (:114-143)
void AttackIndicator::checkEnemies() {
	candidates.clear();

	if (Dungeon::hero == nullptr) {
		// Java would NPE; outside a run there is nothing to preview.
		lastTarget = nullptr;
		tagVisible(false);
		enable(false);
		return;
	}

	int v = Dungeon::hero->visibleEnemies();
	for (int i = 0; i < v; i++) {
		spd::Ref<actors::mobs::Mob> mob = Dungeon::hero->visibleEnemy(i);
		if (mob && Dungeon::hero->canAttack(mob.get())) {
			candidates.push_back(mob.get());
		}
	}

	if (lastTarget == nullptr ||
	    std::find(candidates.begin(), candidates.end(), lastTarget) ==
	        candidates.end()) {
		if (candidates.empty()) {
			lastTarget = nullptr;
		} else {
			active = true;
			lastTarget = candidates[static_cast<std::size_t>(
			    watabou::utils::Random::Int(
			        static_cast<int32_t>(candidates.size())))];
			updateImage();
			flash();
		}
	} else {
		active = true;
		if (!bg || !bg->visible) flash();
	}

	tagVisible(lastTarget != nullptr);
	enable(bg != nullptr && bg->visible);
}

// Java: private synchronized void updateImage() (:145-166)
void AttackIndicator::updateImage() {
	if (sprite != nullptr) {
		sprite->killAndErase();
		sprite = nullptr;
	}

	if (lastTarget == nullptr) {
		layout();
		return;
	}

	// Java: sprite = Reflection.newInstance( lastTarget.spriteClass ). The
	// port's registry-backed factory is Mob::newSprite(); it returns null when
	// the mob's dotted spriteClass has no C++ sprite (exactly the classes
	// Reflection could not have instantiated either). The returned Ref is
	// owned by this tag's member list after add(), so the raw `sprite` field
	// stays valid until killAndErase().
	spd::Ref<actors::sprites::CharSprite> created = lastTarget->newSprite();
	if (created == nullptr) {
		active = true;
		layout();
		return;
	}

	sprite = created.get();
	active = true;
	sprite->linkVisuals(*lastTarget);
	sprite->idle();
	sprite->paused = true;
	sprite->visible = bg != nullptr && bg->visible;

	// Java: if (sprite.width() > 20 || sprite.height() > 20) scale to 20px.
	if (sprite->width > 20 || sprite->height > 20) {
		const float maxDim = std::max(sprite->width, sprite->height);
		sprite->scale.set(
		    sprite->scale.x * scenes::PixelScene::align(20.0f / maxDim));
	}

	add(created);

	layout();
}

// Java: private synchronized void enable( boolean value ) (:169-174)
void AttackIndicator::enable(bool value) {
	enabled = value;
	if (sprite != nullptr) {
		sprite->alpha(value ? ENABLED : DISABLED);
	}
}

// Java: private synchronized void visible( boolean value ) (:176-178)
// Renamed tagVisible(), see the header.
void AttackIndicator::tagVisible(bool value) {
	if (bg) bg->visible = value;
}

// Java: @Override protected void onPointerDown() (:180-183)
void AttackIndicator::onPointerDown() {
	if (enabled && Dungeon::hero != nullptr && Dungeon::hero->ready_) {
		brightnessWithColor(1.5f);
	}
}

// Java: @Override protected void onPointerUp() (:185-188)
void AttackIndicator::onPointerUp() {
	if (enabled && Dungeon::hero != nullptr && Dungeon::hero->ready_) {
		brightnessWithColor(1.0f);
	}
}

// Java: @Override protected void onClick() (:190-198)
void AttackIndicator::onClick() {
	Tag::onClick();
	if (enabled && Dungeon::hero != nullptr && Dungeon::hero->ready_ &&
	    lastTarget != nullptr) {
		// Java: if (Dungeon.hero.handle(lastTarget.pos)) Dungeon.hero.next();
		if (Dungeon::hero->handle(lastTarget->pos)) {
			Dungeon::hero->next();
		}
	}
}

// Java: @Override protected String hoverText() (:200-203)
std::string AttackIndicator::hoverText() {
	return messages::Messages::titleCase(
	           messages::Messages::get(
	               windows::WndKeyBindings::staticMessageClass(),
	               "tag_attack"))
	    .str();
}

// Java: public static void target( Char target ) (:205-213)
void AttackIndicator::target(actors::Char* target) {
	if (target == nullptr) return;
	if (instance == nullptr) return;  // Java would NPE

	// Java casts (Mob) target; no RTTI here, so the caller must pass a Mob.
	instance->lastTarget = static_cast<actors::mobs::Mob*>(target);
	instance->updateImage();

	// Java: QuickSlotButton.target(target).
	QuickSlotButton::target(target);
}

// Java: public static void updateState() (:215-217)
void AttackIndicator::updateState() {
	if (instance != nullptr) instance->checkEnemies();
}

void AttackIndicator::clearTarget(const actors::Char* targetChar) {
	if (instance == nullptr || targetChar == nullptr) return;
	if (static_cast<const actors::Char*>(instance->lastTarget) == targetChar) {
		instance->lastTarget = nullptr;
		instance->updateImage();
		instance->tagVisible(false);
		instance->enable(false);
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
