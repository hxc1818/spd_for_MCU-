// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Pushing.
// See Pushing.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"

#include <cstring>
#include <memory>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Actor;
using actors::Char;
using levels::Level;
using watabou::noosa::Game;
using watabou::utils::Callback;
using watabou::utils::PointF;

namespace {
constexpr const char* kPushingClassName =
    "com.shatteredpixel.shatteredpixeldungeon.effects.Pushing";
}  // namespace

// Java: public Pushing( Char ch, int from, int to ) (:44-57)
Pushing::Pushing(const spd::Ref<Char>& ch, int from, int to) : ch(ch) {
	// Java's instance initialiser: { actPriority = VFX_PRIO+10; }
	actPriority_ = VFX_PRIO + 10;

	sprite = ch->sprite;
	this->from = from;
	this->to = to;
	callback = nullptr;

	if (Dungeon::hero != nullptr &&
	    ch.get() == static_cast<Char*>(Dungeon::hero.get())) {
		// Java: Camera.main.panFollow( ch.sprite, 20f ).
		// Char::sprite is a non-owning CharSprite*, but its parent Group owns
		// it (Group keeps spd::Ref<Gizmo> members), so the owning Ref is
		// recovered by address exactly like DangerIndicator::owningSpriteRef.
		// Headless (no camera or no parent group) nothing follows; the
		// knock-back still runs.
		if (watabou::noosa::Camera::main != nullptr && sprite != nullptr &&
		    sprite->parent != nullptr) {
			const int index = sprite->parent->indexOf(sprite);
			if (index >= 0) {
				const spd::Ref<watabou::noosa::Gizmo> member =
				    sprite->parent->get(index);
				if (member != nullptr && member.get() == sprite) {
					watabou::noosa::Camera::main->panFollow(
					    std::static_pointer_cast<watabou::noosa::Visual>(
					        member),
					    20.0f);
				}
			}
		}
	}
}

// Java: public Pushing( Char ch, int from, int to, Callback callback )
// (:59-62)
Pushing::Pushing(const spd::Ref<Char>& ch, int from, int to,
                 const spd::Ref<Callback>& callback)
    : Pushing(ch, from, to) {
	this->callback = callback;
}

// Java: @Override protected boolean act() (:64-80)
bool Pushing::act() {
	Actor::remove(shared_from_this());

	// Java: if (sprite != null && sprite.parent != null) { ... } else return true;
	if (sprite == nullptr || sprite->parent == nullptr) {
		return true;
	}

	if (Dungeon::level == nullptr) {
		return true;
	}
	if (Dungeon::level->heroFOV[static_cast<size_t>(from)] ||
	    Dungeon::level->heroFOV[static_cast<size_t>(to)]) {
		sprite->visible = true;
	}
	if (effect == nullptr) {
		// Java: new Effect(); -- the Effect constructor adds itself to
		// sprite.parent. A member cannot hand makeRef its own Ref, so act()
		// owns the add (same result, see Pushing.h).
		const spd::Ref<Effect> created = spd::makeRef<Effect>(*this);
		effect = created.get();
		sprite->parent->add(created);
	}

	// so that all pushing effects at the same time go simultaneously
	for (const spd::Ref<Actor>& actor : Actor::all()) {
		if (actor == nullptr || actor->javaClassName() == nullptr) {
			continue;
		}
		if (std::strcmp(actor->javaClassName(), kPushingClassName) == 0 &&
		    actor->cooldown() == 0) {
			return true;
		}
	}
	return false;
}

// Java: public static boolean pushingExistsForChar(Char ch) (:82-91)
bool Pushing::pushingExistsForChar(Char& ch) {
	for (const spd::Ref<Actor>& actor : Actor::all()) {
		if (actor == nullptr || actor->javaClassName() == nullptr) {
			continue;
		}
		if (std::strcmp(actor->javaClassName(), kPushingClassName) == 0) {
			// The class name is exact, so the downcast is the Java cast.
			Pushing* pushing = static_cast<Pushing*>(actor.get());
			if (pushing->ch.get() == &ch) {
				return true;
			}
		}
	}
	return false;
}

// Java: public Effect() (:101-119)
Pushing::Effect::Effect(Pushing& owner)
    : Visual(0, 0, 0, 0), owner(owner.shared_from_this()) {
	// Java: point( sprite.worldToCamera( from ) );
	//       end = sprite.worldToCamera( to );
	PointF fromPoint = owner.sprite->worldToCamera(owner.from);
	point(fromPoint);
	end.set(owner.sprite->worldToCamera(owner.to));

	// Java: speed.set( 2*(end.x-x)/DELAY, 2*(end.y-y)/DELAY );
	//       acc.set( -speed.x/DELAY, -speed.y/DELAY );
	speed.set(2 * (end.x - x) / DELAY, 2 * (end.y - y) / DELAY);
	acc.set(-speed.x / DELAY, -speed.y / DELAY);

	delay = 0;
}

// Java: @Override public void update() (:121-143)
void Pushing::Effect::update() {
	Visual::update();

	// Java would NPE on a destroyed sprite; the port's sprite clears
	// Char::sprite in destroy(), so a stale pointer here only guards.
	if (owner->sprite == nullptr) {
		killAndErase();
		owner = nullptr;
		return;
	}

	// Java: if ((delay += Game.elapsed) < DELAY) { sprite.x = x; sprite.y = y; }
	if ((delay += Game::elapsed) < DELAY) {
		owner->sprite->x = x;
		owner->sprite->y = y;
	} else {
		// Java: sprite.point( end ); killAndErase(); Actor.remove(Pushing.this);
		//       if (callback != null) callback.call();
		//       GameScene.sortMobSprites(); next();
		owner->sprite->point(end);
		killAndErase();

		// Keep the owner alive through this call, then break the
		// Effect -> Pushing edge (see Pushing.h's OWNERSHIP note).
		const spd::Ref<Pushing> self = owner;
		owner = nullptr;

		Actor::remove(self);
		if (self->callback != nullptr) {
			self->callback->call();
		}
		// Java: GameScene.sortMobSprites(); next();
		scenes::GameScene::sortMobSprites();
		self->next();
	}
}

const char* Pushing::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.effects.Pushing";
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
