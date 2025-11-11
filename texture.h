#ifndef TEXTURE_H
#define TEXTURE_H

#include <cmath>
#include <memory>

#include "color.h"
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

#endif

