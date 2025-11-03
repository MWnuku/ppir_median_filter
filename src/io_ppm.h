#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <stdexcept>

struct Image {
    int w = 0;
    int h = 0;
    int channels = 0;
    std::vector<uint8_t> data;
};

Image read_ppm(const std::string& path);

void write_ppm(const std::string& path, const Image& img);
