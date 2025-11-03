#include "io_ppm.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cctype>

static void skip_ws_and_comments(std::istream &in) {
    while (true) {
        int c = in.peek();
        if (c == '#') {
            std::string line;
            std::getline(in, line);
            continue;
        }
        if (std::isspace(c)) { in.get(); continue; }
        break;
    }
}

static int read_int_token(std::istream &in) {
    skip_ws_and_comments(in);
    std::string tok;
    while (true) {
        int c = in.peek();
        if (c == EOF) break;
        if (std::isspace(c)) break;
        tok.push_back((char)in.get());
    }
    if (tok.empty()) throw std::runtime_error("Unexpected EOF while reading integer token");
    return std::stoi(tok);
}

Image read_ppm(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Failed to open file: " + path);
    }
    char magic[3] = {0,0,0};
    in.read(magic, 2);
    if (!in) throw std::runtime_error("Failed to read magic from file: " + path);
    if (!(magic[0] == 'P' && (magic[1] == '5' || magic[1] == '6'))) {
        throw std::runtime_error("Unsupported format: expected P5 or P6");
    }
    const bool isPPM = (magic[1] == '6');
    int w = read_int_token(in);
    int h = read_int_token(in);
    int maxval = read_int_token(in);
    if (maxval != 255) {
        throw std::runtime_error("Only maxval=255 is supported");
    }
    char ws;
    in.read(&ws, 1);
    if (!in) throw std::runtime_error("Failed to consume single whitespace before pixel data");

    Image img;
    img.w = w; img.h = h; img.channels = isPPM ? 3 : 1;
    size_t bytes = static_cast<size_t>(w) * static_cast<size_t>(h) * static_cast<size_t>(img.channels);
    img.data.resize(bytes);
    in.read(reinterpret_cast<char*>(img.data.data()), bytes);
    if (!in) throw std::runtime_error("Unexpected EOF while reading pixel data");
    return img;
}

void write_ppm(const std::string &path, const Image &img) {
    if (!(img.channels == 1 || img.channels == 3)) {
        throw std::runtime_error("Only 1-channel (PGM) or 3-channel (PPM) images supported for writing");
    }
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Failed to open file for writing: " + path);
    const char magic1 = (img.channels == 3) ? '6' : '5';
    out << 'P' << magic1 << '\n' << img.w << ' ' << img.h << '\n' << 255 << '\n';
    size_t bytes = static_cast<size_t>(img.w) * static_cast<size_t>(img.h) * static_cast<size_t>(img.channels);
    out.write(reinterpret_cast<const char*>(img.data.data()), bytes);
    if (!out) throw std::runtime_error("Failed to write pixel data");
}
