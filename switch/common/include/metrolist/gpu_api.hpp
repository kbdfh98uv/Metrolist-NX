#pragma once

// Deko3D and Drako3D intentionally expose the same public Dk* / dk* API.
// Select the correct SDK at compile time; never route through OpenGL.
#if defined(METROLIST_SWITCH2)
#include <drako3d.h>
#elif defined(METROLIST_SWITCH1)
#include <deko3d.h>
#else
#error "Define exactly one of METROLIST_SWITCH1 or METROLIST_SWITCH2"
#endif
