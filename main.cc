#include "color.h"
#include "ray.h"
#include "vec3.h"
#include "hittable_list.h"
#include "sphere.h"
#include "camera.h"

#include <iostream>
#include <fstream>
#include <cmath>
#include <memory>

int main() {
    // World
    hittable_list world;
    world.add(std::make_shared<sphere>(point3(0,0,-1), 0.5));
    world.add(std::make_shared<sphere>(point3(0,-100.5,-1), 100));

    // Camera
    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 400;

    // Render
    std::ofstream out_file("output.ppm", std::ios::out | std::ios::trunc);
    if (!out_file) {
        std::cerr << "Could not open output.ppm for writing\n";
        return 1;
    }

    cam.render(world, out_file);
    return 0;
}