// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoMob.
// See WndInfoMob.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoMob.h"

#include <algorithm>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// The owning Ref of a live Char from Actor::chars(). MobTitle gets a Mob& from
// the window constructor, while BuffIndicator stores a Ref<Char> (Java stores
// the strong reference too), so the owning shared_ptr is aliased here.
spd::Ref<actors::Char> charRef(actors::Char* target) {
	if (target == nullptr) return nullptr;
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		if (actor.get() == target) {
			return spd::Ref<actors::Char>(actor, target);
		}
	}
	return nullptr;
}

// Java's private static MobTitle extends Component. Kept file-local here:
// only WndInfoMob's constructor uses it.
class MobTitle : public watabou::noosa::ui::Component {
public:
	explicit MobTitle(actors::mobs::Mob& mob) {
		// Java: name = PixelScene.renderTextBlock(
		//           Messages.titleCase( mob.name() ), 9 );
		//       name.hardlight( TITLE_COLOR );
		//       add( name );
		// Char::name() is not declared in the port; the Messages class chain
		// built from the exact class name is the no-RTTI replacement.
		messages::MessageClass mobClass{mob.javaClassName(), nullptr};
		name = spd::makeRef<ui::RenderedTextBlock>(
		    messages::Messages::titleCase(
		        messages::Messages::get(&mobClass, "name"))
		        .str(),
		    9);
		name->hardlight(ui::Window::TITLE_COLOR);
		add(name);

		// Java: image = mob.sprite(); add( image );
		// Mob::sprite() hands out a session-owned raw pointer, so the owning
		// factory half newSprite() is used instead (Mob.h); a sprite class
		// the port has not got yields null and no image.
		spd::Ref<actors::sprites::CharSprite> sprite = mob.newSprite();
		image = sprite;
		if (image != nullptr) add(image);

		// Java: health = new HealthBar(); health.level(mob);
		//       if (!Char.hasProp(mob, Char.Property.OBJECT)) add(health);
		health = spd::makeRef<ui::HealthBar>();
		health->level(&mob);
		if (!actors::Char::hasProp(&mob, actors::Char::Property::OBJECT)) {
			add(health);
		}

		// Java: buffs = new BuffIndicator( mob, false );
		//       if (!Char.hasProp(mob, Char.Property.OBJECT)) add( buffs );
		spd::Ref<actors::Char> ch = charRef(&mob);
		if (ch != nullptr) {
			buffs = spd::makeRef<ui::BuffIndicator>(ch, false);
			if (!actors::Char::hasProp(&mob,
			                           actors::Char::Property::OBJECT)) {
				add(buffs);
			}
		}
	}

protected:
	void layout() override {
		// Java: image.x = 0;
		//       image.y = Math.max(0, name.height() + health.height()
		//                             - image.height());
		const float imageWidth =
		    image != nullptr ? image->widthScaled() : 0.0f;
		const float imageHeight =
		    image != nullptr ? image->heightScaled() : 0.0f;
		if (image != nullptr) {
			image->x = 0.0f;
			image->y = std::max(0.0f, name->height() + health->height() -
			                            imageHeight);
		}

		// Java: float w = width - image.width() - GAP;
		const float w = width_ - imageWidth - static_cast<float>(GAP);

		// Java: name.setPos(x + image.width() + GAP,
		//         image.height() > name.height()
		//             ? y +(image.height() - name.height()) / 2 : y);
		name->setPos(x_ + imageWidth + static_cast<float>(GAP),
		             imageHeight > name->height()
		                 ? y_ + (imageHeight - name->height()) / 2.0f
		                 : y_);

		// Java: health.setRect(image.width() + GAP, name.bottom() + GAP,
		//                      w, health.height());
		health->setRect(imageWidth + static_cast<float>(GAP),
		                name->bottom() + static_cast<float>(GAP), w,
		                health->height());

		// Java: buffs.maxBuffs = 50; //infinite, effectively
		//       buffs.setRect(name.right(), name.bottom() - SIZE_SMALL-2,
		//                     w - name.width(), 8);
		//       if (!buffs.allBuffsVisible()) { buffs.setRect(0,
		//           health.bottom(), width, 8);
		//           height = Math.max(image.y + image.height(),
		//                             buffs.bottom());
		//       } else { height = Math.max(image.y + image.height(),
		//                                 health.bottom()); }
		const float imageBottom =
		    image != nullptr ? image->y + imageHeight : 0.0f;
		if (buffs != nullptr) {
			buffs->maxBuffs = 50;
			buffs->setRect(
			    name->right(),
			    name->bottom() -
			        static_cast<float>(ui::BuffIndicator::SIZE_SMALL) - 2.0f,
			    w - name->width(), 8.0f);

			// If the buff bar doesn't have enough room, move it below.
			if (!buffs->allBuffsVisible()) {
				buffs->setRect(0.0f, health->bottom(), width_, 8.0f);
				height_ = std::max(imageBottom, buffs->bottom());
			} else {
				height_ = std::max(imageBottom, health->bottom());
			}
		} else {
			height_ = std::max(imageBottom, health->bottom());
		}
	}

private:
	// Java: private static final int GAP = 2;
	static constexpr int GAP = 2;

	// Java: private CharSprite image; -- owning Ref, added as a child.
	spd::Ref<watabou::noosa::Image> image;
	// Java: private RenderedTextBlock name; private HealthBar health;
	//         private BuffIndicator buffs;
	spd::Ref<ui::RenderedTextBlock> name;
	spd::Ref<ui::HealthBar> health;
	spd::Ref<ui::BuffIndicator> buffs;
};

}  // namespace

// Java: public WndInfoMob( Mob mob )
WndInfoMob::WndInfoMob(actors::mobs::Mob& mob)
    : WndTitledMessage(spd::makeRef<MobTitle>(mob), mob.info().str()) {}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
