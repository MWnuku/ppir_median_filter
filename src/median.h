#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "io_ppm.h"

enum class Backend { Serial, OpenMP };
enum class Padding { Replicate, Reflect, Zero };


void median_filter(const Image& src, Image& dst, int k, Backend backend, Padding padding);

inline Backend parse_backend(const std::string& s) {
    if (s == "openmp") return Backend::OpenMP;
    return Backend::Serial;
}
inline Padding parse_padding(const std::string& s) {
    if (s == "reflect") return Padding::Reflect;
    if (s == "zero") return Padding::Zero;
    return Padding::Replicate;
}
