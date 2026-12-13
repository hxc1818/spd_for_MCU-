// SPD-MCU -- miniz export shim.
//
// miniz's amalgamated `miniz.h` does `#include "miniz_export.h"` to obtain the
// MINIZ_EXPORT decoration used by the library build (DLL import/export on
// Windows). We compile miniz statically into spd_miniz, so the macro is empty.
// Providing this three-line header is cheaper and more honest than patching the
// vendored source. See README.md in this directory for provenance.
#ifndef SPD_THIRD_PARTY_MINIZ_EXPORT_H
#define SPD_THIRD_PARTY_MINIZ_EXPORT_H

#ifndef MINIZ_EXPORT
#define MINIZ_EXPORT
#endif

#endif  // SPD_THIRD_PARTY_MINIZ_EXPORT_H
