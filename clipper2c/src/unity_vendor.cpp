// Unity build translation unit for vendored Clipper2 C++ sources.
// Keep clipper.engine.cpp last so its MSVC x64 math macros (fmin/fmax/nearbyint)
// cannot leak into the other translation units.
#include "../vendor/Clipper2/CPP/Clipper2Lib/src/clipper.offset.cpp"
#include "../vendor/Clipper2/CPP/Clipper2Lib/src/clipper.rectclip.cpp"
#include "../vendor/Clipper2/CPP/Clipper2Lib/src/clipper.engine.cpp"
