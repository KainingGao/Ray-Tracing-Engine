#ifndef BOX_H
#define BOX_H

#include <memory>

#include "aabb.h"
#include "hittable.h"
#include "hittable_list.h"
#include "quad.h"
#include "vec3.h"

class box : public hittable {
  public:
    box(const point3& p0, const point3& p1, std::shared_ptr<material> ptr) : box_min(p0), box_max(p1) {
        sides.add(std::make_shared<quad>(point3(p0.x(), p0.y(), p1.z()), vec3(p1.x()-p0.x(), 0, 0), vec3(0, p1.y()-p0.y(), 0), ptr)); // front
        sides.add(std::make_shared<quad>(point3(p1.x(), p0.y(), p0.z()), vec3(p0.x()-p1.x(), 0, 0), vec3(0, p1.y()-p0.y(), 0), ptr)); // back
        sides.add(std::make_shared<quad>(point3(p0.x(), p0.y(), p0.z()), vec3(0, 0, p1.z()-p0.z()), vec3(0, p1.y()-p0.y(), 0), ptr)); // left
        sides.add(std::make_shared<quad>(point3(p1.x(), p0.y(), p1.z()), vec3(0, 0, p0.z()-p1.z()), vec3(0, p1.y()-p0.y(), 0), ptr)); // right
        sides.add(std::make_shared<quad>(point3(p0.x(), p1.y(), p0.z()), vec3(p1.x()-p0.x(), 0, 0), vec3(0, 0, p1.z()-p0.z()), ptr)); // top
        sides.add(std::make_shared<quad>(point3(p0.x(), p0.y(), p1.z()), vec3(p1.x()-p0.x(), 0, 0), vec3(0, 0, p0.z()-p1.z()), ptr)); // bottom
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        return sides.hit(r, t_min, t_max, rec);
    }

    bool bounding_box(double time0, double time1, aabb& output_box) const override {
        (void)time0; (void)time1;
        output_box = aabb(box_min, box_max);
        return true;
    }

  private:
    point3 box_min;
    point3 box_max;
    hittable_list sides;
};

#endif

