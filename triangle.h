#ifndef TRIANGLE_H
#define TRIANGLE_H

#include <algorithm>
#include <array>
#include <memory>

#include "aabb.h"
#include "hittable.h"
#include "material.h"
#include "vec3.h"

class triangle : public hittable {
  public:
    triangle(const point3& a, const point3& b, const point3& c,
             std::shared_ptr<material> m,
             const std::array<vec3,3>& uvs = {})
        : v0(a), v1(b), v2(c), mat_ptr(std::move(m)), vt(uvs) {
        normal = unit_vector(cross(v1 - v0, v2 - v0));
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        const double EPS = 1e-8;
        vec3 edge1 = v1 - v0;
        vec3 edge2 = v2 - v0;
        vec3 h = cross(r.direction(), edge2);
        double a = dot(edge1, h);
        if (std::fabs(a) < EPS) return false; // Parallel
        double f = 1.0 / a;
        vec3 s = r.origin() - v0;
        double u = f * dot(s, h);
        if (u < 0.0 || u > 1.0) return false;
        vec3 q = cross(s, edge1);
        double v = f * dot(r.direction(), q);
        if (v < 0.0 || u + v > 1.0) return false;
        double t = f * dot(edge2, q);
        if (t < t_min || t > t_max) return false;

        rec.t = t;
        rec.p = r.at(t);
        rec.set_face_normal(r, normal);
        rec.u = vt[0].x() * (1 - u - v) + vt[1].x() * u + vt[2].x() * v;
        rec.v = vt[0].y() * (1 - u - v) + vt[1].y() * u + vt[2].y() * v;
        rec.mat_ptr = mat_ptr;
        return true;
    }

    bool bounding_box(double time0, double time1, aabb& output_box) const override {
        (void)time0; (void)time1;
        point3 small(std::fmin(v0.x(), std::fmin(v1.x(), v2.x())),
                     std::fmin(v0.y(), std::fmin(v1.y(), v2.y())),
                     std::fmin(v0.z(), std::fmin(v1.z(), v2.z())));
        point3 big(std::fmax(v0.x(), std::fmax(v1.x(), v2.x())),
                   std::fmax(v0.y(), std::fmax(v1.y(), v2.y())),
                   std::fmax(v0.z(), std::fmax(v1.z(), v2.z())));
        // Expand a tiny epsilon to avoid zero-thickness boxes
        const double eps = 1e-4;
        output_box = aabb(small - vec3(eps, eps, eps), big + vec3(eps, eps, eps));
        return true;
    }

  private:
    point3 v0, v1, v2;
    vec3 normal;
    std::shared_ptr<material> mat_ptr;
    std::array<vec3,3> vt{vec3(0,0,0), vec3(1,0,0), vec3(0,1,0)};
};

#endif

