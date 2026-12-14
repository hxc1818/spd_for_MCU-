// SPD C++17 port -- naming bridge for the noosa foundation batch.
//
// SPD 4.0.3's noosa does not have classes called Element, Actor, Screen or
// TouchArea. They exist in older noosa revisions (TouchArea was renamed
// PointerArea in the v0.7.4 input refactor) or in the brief that requested
// this batch. Rather than invent parallel hierarchies, this header aliases the
// names onto the real 4.0.3 classes so call sites can use whichever spelling
// they were written against:
//
//   Element   -> Gizmo      the base "thing that lives in a Group"
//                            (exists/alive/active/visible + parent)
//   Screen    -> Scene      a game screen; SPD's PixelScene extends Scene
//   TouchArea -> PointerArea  the touch/mouse hit area
//   Actor     -> MovieClip  an animated visual in a scene. NOTE: SPD's
//                            turn-scheduler Actor is a different class in
//                            spd::game::com::shatteredpixel::...::actors.
//
// Aliases are type synonyms: no extra vtable, no RTTI, no behaviour change.
#pragma once

#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/Scene.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

using Element = Gizmo;
using Screen = Scene;
using TouchArea = PointerArea;
using Actor = MovieClip;

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
