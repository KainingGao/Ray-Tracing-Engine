#include <stdio.h>
#include <stdlib.h>

typedef struct {
    double x;
    double y;
    double z;
} Vec3;

typedef struct {
    double r;
    double g;
    double b;
} Color;

static inline double edge_function(Vec3 a, Vec3 b, Vec3 p) {
    return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
}

static int clamp_to_byte(double v) {
    if (v < 0.0) return 0;
    if (v > 255.0) return 255;
    return (int)(v + 0.5);
}

int main(void) {
    const int image_width = 512;
    const int image_height = 512;

    const char *output_filename = "barrycentric.ppm"; /* per request spelling */

    FILE *file = fopen(output_filename, "w");
    if (!file) {
        fprintf(stderr, "Failed to open output file: %s\n", output_filename);
        return EXIT_FAILURE;
    }

    /* PPM header (ASCII P3) */
    fprintf(file, "P3\n%d %d\n255\n", image_width, image_height);

    /* Define triangle vertices in image space (z kept for future use) */
    Vec3 a = {128.0, 384.0, 0.0};
    Vec3 b = {384.0, 384.0, 0.0};
    Vec3 c = {256.0, 128.0, 0.0};

    /* Per-vertex colors (barycentric-interpolated) */
    Color ca = {255.0, 0.0, 0.0};   /* Red at A */
    Color cb = {0.0, 255.0, 0.0};   /* Green at B */
    Color cc = {0.0, 0.0, 255.0};   /* Blue at C */

    double area = edge_function(a, b, c);
    if (area == 0.0) {
        /* Degenerate triangle; write a blank image and exit */
        for (int y = 0; y < image_height; ++y) {
            for (int x = 0; x < image_width; ++x) {
                fprintf(file, "0 0 0\n");
            }
        }
        fclose(file);
        return EXIT_SUCCESS;
    }

    /* Rasterize: for each pixel center, compute barycentric weights */
    for (int y = 0; y < image_height; ++y) {
        for (int x = 0; x < image_width; ++x) {
            Vec3 p = { (double)x + 0.5, (double)y + 0.5, 0.0 };

            double w0 = edge_function(b, c, p);
            double w1 = edge_function(c, a, p);
            double w2 = edge_function(a, b, p);

            int inside;
            if (area > 0.0) {
                inside = (w0 >= 0.0) && (w1 >= 0.0) && (w2 >= 0.0);
            } else {
                inside = (w0 <= 0.0) && (w1 <= 0.0) && (w2 <= 0.0);
            }

            if (inside) {
                /* Normalize barycentric coordinates */
                double inv_area = 1.0 / area;
                double b0 = w0 * inv_area;
                double b1 = w1 * inv_area;
                double b2 = w2 * inv_area;

                /* True barycentric color interpolation from vertex colors */
                double rf = b0 * ca.r + b1 * cb.r + b2 * cc.r;
                double gf = b0 * ca.g + b1 * cb.g + b2 * cc.g;
                double bf = b0 * ca.b + b1 * cb.b + b2 * cc.b;
                int r = clamp_to_byte(rf);
                int g = clamp_to_byte(gf);
                int bcol = clamp_to_byte(bf);
                fprintf(file, "%d %d %d\n", r, g, bcol);
            } else {
                /* Background color */
                fprintf(file, "20 20 30\n");
            }
        }
    }

    fclose(file);
    return EXIT_SUCCESS;
}

//produce image
for (y = 0; y< Y; y)



