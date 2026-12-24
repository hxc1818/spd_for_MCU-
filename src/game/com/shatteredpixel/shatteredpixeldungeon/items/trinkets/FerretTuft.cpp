// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// FerretTuft (SPN v4.0.3), implementation. FerretTuft.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/FerretTuft.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.FerretTuft";

}  // namespace

FerretTuft::FerretTuft() {
	image_ = sprites::ItemSpriteSheet::FERRET_TUFT;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:34-38).
int32_t FerretTuft::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:40-47).
spd::String FerretTuft::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", 100 * (evasionMultiplier(buffedLvl()) - 1.0f)));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat(
			"#.##", 100 * (evasionMultiplier(0) - 1.0f)));
}

// Java (:49-51).
float FerretTuft::evasionMultiplier() {
	return evasionMultiplier(trinketLevel(kName));
}

// Java (:53-59).
float FerretTuft::evasionMultiplier(int32_t level) {
	if (level <= -1) {
		return 1;
	}
	return 1 + 0.125f * (level + 1);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* FerretTuft::javaClassName() const {
	return kName;
}

const messages::MessageClass* FerretTuft::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* FerretTuft::messageClass() const {
	return staticMessageClass();
}

bool FerretTuft::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.FerretTuft",
	FerretTuft);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
