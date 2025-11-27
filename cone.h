#ifndef CONE_H
#define CONE_H

#include <cmath>
#include <memory>

#include "aabb.h"
#include "hittable.h"
#include "material.h"
#include "rtweekend.h"

class cone : public hittable {
  public:
    cone(point3 apex, point3 base_center, double base_radius, std::shared_ptr<material> m)
        : apex(apex), base_center(base_center), radius(base_radius), mat_ptr(std::move(m)) {
        axis = base_center - apex;
        height = axis.length();
        axis_dir = axis / height;
        k = radius / height;
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        // Transform ray into cone space where apex at origin and axis aligned with +y (using axis_dir as y)
        // We construct orthonormal basis (u,v,w) with w=axis_dir
        vec3 w = axis_dir;
        vec3 a = (std::fabs(w.x()) > 0.9) ? vec3(0,1,0) : vec3(1,0,0);
        vec3 u = unit_vector(cross(a, w));
        vec3 v = cross(w, u);

        auto to_local = [&](const vec3& p) {
            vec3 d = p - apex;
            return vec3(dot(d, u), dot(d, w), dot(d, v));
        };

        vec3 ro = to_local(r.origin());
        vec3 rd = vec3(dot(r.direction(), u), dot(r.direction(), w), dot(r.direction(), v));

        // Cone equation: x^2 + z^2 = (k^2) * y^2, with y in [0, height]
        double a_c = rd.x()*rd.x() + rd.z()*rd.z() - k*k*rd.y()*rd.y();
        double b_c = 2*(ro.x()*rd.x() + ro.z()*rd.z() - k*k*ro.y()*rd.y());
        double c_c = ro.x()*ro.x() + ro.z()*ro.z() - k*k*ro.y()*ro.y();

        double discr = b_c*b_c - 4*a_c*c_c;
        double t_cone = infinity;
        bool hit_cone = false;

        if (discr >= 0 && std::fabs(a_c) > 1e-8) {
            double sqrt_d = std::sqrt(discr);
            double t0 = (-b_c - sqrt_d) / (2*a_c);
            double t1 = (-b_c + sqrt_d) / (2*a_c);
            if (t0 > t_min && t0 < t_max) t_cone = t0;
            else if (t1 > t_min && t1 < t_max) t_cone = t1;

            if (t_cone < infinity) {
                double y = ro.y() + t_cone * rd.y();
                if (y >= 0 && y <= height) hit_cone = true;
            }
        }

        // Cap intersection (disk at base)
        double t_cap = infinity;
        bool hit_cap = false;
        if (std::fabs(rd.y()) > 1e-8) {
            double t = (height - ro.y()) / rd.y();
            if (t > t_min && t < t_max) {
                vec3 p = ro + t * rd;
                if (p.x()*p.x() + p.z()*p.z() <= radius*radius) {
                    t_cap = t;
                    hit_cap = true;
                }
            }
        }

        double t = t_cone;
        bool is_cap = false;
        if (hit_cap && t_cap < t) {
            t = t_cap;
            is_cap = true;
        }
        if (!hit_cone && !hit_cap) return false;
        if (t < t_min || t > t_max) return false;

        vec3 p_local = ro + t * rd;
        point3 p_world = apex + p_local.x()*u + p_local.y()*w + p_local.z()*v;
        vec3 normal_local;

        if (is_cap) {
            normal_local = vec3(0, 1, 0);
        } else {
            // Normal from gradient: (x, -k^2 y, z)
            normal_local = vec3(p_local.x(), -k*k*p_local.y(), p_local.z());
        }

        vec3 normal_world = unit_vector(normal_local.x()*u + normal_local.y()*w + normal_local.z()*v);

        rec.t = t;
        rec.p = p_world;
        rec.set_face_normal(r, normal_world);
        // Simple cylindrical UV around axis
        double phi = std::atan2(p_local.z(), p_local.x());
        double u_tex = (phi + pi) / (2*pi);
        double v_tex = p_local.y() / height;
        rec.u = u_tex;
        rec.v = v_tex;
        rec.mat_ptr = mat_ptr;
        return true;
    }

    bool bounding_box(double time0, double time1, aabb& output_box) const override {
        (void)time0; (void)time1;
        point3 p0 = apex;
        point3 p1 = base_center;
        vec3 rad(radius, radius, radius);
        point3 small(fmin(p0.x(), p1.x()) - radius, fmin(p0.y(), p1.y()), fmin(p0.z(), p1.z()) - radius);
        point3 big  (fmax(p0.x(), p1.x()) + radius, fmax(p0.y(), p1.y()), fmax(p0.z(), p1.z()) + radius);
        output_box = aabb(small, big);
        return true;
    }

  private:
    point3 apex;
    point3 base_center;
    double radius;
    double height;
    vec3 axis;
    vec3 axis_dir;
    double k; // radius/height
    std::shared_ptr<material> mat_ptr;
};

#endif

