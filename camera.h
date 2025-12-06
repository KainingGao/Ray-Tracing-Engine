#ifndef CAMERA_H
#define CAMERA_H

#include "color.h"
#include "hittable.h"
#include "ray.h"
#include "rtweekend.h"
#include "vec3.h"

#include <cmath>
#include <iostream>
#include <limits>

inline color ray_color(const ray& r, const hittable& world, int depth, bool use_background, const color& background) {
    if (depth <= 0) return color(0, 0, 0);

    hit_record rec;
    if (world.hit(r, 0.001, std::numeric_limits<double>::infinity(), rec)) {
        ray scattered;
        color attenuation;
        color emitted = rec.mat_ptr ? rec.mat_ptr->emitted(rec.u, rec.v, rec.p) : color(0,0,0);

        if (rec.mat_ptr && rec.mat_ptr->scatter(r, rec, attenuation, scattered)) {
            return emitted + attenuation * ray_color(scattered, world, depth - 1, use_background, background);
        }
        return emitted;
    }

    if (use_background) {
        vec3 unit_direction = unit_vector(r.direction());
        auto t = 0.5*(unit_direction.y() + 1.0);
        return (1.0-t)*color(1.0, 1.0, 1.0) + t*background;
    }
    return color(0,0,0);
}

class camera {
  public:
    double aspect_ratio = 16.0 / 9.0;
    int image_width = 400;
    int samples_per_pixel = 100;
    int max_depth = 50;
    double vfov = 90;
    point3 lookfrom = point3(0,0,0);
    point3 lookat   = point3(0,0,-1);
    vec3 vup        = vec3(0,1,0);
    double defocus_angle = 0.0; // aperture angle in degrees
    double focus_dist = 1.0;
    double time0 = 0.0; // shutter open time
    double time1 = 1.0; // shutter close time
    // Adaptive sampling (optional)
    bool adaptive_sampling = false;
    int min_samples = 10;
    double variance_threshold = 1e-3;
    bool use_background = true;
    color background = color(0.5, 0.7, 1.0);

    void render(const hittable& world, std::ostream& out) {
        initialize();

        out << "P3\n" << image_width << " " << image_height << "\n255\n";

        for (int j = 0; j < image_height; j++) {
            std::clog << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
            for (int i = 0; i < image_width; i++) {
                color pixel_color(0, 0, 0);
                color sum_sq(0, 0, 0);
                int used_samples = samples_per_pixel;

                for (int s = 0; s < samples_per_pixel; s++) {
                    ray r = get_ray(i, j);
                    color c = ray_color(r, world, max_depth, use_background, background);
                    pixel_color += c;
                    sum_sq += c * c;

                    if (adaptive_sampling && s + 1 >= min_samples) {
                        double n = static_cast<double>(s + 1);
                        color mean = pixel_color / n;
                        color mean_sq = sum_sq / n;
                        color var = mean_sq - mean * mean;
                        double max_var = std::max(var.x(), std::max(var.y(), var.z()));
                        if (max_var < variance_threshold) {
                            used_samples = s + 1;
                            break;
                        }
                    }
                }
                write_color(out, pixel_color, used_samples);
            }
        }

        std::clog << "\rDone.                 \n";
    }

  private:
    int image_height;
    point3 center;
    point3 pixel00_loc;
    vec3 pixel_delta_u;
    vec3 pixel_delta_v;
    vec3 u, v, w;
    vec3 defocus_disk_u;
    vec3 defocus_disk_v;

    void initialize() {
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;

        center = lookfrom;

        // Camera geometry
        auto theta = degrees_to_radians(vfov);
        auto h = std::tan(theta/2);
        auto viewport_height = 2.0 * h * focus_dist;
        auto viewport_width = viewport_height * (double(image_width)/image_height);

        w = unit_vector(lookfrom - lookat);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        auto viewport_u = viewport_width * u;
        auto viewport_v = viewport_height * -v;

        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        auto viewport_upper_left = center - (focus_dist * w) - viewport_u/2 - viewport_v/2;
        pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

        auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = defocus_radius * u;
        defocus_disk_v = defocus_radius * v;
    }

    ray get_ray(int i, int j) const {
        auto offset = sample_square();
        auto pixel_sample = pixel00_loc
                            + ((i + offset.x()) * pixel_delta_u)
                            + ((j + offset.y()) * pixel_delta_v);

        auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
        auto ray_direction = pixel_sample - ray_origin;
        auto ray_time = random_double(time0, time1);
        return ray(ray_origin, ray_direction, ray_time);
    }

    vec3 sample_square() const {
        // Returns a random offset in [0,1) for both pixel axes.
        return vec3(random_double(), random_double(), 0);
    }

    point3 defocus_disk_sample() const {
        auto p = random_in_unit_disk();
        return center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
    }
};

#endif

