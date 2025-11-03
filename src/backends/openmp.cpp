#include "../median.h"
#include <vector>
#include <cstdint>

static inline int clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static inline int reflect_index(int t, int limit) {
    if (t < 0) t = -t - 1;
    if (t >= limit) t = 2*limit - t - 1;
    return clampi(t, 0, limit - 1);
}
static inline uint8_t median_from_hist(const int cnt[256], int half) {
    int acc = 0;
    for (int v = 0; v < 256; ++v) {
        acc += cnt[v];
        if (acc > half) return static_cast<uint8_t>(v);
    }
    return 255;
}

void median_filter_openmp(const Image& src, Image& dst, int k, Padding pad) {
    const int r = k / 2;
    dst = Image{src.w, src.h, src.channels, std::vector<uint8_t>(static_cast<size_t>(src.w) * src.h * src.channels)};
    auto idx = [&](int x, int y, int c){ return (static_cast<size_t>(y) * src.w + x) * src.channels + c; };
    const int half = (k*k) / 2;

    #ifdef HAVE_OPENMP
    #pragma omp parallel for schedule(static)
    #endif
    for (int y = 0; y < src.h; ++y) {
        for (int x = 0; x < src.w; ++x) {
            for (int c = 0; c < src.channels; ++c) {
                int cnt[256];
                for (int i = 0; i < 256; ++i) cnt[i] = 0;

                for (int dy = -r; dy <= r; ++dy) {
                    int yy;
                    if (pad == Padding::Replicate) yy = clampi(y + dy, 0, src.h - 1);
                    else if (pad == Padding::Reflect) yy = reflect_index(y + dy, src.h);
                    else yy = y + dy;

                    for (int dx = -r; dx <= r; ++dx) {
                        int xx;
                        if (pad == Padding::Replicate) xx = clampi(x + dx, 0, src.w - 1);
                        else if (pad == Padding::Reflect) xx = reflect_index(x + dx, src.w);
                        else xx = x + dx;

                        if (pad == Padding::Zero && (xx < 0 || xx >= src.w || yy < 0 || yy >= src.h)) {
                            cnt[0]++;
                        } else {
                            uint8_t v = src.data[idx(xx, yy, c)];
                            cnt[v]++;
                        }
                    }
                }
                dst.data[idx(x, y, c)] = median_from_hist(cnt, half);
            }
        }
    }
}
