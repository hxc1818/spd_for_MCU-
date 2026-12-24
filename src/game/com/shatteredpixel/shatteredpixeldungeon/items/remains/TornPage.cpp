// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// TornPage (SPN v4.0.3), implementation. TornPage.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/TornPage.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.TornPage";

}  // namespace

// Java's instance initialiser (:33-35): image = ItemSpriteSheet.TORN_PAGE, an
// unported asset id (see the header).
TornPage::TornPage() {
	image_ = sprites::ItemSpriteSheet::TORN_PAGE;
}

// Java (:37-43).
void TornPage::doEffect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TornPage::doEffect: hero is null (Java NPE'd at hero.HT, "
			"TornPage.java:39)");
	}

	// Java (:39-40).
	const int32_t toHeal = spd::Math::round(static_cast<float>(hero->HT) / 10.0f);
	hero->HP = spd::Math::min(hero->HP + toHeal, hero->HT);

	// Java (:41): hero.sprite.showStatusWithIcon(CharSprite.POSITIVE,
	//     Integer.toString(toHeal), FloatingText.HEALING).
	if (hero->sprite != nullptr) {
		hero->sprite->showStatusWithIcon(
			actors::sprites::CharSprite::POSITIVE,
			spd::String(std::to_string(toHeal).c_str()),
			effects::FloatingText::HEALING);
	}

	// Java (:42): Sample.INSTANCE.play(Assets.Sounds.READ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TornPage::javaClassName() const {
	return kName;
}

const messages::MessageClass* TornPage::staticMessageClass() {
	static const messages::MessageClass kTornPageClass{
		kName, RemainsItem::staticMessageClass()};
	return &kTornPageClass;
}

const messages::MessageClass* TornPage::messageClass() const {
	return staticMessageClass();
}

bool TornPage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       RemainsItem::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredTornPage = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.TornPage",
	TornPage);

}  // namespace

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
