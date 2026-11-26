#pragma once
#include <string>

#include "common/Image.h"

namespace seg {

// Minimal binary PGM (P5) / PPM (P6) reader and writer. Used by the tests and
// handy for debugging; the GUI loads/saves real formats through Qt instead.
bool savePNM(const Image& img, const std::string& path);
bool loadPNM(const std::string& path, Image& out);

}  // namespace seg
