// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BossHealthBar.
// See BossHealthBar.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"

#include <algorithm>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/BloodParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoMob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Texture;

// Java: TextureCache.get( Assets.Interfaces.BOSSHP ). UiAtlas resolves the
// real 128x64 atlas whenever it is available; its neutral fallback keeps the
// same dimensions so every Image frame rectangle stays Java-exact headlessly.
const spd::Ref<Texture>& bossHpAtlas() {
	return uiAtlas(Assets::Interfaces::BOSSHP);
}

}  // namespace

spd::Ref<actors::mobs::Mob> BossHealthBar::boss;
BossHealthBar* BossHealthBar::instance = nullptr;
bool BossHealthBar::bleeding = false;

// Java's anonymous Button inside createChildren() (:101-117).
class BossHealthBar::BossInfoButton : public Button {
public:
	explicit BossInfoButton(BossHealthBar* owner) : owner_(owner) {}

protected:
	// Java: @Override protected void onClick() (:103-108)
	void onClick() override {
		Button::onClick();
		// Java: if (boss != null) GameScene.show(new WndInfoMob(boss)).
		if (BossHealthBar::boss != nullptr) {
			scenes::GameScene::show(
			    spd::makeRef<windows::WndInfoMob>(*BossHealthBar::boss));
		}
	}

	// Java: @Override protected String hoverText() (:110-116). Button's hover
	// hook is virtual (Button.h).
	std::string hoverText() override {
		// Java: if (boss != null) return boss.name(); else super.hoverText().
		if (BossHealthBar::boss != nullptr) {
			// Mob does not override Char::name(); the Messages class chain
			// from the runtime class resolves the boss's name.
			return messages::Messages::get(
			           BossHealthBar::boss->messageClass(), "name")
			    .str();
		}
		return std::string();
	}

private:
	[[maybe_unused]] BossHealthBar* owner_;
};

// Java: public BossHealthBar() (:63-67)
BossHealthBar::BossHealthBar() {
	visible = active = (boss != nullptr);
	instance = this;
	init();
}

spd::Ref<BossHealthBar> BossHealthBar::create() {
	auto bar = spd::makeRef<BossHealthBar>();
	bar->init();
	return bar;
}

// Java: @Override public synchronized void destroy() (:69-74)
void BossHealthBar::destroy() {
	watabou::noosa::ui::Component::destroy();
	if (instance == this) instance = nullptr;
	if (buffs) BuffIndicator::setBossInstance(nullptr);
}

// Java: @Override protected void createChildren() (:76-139)
void BossHealthBar::createChildren() {
	if (initialized_) return;
	initialized_ = true;

	large = SPDSettings::interfaceSize() != 0;

	const spd::Ref<Texture>& asset = bossHpAtlas();

	bar = large
	          ? spd::makeRef<watabou::noosa::Image>(asset, 0, 16, 128, 30)
	          : spd::makeRef<watabou::noosa::Image>(asset, 0, 0, 64, 16);
	add(bar);

	width_ = bar->width;
	height_ = bar->height;

	shieldHP = large
	               ? spd::makeRef<watabou::noosa::Image>(asset, 0, 55, 96, 9)
	               : spd::makeRef<watabou::noosa::Image>(asset, 71, 5, 47, 4);
	add(shieldHP);

	hp = large
	         ? spd::makeRef<watabou::noosa::Image>(asset, 0, 46, 96, 9)
	         : spd::makeRef<watabou::noosa::Image>(asset, 71, 0, 47, 4);
	add(hp);

	Dot = large
	          ? spd::makeRef<watabou::noosa::Image>(asset, 0, 46, 96, 9)
	          : spd::makeRef<watabou::noosa::Image>(asset, 71, 0, 47, 4);
	Dot->hardlight(0.0f, 0.0f, 0.0f);
	Dot->alpha(0.25f);
	add(Dot);

	hpText = spd::makeRef<watabou::noosa::BitmapText>();
	hpText->alpha(0.6f);
	add(hpText);

	bossInfo = spd::makeRef<BossInfoButton>(this);
	bossInfo->init();
	add(bossInfo);

	if (boss) {
		buffs = spd::makeRef<BuffIndicator>(boss, large);
		BuffIndicator::setBossInstance(buffs.get());
		add(buffs);
	}

	if (boss && large) {
		// Java: skull = boss.sprite(); -- a fresh sprite instance.
		skull = boss->newSprite();
	}
	if (skull == nullptr) {
		// Java's else branch; also the C++ seam when the boss's spriteClass
		// has no C++ sprite yet.
		skull = spd::makeRef<watabou::noosa::Image>(asset, 64, 0, 6, 6);
	}
	add(skull);

	blood = spd::makeRef<watabou::noosa::particles::Emitter>();
	blood->pos(skull.get());
	blood->pour(effects::particles::BloodParticle::FACTORY, 0.3f);
	blood->autoKill = false;
	blood->on = false;
	add(blood);
}

// Java: @Override protected void layout() (:141-175)
void BossHealthBar::layout() {
	bar->x = x_;
	bar->y = y_;

	hp->x = shieldHP->x = Dot->x = bar->x + (large ? 30 : 15);
	hp->y = shieldHP->y = Dot->y = bar->y + (large ? 2 : 3);

	if (!large) hpText->scale.set(scenes::PixelScene::align(0.5f));
	hpText->x = hp->x + (large ? (96 - hpText->widthScaled()) / 2.0f : 1);
	hpText->y =
	    hp->y + (hp->height - (hpText->baseLine() + hpText->scale.y)) / 2.0f;
	hpText->y -= 0.001f;  // prefer to be slightly higher
	scenes::PixelScene::align(hpText.get());

	bossInfo->setRect(x_, y_, bar->width, bar->height);

	if (buffs) {
		buffs->maxBuffs = 12;
		if (large) {
			// little extra width here for a 6th column
			buffs->setRect(hp->x + 1, hp->y + 12, 102, 34);
		} else {
			buffs->setRect(hp->x, hp->y + 5, 47, 16);
		}
	}

	const int paneSize = large ? 30 : 16;

	if (skull->heightScaled() > 24 || skull->widthScaled() > 24) {
		skull->scale.set(skull->scale.x *
		                 scenes::PixelScene::align(
		                     24.0f / std::max(skull->widthScaled(),
		                                      skull->heightScaled())));
	}

	skull->x = bar->x + (paneSize - skull->widthScaled()) / 2.0f;
	skull->y = bar->y + (paneSize - skull->heightScaled()) / 2.0f;
}

// Java: @Override public void update() (:177-231)
void BossHealthBar::update() {
	watabou::noosa::ui::Component::update();

	if (boss) {
		if (!boss->isAlive() ||
		    Dungeon::level == nullptr ||
		    !Dungeon::level->mobs.contains(boss)) {
			boss = nullptr;
			visible = active = false;
			if (buffs) {
				BuffIndicator::setBossInstance(nullptr);
				remove(buffs);
				buffs->destroy();
				buffs = nullptr;
			}
		} else {
			const int health = boss->HP;
			const int shield = boss->shielding();
			const int incomingDOT = boss->incomingDOT();
			const int max = boss->HT;

			float healthPercent = health / static_cast<float>(max);
			float shieldPercent = shield / static_cast<float>(max);
			float DOTPercent = incomingDOT / static_cast<float>(max);

			if (healthPercent + shieldPercent > 1.0f) {
				const float excess = healthPercent + shieldPercent;
				healthPercent /= excess;
				shieldPercent /= excess;
				DOTPercent /= excess;
			}

			hp->scale.x = healthPercent;
			shieldHP->scale.x = healthPercent + shieldPercent;
			Dot->scale.x = std::min(DOTPercent, shieldHP->scale.x);
			Dot->x = shieldHP->x + shieldHP->widthScaled() - Dot->widthScaled();

			if (bleeding != blood->on) {
				if (bleeding) {
					skull->tint(0xcc0000, large ? 0.3f : 0.6f);
				} else {
					skull->resetColor();
				}
				bringToFront(blood.get());
				blood->pos(skull.get());
				blood->on = bleeding;
			}

			if (shield <= 0) {
				hpText->text(std::to_string(health) + "/" +
				             std::to_string(max));
			} else {
				hpText->text(std::to_string(health) + "+" +
				             std::to_string(shield) + "/" +
				             std::to_string(max));
			}
			hpText->measure();
			hpText->x =
			    hp->x + (large ? (96 - hpText->widthScaled()) / 2.0f : 1);
		}
	}
}

// Java: public static void assignBoss( Mob boss ) (:233-235)
void BossHealthBar::assignBoss(const spd::Ref<actors::mobs::Mob>& boss) {
	assignBoss(boss, false);
}

// Java: public static void assignBoss( Mob boss, boolean forceSpriteRefresh )
// (:237-282)
void BossHealthBar::assignBoss(const spd::Ref<actors::mobs::Mob>& boss,
                               bool forceSpriteRefresh) {
	if (BossHealthBar::boss == boss && instance != nullptr) {
		// re-assign sprite if it has changed
		if (forceSpriteRefresh && instance->large && boss != nullptr) {
			// Java posts this to the render thread; the port is
			// single-threaded, so it runs inline:
			instance->remove(instance->skull.get());
			instance->skull->destroy();
			instance->skull = boss->newSprite();
			if (instance->skull == nullptr) {
				// No C++ sprite for this boss's spriteClass: keep the atlas
				// frame (Java always has a sprite).
				instance->skull = spd::makeRef<watabou::noosa::Image>(
				    bossHpAtlas(), 64, 0, 6, 6);
			}
			instance->add(instance->skull);
			instance->layout();
		}
		return;
	}
	BossHealthBar::boss = boss;
	bleed(false);
	if (instance != nullptr) {
		// Java: ShatteredPixelDungeon.runOnRenderThread(new Callback(){...});
		// The port is single-threaded, so the body runs inline.
		instance->visible = instance->active = true;
		if (boss) {
			if (instance->large) {
				if (instance->skull != nullptr) {
					instance->remove(instance->skull.get());
					instance->skull->destroy();
				}
				// Java: instance.skull = boss.sprite();
				instance->skull = boss->newSprite();
				if (instance->skull == nullptr) {
					// No C++ sprite for this boss's spriteClass: keep the
					// atlas frame (Java always has a sprite).
					instance->skull = spd::makeRef<watabou::noosa::Image>(
					    bossHpAtlas(), 64, 0, 6, 6);
				}
				instance->add(instance->skull);
			}
			if (instance->buffs) {
				instance->remove(instance->buffs);
				instance->buffs->destroy();
			}
			instance->buffs = spd::makeRef<BuffIndicator>(boss, instance->large);
			BuffIndicator::setBossInstance(instance->buffs.get());
			instance->add(instance->buffs);
			instance->layout();
		}
	}
}

// Java: public static boolean isAssigned() (:284-286)
bool BossHealthBar::isAssigned() {
	return boss != nullptr && boss->isAlive() && Dungeon::level != nullptr &&
	       Dungeon::level->mobs.contains(boss);
}

// Java: public static void bleed( boolean value ) (:288-290)
void BossHealthBar::bleed(bool value) { bleeding = value; }

// Java: public static boolean isBleeding() (:292-294)
bool BossHealthBar::isBleeding() { return isAssigned() && bleeding; }

// Port-only test view, see BossHealthBar.h.
BossHealthBar::Frames BossHealthBar::frames() const {
	return Frames{bar, shieldHP, hp, Dot, skull};
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
