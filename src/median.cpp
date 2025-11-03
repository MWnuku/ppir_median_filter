#include "median.h"
#include <stdexcept>
#include <string>

void median_filter_serial(const Image& src, Image& dst, int k, Padding pad);
void median_filter_openmp(const Image& src, Image& dst, int k, Padding pad);

void median_filter(const Image& src, Image& dst, int k, Backend backend, Padding padding) {
    if (k != 3 && k != 5) {
        throw std::runtime_error("Only kernel sizes 3 and 5 are supported");
    }
    if (src.w <= 0 || src.h <= 0 || (src.channels != 1 && src.channels != 3) || src.data.size() != (size_t)src.w*src.h*src.channels) {
        throw std::runtime_error("Invalid source image");
    }
    switch (backend) {
        case Backend::Serial:
            median_filter_serial(src, dst, k, padding);
            break;
        case Backend::OpenMP:
        #ifdef HAVE_OPENMP
            median_filter_openmp(src, dst, k, padding);
            break;
        #else
            median_filter_serial(src, dst, k, padding);
            break;
        #endif
        default:
            throw std::runtime_error("Unsupported backend");
    }
}
