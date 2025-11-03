#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <random>
#include <iostream>

#include "io_ppm.h"
#include "median.h"

static void print_usage(const char* argv0) {
    std::fprintf(stderr,
        "Median filter (serial/OpenMP) for PGM/PPM (P5/P6) images.\n"
        "Usage:\n"
        "  %s input.ppm output.ppm 3|5 serial|openmp [replicate|reflect|zero]\n"
        "  %s --selftest\n"
        "  %s --gen-noisy output.ppm W H noise_prob(0..1) [rgb|gray]\n\n"
        "Notes:\n"
        "  - Backend: pass 'serial' or 'openmp'.\n"
        "  - If the binary was built without OpenMP support, requesting 'openmp' will fall back to 'serial'.\n",
        argv0, argv0, argv0);
}

static bool equal_images(const Image& a, const Image& b) {
    return a.w == b.w && a.h == b.h && a.channels == b.channels && a.data == b.data;
}

static bool check_known_center_impulse() {
    Image src{5,5,1, std::vector<uint8_t>(25, 10)};
    src.data[12] = 255;
    Image out_s, out_o;
    median_filter(src, out_s, 3, Backend::Serial, Padding::Replicate);
    median_filter(src, out_o, 3, Backend::OpenMP, Padding::Replicate);
    if (out_s.data[12] != 10) return false;
    if (!equal_images(out_s, out_o)) return false;
    return true;
}

static bool check_edges_reflect_zero() {
    Image src{3,3,1, std::vector<uint8_t>(9, 5)};
    src.data[0] = 250;
    Image r1, r2, z1, z2;
    median_filter(src, r1, 3, Backend::Serial, Padding::Reflect);
    median_filter(src, r2, 3, Backend::OpenMP, Padding::Reflect);
    if (!equal_images(r1, r2)) return false;
    median_filter(src, z1, 3, Backend::Serial, Padding::Zero);
    median_filter(src, z2, 3, Backend::OpenMP, Padding::Zero);
    if (!equal_images(z1, z2)) return false;
    return true;
}

static bool check_k5_on_noise() {
    std::mt19937 rng(12345);
    std::uniform_real_distribution<float> uf(0.0f, 1.0f);
    Image src{7,7,1, std::vector<uint8_t>(49)};
    for (int y=0; y<7; ++y){
        for (int x=0; x<7; ++x){
            uint8_t v = static_cast<uint8_t>(y*36 + x*2); // gradient-ish
            if (uf(rng) < 0.2f) v = (uf(rng) < 0.5f) ? 0 : 255; // salt & pepper
            src.data[y*7 + x] = v;
        }
    }
    Image s, o;
    median_filter(src, s, 5, Backend::Serial, Padding::Replicate);
    median_filter(src, o, 5, Backend::OpenMP, Padding::Replicate);
    return equal_images(s, o);
}

static int run_selftest() {
    bool ok = true;
    ok = ok && check_known_center_impulse();
    ok = ok && check_edges_reflect_zero();
    ok = ok && check_k5_on_noise();
    std::fprintf(stderr, ok ? "Selftest PASSED\n" : "Selftest FAILED\n");
    return ok ? 0 : 1;
}

static int gen_noisy(const std::string& outPath, int W, int H, double prob, bool rgb) {
    if (W <= 0 || H <= 0) { std::fprintf(stderr, "Bad dimensions\n"); return 2; }
    if (prob < 0.0 || prob > 1.0) { std::fprintf(stderr, "Bad noise probability\n"); return 2; }
    std::mt19937 rng(1337);
    std::uniform_real_distribution<double> uf(0.0, 1.0);
    Image img; img.w = W; img.h = H; img.channels = rgb ? 3 : 1; img.data.resize((size_t)W*H*img.channels);
    for (int y=0; y<H; ++y) {
        for (int x=0; x<W; ++x) {
            if (rgb) {
                uint8_t r = (uint8_t)((x * 255) / std::max(1, W-1));
                uint8_t g = (uint8_t)((y * 255) / std::max(1, H-1));
                uint8_t b = (uint8_t)(((x+y) * 255) / std::max(1, W+H-2));
                uint8_t px[3] = {r,g,b};
                for (int c=0; c<3; ++c) {
                    if (uf(rng) < prob) px[c] = (uf(rng) < 0.5) ? 0 : 255;
                }
                size_t id = ((size_t)y*W + x)*3;
                img.data[id+0] = px[0]; img.data[id+1] = px[1]; img.data[id+2] = px[2];
            } else {
                uint8_t v = (uint8_t)((x * 255) / std::max(1, W-1));
                if (uf(rng) < prob) v = (uf(rng) < 0.5) ? 0 : 255;
                img.data[(size_t)y*W + x] = v;
            }
        }
    }
    try {
        write_ppm(outPath, img);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "write failed: %s\n", e.what());
        return 3;
    }
    std::fprintf(stderr, "Generated %s (%dx%d, %s) with noise p=%.3f\n", outPath.c_str(), W, H, rgb?"RGB":"gray", prob);
    return 0;
}

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == std::string("--selftest")) {
        return run_selftest();
    }
    if (argc >= 6 && std::string(argv[1]) == std::string("--gen-noisy")) {
        const std::string outPath = argv[2];
        int W = std::stoi(argv[3]);
        int H = std::stoi(argv[4]);
        double p = std::stod(argv[5]);
        bool rgb = (argc >= 7) ? (std::string(argv[6]) == "rgb") : true;
        return gen_noisy(outPath, W, H, p, rgb);
    }

    if (argc < 5) {
        print_usage(argv[0]);
        return 1;
    }
    std::string inPath = argv[1];
    std::string outPath = argv[2];
    int k = std::stoi(argv[3]);
    std::string bstr = argv[4];
    std::string pstr = (argc >= 6) ? argv[5] : std::string("replicate");

    if (!(k == 3 || k == 5)) {
        std::fprintf(stderr, "Only kernel sizes 3 or 5 are supported.\n");
        return 2;
    }

    Backend backend = parse_backend(bstr);
    Padding pad = parse_padding(pstr);

    bool haveOmp = false;
    #ifdef HAVE_OPENMP
        haveOmp = true;
    #endif
    Backend effective = backend;
    if (backend == Backend::OpenMP && !haveOmp) {
        std::fprintf(stderr, "Warning: OpenMP requested but the binary was built without OpenMP; falling back to serial.\n");
        effective = Backend::Serial;
    }
    std::fprintf(stderr, "Using backend: %s (OpenMP %s). Padding: %s. Kernel: %d.\n",
                  (effective == Backend::OpenMP ? "openmp" : "serial"),
                  (haveOmp ? "enabled" : "not available"),
                  (pad == Padding::Replicate ? "replicate" : (pad == Padding::Reflect ? "reflect" : "zero")),
                  k);

    try {
        Image src = read_ppm(inPath);
        Image dst;
        median_filter(src, dst, k, effective, pad);
        write_ppm(outPath, dst);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Error: %s\n", e.what());
        return 3;
    }
    return 0;
}
