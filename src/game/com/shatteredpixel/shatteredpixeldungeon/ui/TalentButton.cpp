// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.TalentButton.
// See TalentButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentButton.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoTalent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphChoose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphReplace.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;

// Java: TextureCache.get( Assets.Interfaces.TALENT_BUTTON ). 128x32; the grey
// placeholder of the same size is the headless fallback.
const spd::Ref<Texture>& talentButtonAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Interfaces::TALENT_BUTTON);
	if (atlas != nullptr) return atlas;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(128, 32, 0xFF808080u));
	return fallback;
}

}  // namespace

// Java: public TalentButton(int tier, Talent talent, int points, Mode mode)
TalentButton::TalentButton(int tierArg, actors::hero::Talent talentArg,
                           int points, Mode modeArg)
    : tier(tierArg),
      talent(talentArg),
      pointsInTalent(points),
      mode(modeArg) {}

spd::Ref<TalentButton> TalentButton::create(int tierArg,
                                           actors::hero::Talent talentArg,
                                           int points, Mode modeArg) {
	auto button = spd::makeRef<TalentButton>(tierArg, talentArg, points,
	                                        modeArg);
	button->init();
	return button;
}

// Java: @Override protected void createChildren()
void TalentButton::createChildren() {
	Button::createChildren();
	if (talentButtonInitialized_) return;
	talentButtonInitialized_ = true;

	// Java constructor: hotArea.blockLevel = PointerArea.NEVER_BLOCK;
	if (hotArea) {
		hotArea->blockLevel = watabou::noosa::PointerArea::NEVER_BLOCK;
	}

	// Java: fill = new ColorBlock(0, 4, 0xFFFFFF44); add(fill);
	fill = spd::makeRef<watabou::noosa::ColorBlock>(
	    0, 4, static_cast<int>(0xFFFFFF44u));
	add(fill);

	// Java: bg = new Image(Assets.Interfaces.TALENT_BUTTON); add(bg);
	bg = spd::makeRef<watabou::noosa::Image>(talentButtonAtlas());
	add(bg);

	// Java constructor: bg.frame(20*(talent.maxPoints()-1), 0, WIDTH, HEIGHT);
	bg->frame(20 * (actors::hero::talentMaxPoints(talent) - 1), 0, WIDTH,
	          HEIGHT);

	// Java constructor: icon = new TalentIcon( talent ); add(icon);
	icon = spd::makeRef<TalentIcon>(talent);
	add(icon);
}

// Java: @Override protected void layout()
void TalentButton::layout() {
	width_ = static_cast<float>(WIDTH);
	height_ = static_cast<float>(HEIGHT);

	Button::layout();

	if (fill) {
		fill->x = x_ + 2;
		// Java: fill.y = y + WIDTH - 1;
		fill->y = y_ + WIDTH - 1;
		// Java ColorBlock.width()/height() return the scale; the C++
		// ColorBlock does not override them, so read the scale directly.
		fill->size(pointsInTalent /
		               static_cast<float>(actors::hero::talentMaxPoints(talent)) *
		               (WIDTH - 4),
		           5);
	}

	if (bg) {
		bg->x = x_;
		bg->y = y_;
	}

	if (icon) {
		icon->x = x_ + 2;
		icon->y = y_ + 2;
		scenes::PixelScene::align(icon.get());
	}
}

// Java's anonymous WndInfoTalent.TalentButtonCallback for the UPGRADE branch.
// The prompt text is the one string the baked message data does not carry
// (TalentButton has no entries), so it is the Java key's English default.
class TalentUpgradeCallback
    : public windows::WndInfoTalent::TalentButtonCallback {
public:
	explicit TalentUpgradeCallback(TalentButton* owner) : owner_(owner) {}

	std::string prompt() override { return "Upgrade"; }

	void call() override {
		if (owner_ != nullptr) owner_->upgradeTalent();
		Statistics::qualifiedForRandomVictoryBadge = false;
	}

private:
	TalentButton* owner_;
};

// Java's anonymous WndInfoTalent.TalentButtonCallback for the
// METAMORPH_CHOOSE branch: hides the choose window and opens the replace one.
class MetamorphChooseCallback
    : public windows::WndInfoTalent::TalentButtonCallback {
public:
	explicit MetamorphChooseCallback(TalentButton* owner) : owner_(owner) {}

	std::string prompt() override {
		return messages::Messages::titleCase(
		           messages::Messages::get(
		               items::scrolls::exotic::ScrollOfMetamorphosis::
		                   staticMessageClass(),
		               "metamorphose_talent"))
		    .str();
	}

	// Java: public boolean metamorphDesc() { return true; }
	bool metamorphDesc() override { return true; }

	void call() override {
		if (owner_ == nullptr) return;
		// Copy first: hiding the choose window destroys the TalentButton
		// that `owner_` points at (Java's GC kept it alive mid-call).
		const actors::hero::Talent talent = owner_->talent;
		const int tier = owner_->tier;

		// Java: if (WndMetamorphChoose.INSTANCE != null) INSTANCE.hide();
		if (windows::WndMetamorphChoose::INSTANCE != nullptr) {
			windows::WndMetamorphChoose::INSTANCE->hide();
		}
		// Java: GameScene.show(new WndMetamorphReplace(talent, tier));
		// TODO(Wave 62 lane C): WndMetamorphReplace is not restorable from this
		// site: PixelScene only has a zero-arg factory, and its no-arg
		// constructor rebuilds from INSTANCE (set by this argument
		// constructor), so an argument-taking factory in scenes/PixelScene.h
		// is needed before this call can go through makeRestorableWindow().
		scenes::GameScene::show(
		    spd::makeRef<windows::WndMetamorphReplace>(talent, tier));
	}

private:
	TalentButton* owner_;
};

// Java's anonymous WndInfoTalent.TalentButtonCallback for the
// METAMORPH_REPLACE branch: rewrites the hero's talent maps and finishes the
// metamorphosis.
class MetamorphReplaceCallback
    : public windows::WndInfoTalent::TalentButtonCallback {
public:
	explicit MetamorphReplaceCallback(TalentButton* owner) : owner_(owner) {}

	std::string prompt() override {
		return messages::Messages::titleCase(
		           messages::Messages::get(
		               items::scrolls::exotic::ScrollOfMetamorphosis::
		                   staticMessageClass(),
		               "metamorphose_talent"))
		    .str();
	}

	// Java: public boolean metamorphDesc() { return true; }
	bool metamorphDesc() override { return true; }

	void call() override {
		if (owner_ == nullptr) return;
		// Copy first: the window is hidden at the end and owns the button.
		const actors::hero::Talent talent = owner_->talent;

		// Java reads WndMetamorphReplace.INSTANCE directly (NPE when null).
		windows::WndMetamorphReplace* const replace =
		    windows::WndMetamorphReplace::INSTANCE;
		if (replace == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "TalentButton METAMORPH_REPLACE: WndMetamorphReplace.INSTANCE "
			    "is null (Java NPE'd)");
			return;
		}
		const actors::hero::Talent replacing = replace->replacing;

		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "TalentButton METAMORPH_REPLACE: Dungeon.hero is null (Java "
			    "NPE'd at Dungeon.hero.talents)");
			return;
		}

		// Java: for (LinkedHashMap<Talent, Integer> tier : Dungeon.hero.talents)
		for (int i = 0; i < Dungeon::hero->talents.size(); ++i) {
			spd::LinkedHashMap<actors::hero::Talent, int32_t>& tier =
			    Dungeon::hero->talents.get(i);
			if (!tier.containsKey(replacing)) {
				continue;
			}

			// Java: LinkedHashMap<Talent, Integer> newTier =
			//           new LinkedHashMap<>();
			spd::LinkedHashMap<actors::hero::Talent, int32_t> newTier;
			// keySet() is a snapshot in the port, exactly like iterating
			// Java's live view while only replacing values.
			for (const actors::hero::Talent t : tier.keySet()) {
				if (t != replacing) {
					newTier.put(t, tier.get(t));
					continue;
				}

				newTier.put(talent, tier.get(replacing));

				// Java: if (!metamorphedTalents.containsValue(replacing))
				//           metamorphedTalents.put(replacing, talent);
				if (!Dungeon::hero->metamorphedTalents.containsValue(
				        replacing)) {
					Dungeon::hero->metamorphedTalents.put(replacing, talent);
				} else if (Dungeon::hero->metamorphedTalents.containsKey(
				               talent) &&
				           Dungeon::hero->metamorphedTalents.get(talent) ==
				               replacing) {
					// Java: a->b->a, remove the entry entirely. The
					// containsKey guard is Java's `get(talent) == null`
					// miss (get() cannot return null here).
					Dungeon::hero->metamorphedTalents.remove(talent);
				} else {
					// Java: a->b->c, simplify to a->c.
					for (const actors::hero::Talent t2 :
					     Dungeon::hero->metamorphedTalents.keySet()) {
						if (Dungeon::hero->metamorphedTalents.containsKey(t2) &&
						    Dungeon::hero->metamorphedTalents.get(t2) ==
						        replacing) {
							Dungeon::hero->metamorphedTalents.put(t2,
							                                     talent);
						}
					}
				}
			}

			// Java: Dungeon.hero.talents.set(
			//           WndMetamorphReplace.INSTANCE.tier-1, newTier);
			Dungeon::hero->talents.set(replace->tier - 1, newTier);
			break;
		}

		// Java: ScrollOfMetamorphosis.onMetamorph(replacing, talent);
		items::scrolls::exotic::ScrollOfMetamorphosis::onMetamorph(replacing,
		                                                           talent);

		// Java: if (WndMetamorphReplace.INSTANCE != null) INSTANCE.hide();
		if (windows::WndMetamorphReplace::INSTANCE != nullptr) {
			windows::WndMetamorphReplace::INSTANCE->hide();
		}
	}

private:
	TalentButton* owner_;
};

// Java: @Override protected void onClick()
void TalentButton::onClick() {
	Button::onClick();

	actors::hero::Hero* hero = Dungeon::hero.get();

	if (mode == Mode::UPGRADE && hero != nullptr && hero->isAlive() &&
	    hero->talentPointsAvailable(tier) > 0 &&
	    hero->pointsInTalent(talent) < actors::hero::talentMaxPoints(talent)) {
		// Java: new WndInfoTalent(talent, pointsInTalent, callback) where the
		// callback runs upgradeTalent() and clears the victory badge flag.
		scenes::GameScene::show(spd::makeRef<windows::WndInfoTalent>(
		    talent, pointsInTalent,
		    spd::makeRef<TalentUpgradeCallback>(this)));
	} else if (mode == Mode::METAMORPH_CHOOSE && hero != nullptr &&
	           hero->isAlive()) {
		// Java: new WndInfoTalent(talent, pointsInTalent, callback) whose
		// callback hides WndMetamorphChoose and shows WndMetamorphReplace.
		scenes::GameScene::show(spd::makeRef<windows::WndInfoTalent>(
		    talent, pointsInTalent, spd::makeRef<MetamorphChooseCallback>(this)));
	} else if (mode == Mode::METAMORPH_REPLACE && hero != nullptr &&
	           hero->isAlive()) {
		// Java: new WndInfoTalent(talent, pointsInTalent, callback) whose
		// callback rewrites hero.talents/metamorphedTalents and calls
		// ScrollOfMetamorphosis.onMetamorph.
		scenes::GameScene::show(spd::makeRef<windows::WndInfoTalent>(
		    talent, pointsInTalent,
		    spd::makeRef<MetamorphReplaceCallback>(this)));
	} else {
		// Java: new WndInfoTalent(talent, pointsInTalent, null).
		scenes::GameScene::show(
		    spd::makeRef<windows::WndInfoTalent>(talent, pointsInTalent, nullptr));
	}
}

// Java: @Override protected void onPointerDown()
void TalentButton::onPointerDown() {
	if (icon) icon->brightness(1.5f);
	if (bg) bg->brightness(1.5f);
	// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
}

// Java: @Override protected void onPointerUp()
void TalentButton::onPointerUp() {
	if (icon) icon->resetColor();
	if (bg) bg->resetColor();
}

// Java: public void enable( boolean value )
void TalentButton::enable(bool value) {
	active = value;
	if (icon) icon->alpha(value ? 1.0f : 0.3f);
	if (bg) bg->alpha(value ? 1.0f : 0.3f);
}

// Java: public void upgradeTalent()
void TalentButton::upgradeTalent() {
	if (Dungeon::hero == nullptr) {
		// Java would NPE at Dungeon.hero.talentPointsAvailable(); the port
		// makes the same "no hero" state explicit.
		SPD_ASSERT(false, "TalentButton::upgradeTalent: Dungeon.hero is null");
		return;
	}

	if (Dungeon::hero->talentPointsAvailable(tier) > 0 && parent != nullptr) {
		Dungeon::hero->upgradeTalent(talent);

		// Java: float oldWidth = fill.width(); -- ColorBlock.width() is the
		// scale, which the C++ ColorBlock keeps in scale.x.
		const float oldWidth = fill ? fill->scale.x : 0.0f;
		pointsInTalent++;
		layout();

		// Java: Sample.INSTANCE.play( Assets.Sounds.LEVELUP, 0.7f, 1.2f ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::LEVELUP, 0.7f,
		                                       1.2f);

		// Java: Emitter emitter = (Emitter) parent.recycle(Emitter.class);
		// Group::recycle() has no Class filter and C++ has no RTTI, so the
		// port keeps one emitter per button instead of recycling a dead one.
		if (!emitter_) {
			emitter_ = spd::makeRef<watabou::noosa::particles::Emitter>();
			parent->add(emitter_);
		}
		emitter_->revive();
		emitter_->pos(fill->x + (fill->scale.x + oldWidth) / 2.0f,
		              fill->y + fill->scale.y / 2.0f);
		// Needs the effects sheet injected by the host (Speck asset seam).
		emitter_->burst(effects::Speck::factory(effects::Speck::STAR), 12);
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
