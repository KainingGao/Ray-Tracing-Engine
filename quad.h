#ifndef QUAD_H
#define QUAD_H

#include <memory>

#include "aabb.h"
#include "hittable.h"
#include "material.h"
#include "rtweekend.h"
#include "vec3.h"

class quad : public hittable {
  public:
    quad(const point3& Q, const vec3& u, const vec3& v, std::shared_ptr<material> mat)
        : q(Q), u(u), v(v), mat_ptr(std::move(mat)) {
        auto n = cross(u, v);
        normal = unit_vector(n);
        D = dot(normal, q);
        w = n / dot(n, n);
        set_bounding_box();
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        auto denom = dot(normal, r.direction());
        if (std::fabs(denom) < 1e-8) return false;

        auto t = (D - dot(normal, r.origin())) / denom;
        if (t < t_min || t > t_max) return false;

        auto p = r.at(t);
        vec3 planar = p - q;
        auto alpha = dot(w, cross(planar, v));
        auto beta  = dot(w, cross(u, planar));

        if (!is_inside(alpha, beta)) return false;

        rec.t = t;
        rec.p = p;
        rec.u = alpha;
        rec.v = beta;
        rec.set_face_normal(r, normal);
        rec.mat_ptr = mat_ptr;
        return true;
    }

    bool bounding_box(double time0, double time1, aabb& output_box) const override {
        (void)time0; (void)time1;
        output_box = bbox;
        return true;
    }

  private:
    point3 q;
    vec3 u, v;
    vec3 w;
    std::shared_ptr<material> mat_ptr;
    aabb bbox;
    vec3 normal;
    double D;

    void set_bounding_box() {
        auto p0 = q;
        auto p1 = q + u;
        auto p2 = q + v;
        auto p3 = q + u + v;
        point3 small(fmin(fmin(p0.x(), p1.x()), fmin(p2.x(), p3.x())),
                     fmin(fmin(p0.y(), p1.y()), fmin(p2.y(), p3.y())),
                     fmin(fmin(p0.z(), p1.z()), fmin(p2.z(), p3.z())));
        point3 big(fmax(fmax(p0.x(), p1.x()), fmax(p2.x(), p3.x())),
                   fmax(fmax(p0.y(), p1.y()), fmax(p2.y(), p3.y())),
                   fmax(fmax(p0.z(), p1.z()), fmax(p2.z(), p3.z())));
        // Pad the box a bit to avoid zero-size
        auto delta = vec3(0.0001, 0.0001, 0.0001);
        bbox = aabb(small - delta, big + delta);
    }

    bool is_inside(double a, double b) const {
        return a >= 0 && a <= 1 && b >= 0 && b <= 1;
    }
};

#endif

