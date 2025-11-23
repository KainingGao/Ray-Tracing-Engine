#include "color.h"
#include "ray.h"
#include "vec3.h"
#include "hittable_list.h"
#include "sphere.h"
#include "camera.h"
#include "material.h"
#include "moving_sphere.h"
#include "texture.h"
#include "bvh.h"
#include "triangle.h"
#include "obj_loader.h"
#include "quad.h"
#include "rtweekend.h"

#include <iostream>
#include <fstream>
#include <cmath>
#include <memory>

hittable_list random_scene() {
    hittable_list world;

    auto checker = std::make_shared<checker_texture>(0.32,
                    std::make_shared<solid_color>(color(0.2, 0.3, 0.1)),
                    std::make_shared<solid_color>(color(0.9, 0.9, 0.9)));
    auto ground_material = std::make_shared<lambertian>(checker);
    world.add(std::make_shared<sphere>(point3(0,-1000,0), 1000, ground_material));

    for (int a = -11; a < 11; a++) {
        for (int b = -11; b < 11; b++) {
            auto choose_mat = random_double();
            point3 center(a + 0.9*random_double(), 0.2, b + 0.9*random_double());

            if ((center - point3(4, 0.2, 0)).length() > 0.9) {
                std::shared_ptr<material> sphere_material;

                if (choose_mat < 0.8) {
                    // diffuse
                    auto albedo = color::random() * color::random();
                    auto center2 = center + vec3(0, random_double(0, 0.5), 0);
                    sphere_material = std::make_shared<lambertian>(albedo);
                    world.add(std::make_shared<moving_sphere>(center, center2, 0.0, 1.0, 0.2, sphere_material));
                } else if (choose_mat < 0.95) {
                    // metal
                    auto albedo = color::random(0.5, 1);
                    auto fuzz = random_double(0, 0.5);
                    sphere_material = std::make_shared<metal>(albedo, fuzz);
                    world.add(std::make_shared<sphere>(center, 0.2, sphere_material));
                } else {
                    // glass
                    sphere_material = std::make_shared<dielectric>(1.5);
                    world.add(std::make_shared<sphere>(center, 0.2, sphere_material));
                }
            }
        }
    }

    auto material1 = std::make_shared<dielectric>(1.5);
    world.add(std::make_shared<sphere>(point3(0, 1, 0), 1.0, material1));

    auto earth_tex = std::make_shared<image_texture>("earth.ppm");
    auto noise_tex = std::make_shared<noise_texture>(4.0);

    std::shared_ptr<material> material2 = earth_tex->loaded()
        ? std::make_shared<lambertian>(earth_tex)
        : std::make_shared<lambertian>(noise_tex);
    world.add(std::make_shared<sphere>(point3(-4, 1, 0), 1.0, material2));

    auto material3 = std::make_shared<metal>(color(0.7, 0.6, 0.5), 0.0);
    world.add(std::make_shared<sphere>(point3(4, 1, 0), 1.0, material3));

    // Light sources
    auto light = std::make_shared<diffuse_light>(color(7, 7, 7));
    world.add(std::make_shared<sphere>(point3(0, 7, 0), 2.0, light));

    // Overhead area light quad
    auto area_light = std::make_shared<diffuse_light>(color(8, 8, 8));
    world.add(std::make_shared<quad>(point3(-2, 5, -2), vec3(4, 0, 0), vec3(0, 0, 4), area_light));

    // Optional mesh load (OBJ). If file missing, skip quietly.
    auto mesh_material = std::make_shared<lambertian>(color(0.7, 0.7, 0.7));
    hittable_list mesh_list;
    if (load_obj("mesh.obj", mesh_material, mesh_list) && !mesh_list.objects_list().empty()) {
        auto mesh_bvh = std::make_shared<bvh_node>(mesh_list.objects_list(), 0, mesh_list.objects_list().size(), 0.0, 1.0);
        world.add(mesh_bvh);
    }

    return world;
}

int main() {
    // World
    hittable_list world_list = random_scene();
    bvh_node world(world_list.objects_list(), 0, world_list.objects_list().size(), 0.0, 1.0);

    // Camera
    camera cam;
    cam.aspect_ratio = 3.0 / 2.0;
    cam.image_width = 400;
    cam.samples_per_pixel = 100;
    cam.max_depth = 50;
    cam.vfov = 20;
    cam.lookfrom = point3(13,2,3);
    cam.lookat = point3(0,0,0);
    cam.vup = vec3(0,1,0);
    cam.focus_dist = 10.0;
    cam.defocus_angle = 2 * std::atan(0.1 / (2 * cam.focus_dist)) * 180 / pi; // aperture 0.1
    cam.time0 = 0.0;
    cam.time1 = 1.0;

    // Render
    std::ofstream out_file("output.ppm", std::ios::out | std::ios::trunc);
    if (!out_file) {
        std::cerr << "Could not open output.ppm for writing\n";
        return 1;
    }

    cam.render(world, out_file);
    return 0;
}