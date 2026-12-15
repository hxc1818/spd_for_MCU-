// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// TornPage (SPN v4.0.3), implementation. TornPage.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/TornPage.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
TornPage::TornPage() {}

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

	// Java: hero.sprite.showStatusWithIcon(CharSprite.POSITIVE,
	//     Integer.toString(toHeal), FloatingText.HEALING); (:41)
	// CharSprite and FloatingText are unported. A headless hero has no
	// sprite, which is Java's own no-op state; a real sprite refuses.
	if (hero->sprite != nullptr) {
		unportedMethod("TornPage::doEffect(healing text)",
		               "CharSprite and FloatingText");
	}

	// Java (:42): Sample.INSTANCE.play(Assets.Sounds.READ) -- audio only; the
	// sound id is an unported Assets constant.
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
