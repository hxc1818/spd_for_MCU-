// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// Guidebook (SPN v4.0.3), implementation. Guidebook.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/Guidebook.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"

// The root journal package (this file lives in items::journal, whose own
// `journal` name would shadow it).
namespace rootJournal =
    spd::game::com::shatteredpixel::shatteredpixeldungeon::journal;
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/GameLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace journal {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.Guidebook";

// Java: Messages.get(Hero.class, ...) resolves against the Hero class. Hero
// declares no messageClass() seam, so the descriptor is repeated here (the
// WndWandmaker pattern); you_now_have lives under actors.hero.hero.
const messages::MessageClass HERO_MESSAGES = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", nullptr};

// Java: Messages.get(GameScene.class, ...). GameScene is not a Bundlable and
// has no messageClass of its own, so the chain is built here: its keys live
// under scenes.gamescene.
const messages::MessageClass* gameSceneMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kGameSceneClass{
		"com.shatteredpixel.shatteredpixeldungeon.scenes.GameScene",
		&kObjectClass};
	return &kGameSceneClass;
}

}  // namespace

// Java's instance initialiser (:41-43): image = ItemSpriteSheet.MASTERY, an
// unported asset id (see the header).
Guidebook::Guidebook() {
	image_ = sprites::ItemSpriteSheet::MASTERY;
}

// Java (:45-68).
bool Guidebook::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Guidebook::doPickUp: hero is null (Java NPE'd at "
			"hero.spendAndNext, Guidebook.java:66)");
	}

	// Java (:47-53): mark seven guide pages found.
	rootJournal::Document::findPage(rootJournal::Document::ADVENTURERS_GUIDE, rootJournal::Document::GUIDE_INTRO);
	rootJournal::Document::findPage(rootJournal::Document::ADVENTURERS_GUIDE, rootJournal::Document::GUIDE_EXAMINING);
	rootJournal::Document::findPage(rootJournal::Document::ADVENTURERS_GUIDE, rootJournal::Document::GUIDE_SURPRISE_ATKS);
	rootJournal::Document::findPage(rootJournal::Document::ADVENTURERS_GUIDE, rootJournal::Document::GUIDE_IDING);
	rootJournal::Document::findPage(rootJournal::Document::ADVENTURERS_GUIDE, rootJournal::Document::GUIDE_FOOD);
	rootJournal::Document::findPage(rootJournal::Document::ADVENTURERS_GUIDE, rootJournal::Document::GUIDE_ALCHEMY);
	rootJournal::Document::findPage(rootJournal::Document::ADVENTURERS_GUIDE, rootJournal::Document::GUIDE_DIEING);

	// Java: GameScene.pickUpJournal(this, pos);
	scenes::GameScene::pickUpJournal(selfRef(), pos);

	// We do this here so the pickup message appears before the tutorial text.
	ui::GameLog::wipe();
	utils::GLog::i(messages::Messages::capitalize(
		messages::Messages::get(&HERO_MESSAGES, "you_now_have", name())));
	if (SPDSettings::interfaceSize() == 0) {
		utils::GLog::p(messages::Messages::get(
			gameSceneMessageClass(), "tutorial_guidebook_mobile"));
	} else {
		utils::GLog::p(messages::Messages::get(
			gameSceneMessageClass(), "tutorial_guidebook_desktop",
			spd::String(watabou::input::KeyBindings::getKeyName(
				watabou::input::KeyBindings::getFirstKeyForAction(
					SPDAction::JOURNAL(),
					watabou::input::ControllerHandler::
						isControllerConnected()))
				            .c_str())));
	}

	// Java: GameScene.flashForDocument(Document.ADVENTURERS_GUIDE,
	//                                 Document.GUIDE_INTRO);
	scenes::GameScene::flashForDocument(rootJournal::Document::ADVENTURERS_GUIDE,
	                                   rootJournal::Document::GUIDE_INTRO);

	// Java: Sample.INSTANCE.play( Assets.Sounds.ITEM );
	watabou::noosa::Sample::instance().play(Assets::Sounds::ITEM);

	hero->spendAndNext(pickupDelay());
	return true;
}

// Java (:70-73).
bool Guidebook::isUpgradable() {
	return false;
}

// Java (:75-78).
bool Guidebook::isIdentified() {
	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Guidebook::javaClassName() const {
	return kName;
}

const messages::MessageClass* Guidebook::staticMessageClass() {
	static const messages::MessageClass kGuidebookClass{
		kName, Item::staticMessageClass()};
	return &kGuidebookClass;
}

const messages::MessageClass* Guidebook::messageClass() const {
	return staticMessageClass();
}

bool Guidebook::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredGuidebook = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.Guidebook",
	Guidebook);

}  // namespace

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
