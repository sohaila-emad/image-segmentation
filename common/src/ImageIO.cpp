#include "common/ImageIO.h"

#include <cctype>
#include <fstream>

namespace seg {

bool savePNM(const Image& img, const std::string& path) {
    if (img.empty() || (img.channels != 1 && img.channels != 3)) return false;
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f << (img.channels == 1 ? "P5" : "P6") << "\n" << img.width << " " << img.height << "\n255\n";
    f.write(reinterpret_cast<const char*>(img.data.data()), std::streamsize(img.data.size()));
    return bool(f);
}

static bool readToken(std::istream& in, std::string& tok) {
    tok.clear();
    char c;
    while (in.get(c)) {
        if (c == '#') {                       // comment until end of line
            while (in.get(c) && c != '\n') {}
            continue;
        }
        if (!std::isspace(static_cast<unsigned char>(c))) { tok.push_back(c); break; }
    }
    while (in.get(c)) {
        if (std::isspace(static_cast<unsigned char>(c))) break;
        tok.push_back(c);
    }
    return !tok.empty();
}

bool loadPNM(const std::string& path, Image& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::string magic, ws, hs, ms;
    if (!readToken(f, magic) || !readToken(f, ws) || !readToken(f, hs) || !readToken(f, ms)) return false;
    int ch = 0;
    if (magic == "P5") ch = 1;
    else if (magic == "P6") ch = 3;
    else return false;
    const int w = std::stoi(ws), h = std::stoi(hs), maxv = std::stoi(ms);
    if (w <= 0 || h <= 0 || maxv != 255) return false;
    Image img(w, h, ch);
    f.read(reinterpret_cast<char*>(img.data.data()), std::streamsize(img.data.size()));
    if (!f) return false;
    out = std::move(img);
    return true;
}

}  // namespace seg
