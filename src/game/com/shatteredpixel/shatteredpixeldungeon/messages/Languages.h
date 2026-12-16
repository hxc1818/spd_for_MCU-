// SPD-MCU -- com.shatteredpixel.shatteredpixeldungeon.messages.Languages
// (SPN v4.0.3): NOT PORTED -- documented refusal.
//
// The Java class is a 30-constant enum carrying, per language, a native name,
// a locale code, a review status and the reviewer/translator credit lists,
// plus matchLocale/matchCode/requiresSmoothFont helpers. The C++ port bakes
// English messages only (messages_data.generated.cpp is the English bundle)
// and has no language switching: Messages exposes a language seam, but no
// translated bundles exist and nothing selects a language.
//
// Porting the enum now would be dead data at best and a fake at worst: a
// matchCode() that can only ever return ENGLISH would look like language
// support without being it. Per the project policy (loud refusal over a fake
// port) the class is deliberately absent; any future language switching must
// port Languages.java together with the message bundles and the settings UI.
#pragma once

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace messages {

// Intentionally empty: see the file comment.

}  // namespace messages
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
