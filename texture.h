#ifndef TEXTURE_H
#define TEXTURE_H

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "color.h"
#include "perlin.h"
#include "rtweekend.h"
#include "vec3.h"

class texture {
  public:
    virtual ~texture() = default;
    virtual color value(double u, double v, const point3& p) const = 0;
};

class solid_color : public texture {
  public:
    solid_color() {}
    solid_color(color c) : color_value(c) {}
    solid_color(double red, double green, double blue)
      : solid_color(color(red, green, blue)) {}

    color value(double u, double v, const point3& p) const override {
        (void)u; (void)v; (void)p;
        return color_value;
    }

  private:
    color color_value;
};

class checker_texture : public texture {
  public:
    checker_texture() {}
    checker_texture(double scale, std::shared_ptr<texture> t0, std::shared_ptr<texture> t1)
        : inv_scale(1.0 / scale), even(t0), odd(t1) {}

    color value(double u, double v, const point3& p) const override {
        auto sines = std::sin(inv_scale * p.x()) * std::sin(inv_scale * p.y()) * std::sin(inv_scale * p.z());
        if (sines < 0)
            return odd->value(u, v, p);
        else
            return even->value(u, v, p);
    }

  private:
    double inv_scale;
    std::shared_ptr<texture> even;
    std::shared_ptr<texture> odd;
};

class image_texture : public texture {
  public:
    image_texture() : width(0), height(0), bytes_per_pixel(0) {}
    explicit image_texture(const std::string& filename) {
        load_ppm(filename);
    }

    color value(double u, double v, const point3& p) const override {
        (void)p;
        if (data.empty()) {
            return color(1, 0, 1); // Magenta for missing texture
        }

        u = clamp(u, 0.0, 1.0);
        v = 1.0 - clamp(v, 0.0, 1.0); // Flip V to image coordinates

        int i = static_cast<int>(u * width);
        int j = static_cast<int>(v * height);

        if (i >= width) i = width - 1;
        if (j >= height) j = height - 1;

        const auto color_scale = 1.0 / 255.0;
        const auto idx = (j * width + i) * bytes_per_pixel;
        return color(color_scale * data[idx],
                     color_scale * data[idx + 1],
                     color_scale * data[idx + 2]);
    }

    bool loaded() const { return !data.empty(); }

  private:
    int width;
    int height;
    int bytes_per_pixel;
    std::vector<unsigned char> data;

    void load_ppm(const std::string& filename) {
        std::ifstream in(filename);
        if (!in) return;

        std::string magic;
        in >> magic;
        if (magic != "P3") return;

        in >> width >> height;
        int max_val;
        in >> max_val;
        if (width <= 0 || height <= 0 || max_val <= 0) return;

        bytes_per_pixel = 3;
        data.resize(width * height * bytes_per_pixel);

        for (int j = 0; j < height; ++j) {
            for (int i = 0; i < width; ++i) {
                int r, g, b;
                if (!(in >> r >> g >> b)) {
                    data.clear();
                    return;
                }
                auto idx = (j * width + i) * bytes_per_pixel;
                data[idx]     = static_cast<unsigned char>(r);
                data[idx + 1] = static_cast<unsigned char>(g);
                data[idx + 2] = static_cast<unsigned char>(b);
            }
        }
    }
};

class noise_texture : public texture {
  public:
    noise_texture() : scale(1) {}
    noise_texture(double sc) : scale(sc) {}

    color value(double u, double v, const point3& p) const override {
        (void)u; (void)v;
        return color(1,1,1) * 0.5 * (1 + std::sin(scale * p.z() + 10 * noise.turbulence(p)));
    }

  private:
    perlin noise;
    double scale;
};

#endif

