// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings.
// See WndKeyBindings.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndKeyBindings.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/PointF.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

bool WndKeyBindings::controller_ = false;

namespace {

using watabou::input::GameAction;

const messages::MessageClass WND_KEY_BINDINGS = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings",
    nullptr};

const messages::MessageClass WND_CHANGE_BINDING = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings"
    "$WndChangeBinding",
    nullptr};

// Java: KeyBindings.getKeyName( int keyCode ) -- ported. Key codes in this
// tree are HAL semantic actions, and the HAL's human-readable name is what
// KeyBindings::getKeyName maps (see KeyBindings.h).
std::string keyName(int keyCode) {
	return watabou::input::KeyBindings::getKeyName(keyCode);
}

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

void addToWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

bool mapContainsValue(const std::map<int, GameAction>& map,
                      const GameAction& action) {
	for (const auto& entry : map) {
		if (entry.second == action) return true;
	}
	return false;
}

}  // namespace

// -fno-rtti message seam: exposes the class record without leaking the other
// tables defined above.
const messages::MessageClass* WndKeyBindings::staticMessageClass() {
	return &WND_KEY_BINDINGS;
}

// ------------------------------------------------------------ BindingItem

class WndKeyBindings::BindingItem : public watabou::noosa::ui::Component {
public:
	static constexpr int HEIGHT = 13;

	static constexpr int CHANGED = ui::Window::TITLE_COLOR;
	static constexpr int DEFAULT_COLOR = 0xFFFFFF;
	static constexpr int UNBOUND = 0x888888;
	static constexpr int UNBOUND_CHANGED = 0x888822;

	BindingItem(WndKeyBindings* owner, GameAction action)
	    : gameAction(action), owner_(owner) {
		const spd::ArrayList<int> keys =
		    keysForAction(owner_->changedBindings, action);
		origKey1 = key1 = keys.size() > 0 ? keys.get(0) : 0;
		origKey2 = key2 = keys.size() > 1 ? keys.get(1) : 0;
		origKey3 = key3 = keys.size() > 2 ? keys.get(2) : 0;
	}

	// Public because WndChangeBinding (a sibling nested class) touches them,
	// which Java's enclosing-class access allows and C++ does not.
	GameAction gameAction;
	int key1 = 0;
	int key2 = 0;
	int key3 = 0;
	int origKey1 = 0;
	int origKey2 = 0;
	int origKey3 = 0;

	void updateBindings(int first, int second, int third) {
		if (second == 0 && third != 0) {
			second = third;
			third = 0;
		}
		if (first == 0 && second != 0) {
			first = second;
			second = 0;
		}

		key1 = first;
		key2 = second;
		key3 = third;

		key1Name->text(keyName(key1));
		if (key1 != origKey1) {
			key1Name->hardlight(key1 == 0 ? UNBOUND_CHANGED : CHANGED);
		} else {
			key1Name->hardlight(key1 == 0 ? UNBOUND : DEFAULT_COLOR);
		}

		key2Name->text(keyName(key2));
		if (key2 != origKey2) {
			key2Name->hardlight(key2 == 0 ? UNBOUND_CHANGED : CHANGED);
		} else {
			key2Name->hardlight(key2 == 0 ? UNBOUND : DEFAULT_COLOR);
		}

		key3Name->text(keyName(key3));
		if (key3 != origKey3) {
			key3Name->hardlight(key3 == 0 ? UNBOUND_CHANGED : CHANGED);
		} else {
			key3Name->hardlight(key3 == 0 ? UNBOUND : DEFAULT_COLOR);
		}

		layout();
	}

	// Java: private boolean onClick( float x, float y ).
	bool onClick(float px, float py);

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		actionName = scenes::PixelScene::renderTextBlock(
		    messages::Messages::get(&WND_KEY_BINDINGS, gameAction.name())
		        .str(),
		    6);
		// Java: actionName.setHightlighting(false). BitmapText has no
		// highlighting markup, so there is nothing to turn off.
		add(actionName);

		key1Name = scenes::PixelScene::renderTextBlock(keyName(key1), 6);
		if (key1 == 0) key1Name->hardlight(UNBOUND);
		add(key1Name);

		key2Name = scenes::PixelScene::renderTextBlock(keyName(key2), 6);
		if (key2 == 0) key2Name->hardlight(UNBOUND);
		add(key2Name);

		key3Name = scenes::PixelScene::renderTextBlock(keyName(key3), 6);
		if (key3 == 0) key3Name->hardlight(UNBOUND);
		add(key3Name);

		sep1 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF222222u));
		add(sep1);
		sep2 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF222222u));
		add(sep2);
		sep3 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF222222u));
		add(sep3);
		sep4 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF222222u));
		add(sep4);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		actionName->maxWidth(scenes::PixelScene::wrapWidth(
		    *actionName, static_cast<int>(2.0f * width_ / 5.0f)));
		key1Name->maxWidth(scenes::PixelScene::wrapWidth(
		    *key1Name, static_cast<int>(width_ / 5.0f) - 2));
		key2Name->maxWidth(scenes::PixelScene::wrapWidth(
		    *key2Name, static_cast<int>(width_ / 5.0f) - 2));
		key3Name->maxWidth(scenes::PixelScene::wrapWidth(
		    *key3Name, static_cast<int>(width_ / 5.0f) - 2));

		actionName->x = x_;
		actionName->y =
		    y_ + (height_ - actionName->heightScaled()) / 2.0f;
		key1Name->x = x_ + 2.0f * width_ / 5.0f + 1.0f;
		key1Name->y = y_ + 0.5f +
		              (height_ - key1Name->heightScaled()) / 2.0f;
		key2Name->x = x_ + 3.0f * width_ / 5.0f + 1.0f;
		key2Name->y = y_ + 0.5f +
		              (height_ - key2Name->heightScaled()) / 2.0f;
		key3Name->x = x_ + 4.0f * width_ / 5.0f + 1.0f;
		key3Name->y = y_ + 0.5f +
		              (height_ - key3Name->heightScaled()) / 2.0f;

		sep1->size(width_, 1.0f);
		sep1->x = x_;
		sep1->y = bottom();

		sep2->size(1.0f, height_);
		sep2->x = key1Name->x - 2.0f;
		sep2->y = y_;

		sep3->size(1.0f, height_);
		sep3->x = key2Name->x - 2.0f;
		sep3->y = y_;

		sep4->size(1.0f, height_);
		sep4->x = key3Name->x - 2.0f;
		sep4->y = y_;
	}

private:
	static spd::ArrayList<int> keysForAction(
	    const spd::LinkedHashMap<int, GameAction>& bindings,
	    const GameAction& action) {
		spd::ArrayList<int> keys;
		for (const auto& entry : bindings) {
			if (entry.value == action) keys.add(entry.key);
		}
		return keys;
	}

	WndKeyBindings* owner_;
	spd::Ref<watabou::noosa::BitmapText> actionName;
	spd::Ref<watabou::noosa::BitmapText> key1Name;
	spd::Ref<watabou::noosa::BitmapText> key2Name;
	spd::Ref<watabou::noosa::BitmapText> key3Name;
	spd::Ref<watabou::noosa::ColorBlock> sep1;
	spd::Ref<watabou::noosa::ColorBlock> sep2;
	spd::Ref<watabou::noosa::ColorBlock> sep3;
	spd::Ref<watabou::noosa::ColorBlock> sep4;
};

// ------------------------------------------------------- WndChangeBinding

class WndKeyBindings::WndChangeBinding : public ui::Window {
public:
	WndChangeBinding(WndKeyBindings* owner, BindingItem* listItem,
	                 int keyAssigning, int curKeyCode,
	                 int otherBoundKey1, int otherBoundKey2)
	    : curKeyCode_(curKeyCode),
	      otherBoundKey1_(otherBoundKey1),
	      otherBoundKey2_(otherBoundKey2),
	      owner_(owner),
	      listItem_(listItem),
	      keyAssigning_(keyAssigning) {
		std::string descKey;
		if (keyAssigning == 1) descKey = "desc_first";
		else if (keyAssigning == 2) descKey = "desc_second";
		else if (keyAssigning == 3) descKey = "desc_third";

		spd::Ref<watabou::noosa::BitmapText> desc =
		    scenes::PixelScene::renderTextBlock(
		        messages::Messages::get(
		            &WND_CHANGE_BINDING, descKey,
		            messages::Messages::get(&WND_KEY_BINDINGS,
		                                    listItem_->gameAction.name()),
		            spd::String(keyName(curKeyCode)))
		            .str(),
		        6);
		desc->maxWidth(scenes::PixelScene::wrapWidth(*desc, WIDTH));
		desc->x = 0.0f;
		desc->y = 0.0f;
		add(desc);

		spd::Ref<watabou::noosa::BitmapText> curBind =
		    scenes::PixelScene::renderTextBlock(
		        messages::Messages::get(
		            &WND_CHANGE_BINDING, "desc_current",
		            spd::String(keyName(curKeyCode)))
		            .str(),
		        6);
		curBind->maxWidth(scenes::PixelScene::wrapWidth(*curBind, WIDTH));
		curBind->x =
		    (static_cast<float>(WIDTH) - curBind->widthScaled()) / 2.0f;
		curBind->y = desc->y + desc->heightScaled() + 6.0f;
		add(curBind);

		changedKey = scenes::PixelScene::renderTextBlock(std::string(), 6);
		changedKey->maxWidth(scenes::PixelScene::wrapWidth(*changedKey, WIDTH));
		changedKey->x = 0.0f;
		changedKey->y = curBind->y + curBind->heightScaled() + 2.0f;
		add(changedKey);

		warnErr = scenes::PixelScene::renderTextBlock(std::string(), 6);
		warnErr->maxWidth(scenes::PixelScene::wrapWidth(*warnErr, WIDTH));
		warnErr->x = 0.0f;
		warnErr->y = changedKey->y + changedKey->heightScaled() + 10.0f;
		add(warnErr);

		btnUnbind = ui::RedButton::create(
		    messages::Messages::get(&WND_CHANGE_BINDING, "unbind").str(),
		    9);
		btnUnbind->setOnClick([this]() {
			if (listItem_->gameAction ==
			        watabou::input::GameAction::leftClick() &&
			    listItem_->key2 == 0 && listItem_->key3 == 0) {
				addToWindow(spd::makeRef<WndMessage>(
				    messages::Messages::get(&WND_CHANGE_BINDING,
				                            "cant_unbind")
				        .str()));
			} else {
				handleKeyEvent(watabou::input::KeyEvent(0, true));
			}
		});
		btnUnbind->setRect(0.0f, warnErr->y + warnErr->heightScaled() + 6.0f,
		                   static_cast<float>(WIDTH),
		                   static_cast<float>(BTN_HEIGHT));
		add(btnUnbind);

		btnConfirm = ui::RedButton::create(
		    messages::Messages::get(&WND_CHANGE_BINDING, "confirm").str(),
		    9);
		btnConfirm->setOnClick([this]() { confirm(); });
		btnConfirm->setRect(0.0f, btnUnbind->bottom() + 1.0f,
		                    static_cast<float>(WIDTH) / 2.0f,
		                    static_cast<float>(BTN_HEIGHT));
		btnConfirm->enable(false);
		add(btnConfirm);

		btnCancel = ui::RedButton::create(
		    messages::Messages::get(&WND_CHANGE_BINDING, "cancel").str(),
		    9);
		btnCancel->setOnClick([this]() { hide(); });
		btnCancel->setRect(btnConfirm->right() + 1.0f,
		                   btnUnbind->bottom() + 1.0f,
		                   static_cast<float>(WIDTH) / 2.0f - 1.0f,
		                   static_cast<float>(BTN_HEIGHT));
		add(btnCancel);

		resize(WIDTH, static_cast<int>(btnCancel->bottom()));

		listener_ = spd::makeRef<KeyListener>(this);
		watabou::input::KeyEvent::addKeyListener(listener_);
		watabou::input::KeyBindings::bindingKey = true;
	}

	~WndChangeBinding() override { detachListener(); }

	void destroy() override {
		detachListener();
		ui::Window::destroy();
	}

private:
	// Java: @Override public boolean onSignal( KeyEvent event ).
	bool handleKeyEvent(const watabou::input::KeyEvent& event) {
		// Ignore left clicks if we are pressing a button.
		if (watabou::input::KeyBindings::getActionForKey(event) ==
		    watabou::input::GameAction::leftClick()) {
			const watabou::utils::PointF hoverPos =
			    watabou::input::PointerEvent::currentHoverPos();
			if (camera() != nullptr) {
				const watabou::utils::PointF cameraPos =
				    camera()->screenToCamera(
				        static_cast<int>(hoverPos.x),
				        static_cast<int>(hoverPos.y));
				if (btnUnbind->inside(cameraPos.x, cameraPos.y)) return true;
				if (btnConfirm->inside(cameraPos.x, cameraPos.y)) return true;
				if (btnCancel->inside(cameraPos.x, cameraPos.y)) return true;
			}
		}

		// SEAM(controller): Java ignores controller buttons when editing
		// keyboard binds and vice-versa. The HAL has no controller input, so
		// every KeyEvent here is a keyboard action; ControllerHandler has the
		// controller Key enum but KeyEvent carries no controller key, and
		// KeyEvent::isKeyboardKey() is not declared.

		if (event.pressed) {
			changedKey->text(messages::Messages::get(
			                     &WND_CHANGE_BINDING, "changed_bind",
			                     spd::String(keyName(event.code)))
			                     .str());
			changedKey->x =
			    (static_cast<float>(WIDTH) - changedKey->widthScaled()) /
			    2.0f;

			changedKeyCode_ = event.code;
			changedAction_ = nullptr;

			if (event.code != 0 &&
			    (event.code == curKeyCode_ ||
			     event.code == otherBoundKey1_ ||
			     event.code == otherBoundKey2_)) {
				warnErr->text(
				    messages::Messages::get(&WND_CHANGE_BINDING, "error")
				        .str());
				warnErr->hardlight(actors::sprites::CharSprite::NEGATIVE);
				btnConfirm->enable(false);
			} else if (event.code != 0 &&
			           owner_->changedBindings.containsKey(
			               changedKeyCode_)) {
				const watabou::input::GameAction bound =
				    owner_->changedBindings.get(changedKeyCode_);
				for (const spd::Ref<BindingItem>& i :
				     owner_->listItems) {
					if (i->gameAction == bound) {
						changedAction_ = i.get();
						break;
					}
				}
				warnErr->text(messages::Messages::get(
				                  &WND_CHANGE_BINDING, "warning",
				                  messages::Messages::get(
				                      &WND_KEY_BINDINGS, bound.name()))
				                  .str());
				warnErr->hardlight(actors::sprites::CharSprite::WARNING);
				btnConfirm->enable(true);
			} else {
				warnErr->text(" ");
				btnConfirm->enable(true);
			}
		}

		return true;
	}

	void confirm() {
		if (changedKeyCode_ == -1) {
			hide();
			return;
		}

		owner_->changedBindings.remove(changedKeyCode_);
		owner_->changedBindings.remove(listItem_->key1);
		owner_->changedBindings.remove(listItem_->key2);
		owner_->changedBindings.remove(listItem_->key3);

		const watabou::input::GameAction action = listItem_->gameAction;
		if (keyAssigning_ == 1) {
			if (changedKeyCode_ != 0)
				owner_->changedBindings.put(changedKeyCode_, action);
			if (listItem_->key2 != 0)
				owner_->changedBindings.put(listItem_->key2, action);
			if (listItem_->key3 != 0)
				owner_->changedBindings.put(listItem_->key3, action);
			listItem_->updateBindings(changedKeyCode_, listItem_->key2,
			                         listItem_->key3);
		} else if (keyAssigning_ == 2) {
			if (listItem_->key1 != 0)
				owner_->changedBindings.put(listItem_->key1, action);
			if (changedKeyCode_ != 0)
				owner_->changedBindings.put(changedKeyCode_, action);
			if (listItem_->key3 != 0)
				owner_->changedBindings.put(listItem_->key3, action);
			listItem_->updateBindings(listItem_->key1, changedKeyCode_,
			                         listItem_->key3);
		} else {
			if (listItem_->key1 != 0)
				owner_->changedBindings.put(listItem_->key1, action);
			if (listItem_->key2 != 0)
				owner_->changedBindings.put(listItem_->key2, action);
			if (changedKeyCode_ != 0)
				owner_->changedBindings.put(changedKeyCode_, action);
			listItem_->updateBindings(listItem_->key1, listItem_->key2,
			                         changedKeyCode_);
		}

		if (changedAction_ != nullptr) {
			if (changedAction_->key1 == changedKeyCode_) {
				changedAction_->updateBindings(0, changedAction_->key2,
				                               changedAction_->key3);
			} else if (changedAction_->key2 == changedKeyCode_) {
				changedAction_->updateBindings(changedAction_->key1, 0,
				                               changedAction_->key3);
			} else if (changedAction_->key3 == changedKeyCode_) {
				changedAction_->updateBindings(changedAction_->key1,
				                               changedAction_->key2, 0);
			}
		}

		hide();
	}

	void detachListener() {
		if (listener_) {
			watabou::input::KeyEvent::removeKeyListener(listener_);
			listener_ = nullptr;
		}
		watabou::input::KeyBindings::bindingKey = false;
	}

	class KeyListener : public watabou::input::KeyEvent::Listener {
	public:
		explicit KeyListener(WndChangeBinding* owner) : owner_(owner) {}

		bool onSignal(
		    const spd::Ref<watabou::input::KeyEvent>& event) override {
			if (owner_ == nullptr || !event) return false;
			return owner_->handleKeyEvent(*event);
		}

	private:
		WndChangeBinding* owner_;
	};

	static constexpr int WIDTH = 135;
	static constexpr int BTN_HEIGHT = 16;

	int curKeyCode_;
	int otherBoundKey1_;
	int otherBoundKey2_;
	int changedKeyCode_ = -1;

	WndKeyBindings* owner_;
	BindingItem* listItem_;
	BindingItem* changedAction_ = nullptr;
	int keyAssigning_ = 1;

	spd::Ref<watabou::noosa::BitmapText> changedKey;
	spd::Ref<watabou::noosa::BitmapText> warnErr;

	spd::Ref<ui::RedButton> btnUnbind;
	spd::Ref<ui::RedButton> btnConfirm;
	spd::Ref<ui::RedButton> btnCancel;

	spd::Ref<KeyListener> listener_;
};

bool WndKeyBindings::BindingItem::onClick(float px, float py) {
	if (!inside(px, py)) return false;

	if (px >= x_ + 4.0f * width_ / 5.0f - 1.0f && key2 != 0) {
		addToWindow(spd::makeRef<WndChangeBinding>(owner_, this, 3, key3,
		                                          key1, key2));
	} else if (px >= x_ + 3.0f * width_ / 5.0f - 1.0f && key1 != 0) {
		addToWindow(spd::makeRef<WndChangeBinding>(owner_, this, 2, key2,
		                                          key1, key3));
	} else if (px >= x_ + 2.0f * width_ / 5.0f) {
		addToWindow(spd::makeRef<WndChangeBinding>(owner_, this, 1, key1,
		                                          key2, key3));
	}
	return true;
}

// -------------------------------------------------------------- WndKeyBindings

WndKeyBindings::WndKeyBindings(bool controller) : Window() {
	controller_ = controller;

	// Controller bindings are not ported: ControllerHandler exists, but hal.h
	// has no controller input and KeyBindings has only the keyboard map, so
	// both modes edit that map (the exact seam in WndKeyBindings.h).
	changedBindings = spd::LinkedHashMap<int, watabou::input::GameAction>(
	    watabou::input::KeyBindings::getAllBindings());

	spd::Ref<watabou::noosa::BitmapText> ttlAction =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_KEY_BINDINGS, "ttl_action").str(), 9);
	ttlAction->x = static_cast<float>(COL1_CENTER) -
	               ttlAction->widthScaled() / 2.0f;
	ttlAction->y = (static_cast<float>(BTN_HEIGHT) -
	                ttlAction->heightScaled()) / 2.0f;
	add(ttlAction);

	spd::Ref<watabou::noosa::ColorBlock> ttlSep1 =
	    spd::makeRef<watabou::noosa::ColorBlock>(
	        1.0f, static_cast<float>(BTN_HEIGHT),
	        static_cast<int>(0xFF222222u));
	ttlSep1->x = 0.4f * static_cast<float>(WIDTH) - 1.0f;
	add(ttlSep1);

	spd::Ref<watabou::noosa::BitmapText> ttlKey1 =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_KEY_BINDINGS, "ttl_key1").str(), 6);
	ttlKey1->maxWidth(wrapWidth(*ttlKey1, WIDTH / 5));
	ttlKey1->x = static_cast<float>(COL2_CENTER) -
	             ttlKey1->widthScaled() / 2.0f;
	ttlKey1->y = (static_cast<float>(BTN_HEIGHT) -
	              ttlKey1->heightScaled()) / 2.0f;
	add(ttlKey1);

	spd::Ref<watabou::noosa::ColorBlock> ttlSep2 =
	    spd::makeRef<watabou::noosa::ColorBlock>(
	        1.0f, static_cast<float>(BTN_HEIGHT),
	        static_cast<int>(0xFF222222u));
	ttlSep2->x = 0.6f * static_cast<float>(WIDTH) - 1.0f;
	add(ttlSep2);

	spd::Ref<watabou::noosa::BitmapText> ttlKey2 =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_KEY_BINDINGS, "ttl_key2").str(), 6);
	ttlKey2->maxWidth(wrapWidth(*ttlKey2, WIDTH / 5));
	ttlKey2->x = static_cast<float>(COL3_CENTER) -
	             ttlKey2->widthScaled() / 2.0f;
	ttlKey2->y = (static_cast<float>(BTN_HEIGHT) -
	              ttlKey2->heightScaled()) / 2.0f;
	add(ttlKey2);

	spd::Ref<watabou::noosa::ColorBlock> ttlSep3 =
	    spd::makeRef<watabou::noosa::ColorBlock>(
	        1.0f, static_cast<float>(BTN_HEIGHT),
	        static_cast<int>(0xFF222222u));
	ttlSep3->x = 0.8f * static_cast<float>(WIDTH) - 1.0f;
	add(ttlSep3);

	spd::Ref<watabou::noosa::BitmapText> ttlKey3 =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_KEY_BINDINGS, "ttl_key3").str(), 6);
	ttlKey3->maxWidth(wrapWidth(*ttlKey3, WIDTH / 5));
	// Java positions the third header with ttlKey2's size (:100-101); kept
	// verbatim.
	ttlKey3->x = static_cast<float>(COL4_CENTER) -
	             ttlKey2->widthScaled() / 2.0f;
	ttlKey3->y = (static_cast<float>(BTN_HEIGHT) -
	              ttlKey2->heightScaled()) / 2.0f;
	add(ttlKey3);

	spd::Ref<watabou::noosa::ColorBlock> ttlSep4 =
	    spd::makeRef<watabou::noosa::ColorBlock>(
	        static_cast<float>(WIDTH), 1.0f,
	        static_cast<int>(0xFF222222u));
	ttlSep4->y = static_cast<float>(BTN_HEIGHT);
	add(ttlSep4);

	bindingsList = spd::makeRef<watabou::noosa::ui::Component>();

	spd::Ref<ui::ScrollPane> scrollingList =
	    spd::makeRef<ui::ScrollPane>(bindingsList);
	scrollingList->init();

	add(scrollingList);

	int y = 0;

	if (controller_) {
		spd::Ref<watabou::noosa::BitmapText> controllerInfo =
		    scenes::PixelScene::renderTextBlock(
		        messages::Messages::get(&WND_KEY_BINDINGS,
		                                "controller_info")
		            .str(),
		        6);
		controllerInfo->maxWidth(
		    scenes::PixelScene::wrapWidth(*controllerInfo, WIDTH));
		controllerInfo->x = 0.0f;
		controllerInfo->y = 2.0f;
		controllerInfo->hardlight(TITLE_COLOR);
		bindingsList->add(controllerInfo);
		y = static_cast<int>(controllerInfo->y +
		                     controllerInfo->heightScaled()) +
		    3;

		spd::Ref<watabou::noosa::ColorBlock> sep =
		    spd::makeRef<watabou::noosa::ColorBlock>(
		        static_cast<float>(WIDTH), 1.0f,
		        static_cast<int>(0xFF222222u));
		sep->y = static_cast<float>(y);
		bindingsList->add(sep);
	}

	const std::map<int, watabou::input::GameAction> defaults =
	    watabou::input::KeyBindings::getAllBindings();

	// Java: GameAction.allActions(). Not exposed in the port, so gather the
	// actions from the default and current binding tables, unique-preserving.
	std::vector<watabou::input::GameAction> actionList;
	auto addUnique = [&actionList](const watabou::input::GameAction& action) {
		if (std::find(actionList.begin(), actionList.end(), action) ==
		    actionList.end()) {
			actionList.push_back(action);
		}
	};
	for (const auto& entry : defaults) addUnique(entry.second);
	for (const auto& entry : changedBindings) addUnique(entry.value);

	const std::vector<watabou::input::GameAction> snapshot(actionList);
	for (const watabou::input::GameAction& action : snapshot) {
		auto it = std::find(actionList.begin(), actionList.end(), action);
		if (it == actionList.end()) continue;

		// Start at 1: no bindings for NONE.
		if (action.code() < 1) {
			actionList.erase(it);
		} else if ((action == watabou::input::GameAction::leftClick() ||
		            action == watabou::input::GameAction::rightClick() ||
		            action == watabou::input::GameAction::middleClick()) &&
		           !controller_) {
			actionList.erase(it);
		} else if (!mapContainsValue(defaults, action)) {
			// Actions with no default binding go to the end.
			actionList.erase(it);
			actionList.push_back(action);
		}
	}

	for (const watabou::input::GameAction& action : actionList) {
		spd::Ref<BindingItem> item = spd::makeRef<BindingItem>(this, action);
		item->init();
		item->setRect(0.0f, static_cast<float>(y),
		              static_cast<float>(WIDTH),
		              static_cast<float>(BindingItem::HEIGHT));
		bindingsList->addToBack(item);
		listItems.push_back(item);
		y += static_cast<int>(item->height());
	}
	bindingsList->setSize(static_cast<float>(WIDTH),
	                      static_cast<float>(y) + 1.0f);

	const int screenH = scenes::PixelScene::uiCamera
	                        ? scenes::PixelScene::uiCamera->height
	                        : watabou::noosa::Game::height;
	resize(WIDTH,
	       std::min(BTN_HEIGHT * 3 + 3 + BindingItem::HEIGHT * static_cast<int>(listItems.size()),
	                screenH - 20));

	spd::Ref<ui::RedButton> btnDefaults = ui::RedButton::create(
	    messages::Messages::get(&WND_KEY_BINDINGS, "default").str(), 9);
	btnDefaults->setOnClick([this]() {
		// Controller defaults are not ported (no controller bindings): the
		// keyboard defaults are SPDAction::getDefaults() either way.
		changedBindings = spd::LinkedHashMap<int, watabou::input::GameAction>(
		    SPDAction::getDefaults());
		for (const spd::Ref<BindingItem>& i : listItems) {
			int key1 = 0;
			int key2 = 0;
			int key3 = 0;
			for (const int k : changedBindings.keySet()) {
				if (changedBindings.get(k) == i->gameAction) {
					if (key1 == 0) key1 = k;
					else if (key2 == 0) key2 = k;
					else key3 = k;
				}
			}
			i->updateBindings(key1, key2, key3);
		}
	});
	btnDefaults->setRect(0.0f,
	                     static_cast<float>(height_ - BTN_HEIGHT * 2 - 1),
	                     static_cast<float>(WIDTH),
	                     static_cast<float>(BTN_HEIGHT));
	add(btnDefaults);

	spd::Ref<ui::RedButton> btnConfirm = ui::RedButton::create(
	    messages::Messages::get(&WND_KEY_BINDINGS, "confirm").str(), 9);
	btnConfirm->setOnClick([this]() {
		// Java: KeyBindings.setAllBindings(changedBindings) (or the
		// controller variant), then SPDAction.saveBindings().
		// setAllBindings/saveBindings are not declared; clear+bind is the
		// same map replacement.
		watabou::input::KeyBindings::clearBindings();
		for (const auto& entry : changedBindings) {
			watabou::input::KeyBindings::bind(entry.key, entry.value);
		}
		// SPDAction::saveBindings() is not ported (no keybinds.dat): the
		// in-memory KeyBindings map is updated, the file is not.
		hide();
	});
	btnConfirm->setRect(0.0f, static_cast<float>(height_ - BTN_HEIGHT),
	                    static_cast<float>(WIDTH) / 2.0f,
	                    static_cast<float>(BTN_HEIGHT));
	add(btnConfirm);

	spd::Ref<ui::RedButton> btnCancel = ui::RedButton::create(
	    messages::Messages::get(&WND_KEY_BINDINGS, "cancel").str(), 9);
	btnCancel->setOnClick([this]() { hide(); });
	btnCancel->setRect(static_cast<float>(WIDTH) / 2.0f + 1.0f,
	                   static_cast<float>(height_ - BTN_HEIGHT),
	                   static_cast<float>(WIDTH) / 2.0f - 1.0f,
	                   static_cast<float>(BTN_HEIGHT));
	add(btnCancel);

	scrollingList->setRect(0.0f, static_cast<float>(BTN_HEIGHT) + 1.0f,
	                       static_cast<float>(WIDTH),
	                       btnDefaults->top() -
	                           static_cast<float>(BTN_HEIGHT) - 1.0f);
}

void WndKeyBindings::offset(int xOffset, int yOffset) {
	ui::Window::offset(xOffset, yOffset);
	// Java: bindingsList.setPos(bindingsList.left(), bindingsList.top()) --
	// calls layout.
	bindingsList->setPos(bindingsList->left(), bindingsList->top());
}

void WndKeyBindings::onBackPressed() {
	// Do nothing: avoids accidental back presses which would lose progress.
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
