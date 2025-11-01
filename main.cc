#include "color.h"
#include "ray.h"
#include "vec3.h"
#include "hittable_list.h"
#include "sphere.h"
#include "camera.h"
#include "material.h"

#include <iostream>
#include <fstream>
#include <cmath>
#include <memory>

int main() {
    // World
    hittable_list world;
    auto material_ground = std::make_shared<lambertian>(color(0.8, 0.8, 0.0));
    auto material_center = std::make_shared<dielectric>(1.5);
    auto material_left   = std::make_shared<lambertian>(color(0.4, 0.2, 0.1));
    auto material_right  = std::make_shared<metal>(color(0.9, 0.9, 0.9), 0.0);

    world.add(std::make_shared<sphere>(point3(0,-100.5,-1), 100, material_ground));
    world.add(std::make_shared<sphere>(point3(0,0,-1), 0.5, material_center));
    world.add(std::make_shared<sphere>(point3(-1,0,-1), 0.5, material_left));
    world.add(std::make_shared<sphere>(point3(1,0,-1), 0.5, material_right));

    // Camera
    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 400;
    cam.vfov = 20;
    cam.lookfrom = point3(3,3,2);
    cam.lookat = point3(0,0,-1);
    cam.vup = vec3(0,1,0);
    cam.focus_dist = (cam.lookfrom - cam.lookat).length();
    cam.defocus_angle = 0.6; // approximate to aperture 2.0 with focal distance 3.6

    // Render
    std::ofstream out_file("output.ppm", std::ios::out | std::ios::trunc);
    if (!out_file) {
        std::cerr << "Could not open output.ppm for writing\n";
        return 1;
    }

    cam.render(world, out_file);
    return 0;
}