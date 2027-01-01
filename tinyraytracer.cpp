#define _USE_MATH_DEFINES
#include <cmath>
#include <limits>
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include "geometry.h"

// --- Ray tracing parameters ---
constexpr float EPSILON   = 1e-3f;  // Offset along normal to avoid self-intersection; also min |dir.y| for plane intersection
constexpr int   MAX_DEPTH = 4;      // Maximum recursion depth for reflection/refraction rays
constexpr float MAX_DIST  = 1000.f; // Distance beyond which a ray is considered a miss
const     Vec3f BACKGROUND(0.2f, 0.7f, 0.8f); // Sky color returned on miss or max depth reached

// --- Checkerboard ground plane ---
constexpr float PLANE_Y        = -4.f;   // Plane equation: y = PLANE_Y
constexpr float PLANE_X_BOUND  = 10.f;   // Visible extent: |x| < PLANE_X_BOUND
constexpr float PLANE_Z_NEAR   = -10.f;  // Visible extent: z < PLANE_Z_NEAR (closer to camera)
constexpr float PLANE_Z_FAR    = -30.f;  // Visible extent: z > PLANE_Z_FAR (farther from camera)
constexpr float CHECKER_SCALE  = 0.5f;   // World units per checkerboard tile
constexpr float CHECKER_BIAS   = 1000.f; // Added to x before int cast to keep pattern index positive
const     Vec3f CHECKER_COLOR_A(0.3f, 0.3f, 0.3f); // Light tile color
const     Vec3f CHECKER_COLOR_B(0.3f, 0.2f, 0.1f); // Dark tile color

/// @brief A point light source in the scene.
struct Light {
    Light(const Vec3f &p, const float i) : position(p), intensity(i) {}  ///< Construct from position and intensity.
    Vec3f position;   ///< World-space position of the light.
    float intensity;  ///< Light intensity multiplier (can exceed 1.0).
};

/// @brief Surface material properties governing how light interacts with geometry.
///
/// The albedo vector packs four weights: [diffuse, specular, reflect, refract].
/// These blend the four color contributions in cast_ray's final return.
struct Material {
    Material(const float r, const Vec4f &a, const Vec3f &color, const float spec)
        : refractive_index(r), albedo(a), diffuse_color(color), specular_exponent(spec) {}  ///< Full constructor.
    Material() : refractive_index(1), albedo(1,0,0,0), diffuse_color(), specular_exponent() {}  ///< Default: pure diffuse, air refractive index.
    float refractive_index;   ///< Index of refraction (1.0 = air/vacuum, 1.5 = glass).
    Vec4f albedo;             ///< Four weights: [diffuse, specular, reflect, refract].
    Vec3f diffuse_color;      ///< Base color of the surface.
    float specular_exponent;  ///< Phong specular exponent (higher = tighter highlight).
};

/// @brief A sphere primitive with position, radius, and material.
struct Sphere {
    Vec3f center;      ///< World-space center of the sphere.
    float radius;      ///< Radius of the sphere.
    Material material; ///< Surface material.

    Sphere(const Vec3f &c, const float r, const Material &m) : center(c), radius(r), material(m) {}  ///< Construct from center, radius, material.

    /// @brief Test ray-sphere intersection using the geometric (projection) method.
    /// @param orig   Ray origin.
    /// @param dir    Ray direction (normalized).
    /// @param t0     Output: distance along ray to nearest intersection (if hit).
    /// @return true if the ray intersects the sphere in the forward direction.
    ///
    /// Projects the sphere center onto the ray, computes the perpendicular distance,
    /// and solves for the near/far intersection points. Handles the case where the
    /// ray origin is inside the sphere by falling back to the far intersection.
    bool ray_intersect(const Vec3f &orig, const Vec3f &dir, float &t0) const {
        Vec3f L = center - orig;
        float tca = L*dir;
        float d2 = L*L - tca*tca;
        if (d2 > radius*radius) return false;
        float thc = sqrtf(radius*radius - d2);
        t0       = tca - thc;
        float t1 = tca + thc;
        if (t0 < 0) t0 = t1;
        if (t0 < 0) return false;
        return true;
    }
};

/// @brief Compute the reflection direction of incident ray I about surface normal N.
/// @param I Incident ray direction (pointing toward the surface).
/// @param N Surface normal at the hit point (normalized).
/// @return Reflected ray direction.
Vec3f reflect(const Vec3f &I, const Vec3f &N) {
    return I - N*2.f*(I*N);
}

/// @brief Compute the transmitted ray direction when light crosses a material boundary.
/// @param I     Incident ray direction (pointing toward the surface).
/// @param N     Surface normal at the hit point (normalized).
/// @param eta_t Refractive index of the transmitted medium.
/// @param eta_i Refractive index of the incident medium. Default: 1.0 (air).
/// @return Refracted direction, or reflected direction if total internal reflection occurs.
///
/// Mathematical derivation from Snell's law:
///
///   Snell's law:  sin(θt) = (ηi/ηt) · sin(θi)
///
///   The transmitted direction has a component along the normal:
///     cos(θt) = sqrt(1 - sin²(θt))
///             = sqrt(1 - η²·sin²(θi))
///             = sqrt(1 - η²·(1 - cos²(θi)))
///
///   where:  η = ηi/ηt (ratio of refractive indices)
///           cos(θi) = -I·N  (cosine of incident angle, clamped to [-1,1])
///
///   Define:  sin²(θt) = η²·(1 - cos²(θi))
///
///   When sin²(θt) > 1, the square root for cos(θt) would be imaginary —
///   no real solution exists. This is total internal reflection (TIR):
///   the light cannot escape the denser medium and reflects instead.
///
///   Note on recursion: the self-call for rays exiting the object can happen
///   at most once. Flipping N negates I·N, which negates cosi. Since the
///   recursive call requires cosi < 0, the next call sees cosi > 0 and
///   terminates. Maximum recursion depth: 1.
Vec3f refract(const Vec3f &I, const Vec3f &N, const float eta_t, const float eta_i=1.f) {
    float cosi = -std::max(-1.f, std::min(1.f, I*N)); // cos(θi) = -I·N, clamped to [-1,1]
    if (cosi < 0) return refract(I, -N, eta_i, eta_t); // ray exits object: flip N negates cosi, so this runs at most once
    float eta = eta_i / eta_t;                          // η = ηi/ηt
    float sin_theta_t_sq = eta*eta*(1 - cosi*cosi);     // sin²(θt) = η²·(1 - cos²(θi))
    if (sin_theta_t_sq > 1.f) return reflect(I, N);     // TIR: sin²(θt) > 1 is impossible
    float cos_theta_t = sqrtf(1.f - sin_theta_t_sq);    // cos(θt) = sqrt(1 - sin²(θt))
    return I*eta + N*(eta*cosi - cos_theta_t);          // transmitted direction
}

/// @brief Find the closest intersection of a ray with all scene geometry.
/// @param orig     Ray origin.
/// @param dir      Ray direction (normalized).
/// @param spheres  List of spheres in the scene.
/// @param hit      Output: world-space hit point.
/// @param N        Output: surface normal at the hit point.
/// @param material Output: material at the hit point.
/// @return true if the ray hits any geometry within a reasonable distance.
///
/// Tests all spheres and a checkerboard ground plane (y = PLANE_Y, bounded to
/// |x| < PLANE_X_BOUND, PLANE_Z_FAR < z < PLANE_Z_NEAR). The closest hit wins.
/// The checkerboard procedurally generates a two-tone pattern by modulating
/// diffuse_color based on world position.
bool scene_intersect(const Vec3f &orig, const Vec3f &dir, const std::vector<Sphere> &spheres, Vec3f &hit, Vec3f &N, Material &material) {
    float spheres_dist = std::numeric_limits<float>::max();
    for (size_t i=0; i < spheres.size(); i++) {
        float dist_i;
        if (spheres[i].ray_intersect(orig, dir, dist_i) && dist_i < spheres_dist) {
            spheres_dist = dist_i;
            hit = orig + dir*dist_i;
            N = (hit - spheres[i].center).normalize();
            material = spheres[i].material;
        }
    }

    float checkerboard_dist = std::numeric_limits<float>::max();
    if (fabs(dir.y)>EPSILON)  {
        float d = -(orig.y - PLANE_Y)/dir.y; // ray-plane intersection: plane at y = PLANE_Y
        Vec3f pt = orig + dir*d;
        if (d>0 && fabs(pt.x)<PLANE_X_BOUND && pt.z<PLANE_Z_NEAR && pt.z>PLANE_Z_FAR && d<spheres_dist) {
            checkerboard_dist = d;
            hit = pt;
            N = Vec3f(0,1,0);
            material.diffuse_color = (int(CHECKER_SCALE*hit.x+CHECKER_BIAS) + int(CHECKER_SCALE*hit.z)) & 1 ? CHECKER_COLOR_A : CHECKER_COLOR_B;
        }
    }
    return std::min(spheres_dist, checkerboard_dist)<MAX_DIST;
}

/// @brief Recursively trace a ray through the scene and compute its color.
/// @param orig    Ray origin.
/// @param dir     Ray direction (normalized).
/// @param spheres List of spheres in the scene.
/// @param lights  List of light sources.
/// @param depth   Current recursion depth (default 0, max MAX_DEPTH).
/// @return RGB color contribution of this ray.
///
/// Combines four lighting components weighted by material albedo:
///   1. Diffuse  — Lambertian shading from all visible lights
///   2. Specular — Phong highlights from all visible lights
///   3. Reflect  — Recursive reflection ray
///   4. Refract  — Recursive refraction ray (Snell's law)
///
/// Shadow rays are cast toward each light; occluded lights are skipped.
/// Returns a sky-blue background color on miss or when max depth is exceeded.
Vec3f cast_ray(const Vec3f &orig, const Vec3f &dir, const std::vector<Sphere> &spheres, const std::vector<Light> &lights, size_t depth=0) {
    Vec3f point, N;
    Material material;

    if (depth>MAX_DEPTH || !scene_intersect(orig, dir, spheres, point, N, material)) {
        return BACKGROUND;
    }

    Vec3f reflect_color = Vec3f();
    Vec3f refract_color = Vec3f();

    if (material.albedo[2] > 0) {
        Vec3f reflect_dir = reflect(dir, N).normalize();
        Vec3f reflect_orig = reflect_dir*N < 0 ? point - N*EPSILON : point + N*EPSILON; // offset to avoid self-occlusion
        reflect_color = cast_ray(reflect_orig, reflect_dir, spheres, lights, depth + 1);
    }

    if (material.albedo[3] > 0) {
        Vec3f refract_dir = refract(dir, N, material.refractive_index).normalize();
        Vec3f refract_orig = refract_dir*N < 0 ? point - N*EPSILON : point + N*EPSILON;
        refract_color = cast_ray(refract_orig, refract_dir, spheres, lights, depth + 1);
    }

    float diffuse_light_intensity = 0, specular_light_intensity = 0;
    for (size_t i=0; i<lights.size(); i++) {
        Vec3f light_dir      = (lights[i].position - point).normalize();
        float light_distance = (lights[i].position - point).norm();

        Vec3f shadow_orig = light_dir*N < 0 ? point - N*EPSILON : point + N*EPSILON; // checking if the point lies in the shadow of the lights[i]
        Vec3f shadow_pt, shadow_N;
        Material tmpmaterial;
        if (scene_intersect(shadow_orig, light_dir, spheres, shadow_pt, shadow_N, tmpmaterial) && (shadow_pt-shadow_orig).norm() < light_distance)
            continue;

        diffuse_light_intensity  += lights[i].intensity * std::max(0.f, light_dir*N);
        specular_light_intensity += powf(std::max(0.f, -reflect(-light_dir, N)*dir), material.specular_exponent)*lights[i].intensity;
    }
    return material.diffuse_color * diffuse_light_intensity * material.albedo[0] + Vec3f(1., 1., 1.)*specular_light_intensity * material.albedo[1] + reflect_color*material.albedo[2] + refract_color*material.albedo[3];
}

/// @brief Render the scene to a PPM image file (out.ppm).
/// @param spheres List of spheres in the scene.
/// @param lights  List of light sources.
///
/// Casts one ray per pixel from the camera at origin (0,0,0) looking down -Z.
/// Image is 1024x768 with a 60° vertical field of view. Uses OpenMP to
/// parallelize across scanlines. Output is binary PPM (P6) with tone mapping
/// (clamps HDR values >1.0 by normalizing by the max component).
void render(const std::vector<Sphere> &spheres, const std::vector<Light> &lights) {
    const int   width    = 1024;
    const int   height   = 768;
    const float fov      = M_PI/3.;
    std::vector<Vec3f> framebuffer(width*height);

    #pragma omp parallel for
    for (size_t j = 0; j<height; j++) { // actual rendering loop
        for (size_t i = 0; i<width; i++) {
            float dir_x =  (i + 0.5) -  width/2.;
            float dir_y = -(j + 0.5) + height/2.;    // this flips the image at the same time
            float dir_z = -height/(2.*tan(fov/2.));
            framebuffer[i+j*width] = cast_ray(Vec3f(0,0,0), Vec3f(dir_x, dir_y, dir_z).normalize(), spheres, lights);
        }
    }

    std::ofstream ofs; // save the framebuffer to file
    ofs.open("./out.ppm",std::ios::binary);
    ofs << "P6\n" << width << " " << height << "\n255\n";
    for (size_t i = 0; i < height*width; ++i) {
        Vec3f &c = framebuffer[i];
        float max = std::max(c[0], std::max(c[1], c[2]));
        if (max>1) c = c*(1./max);
        for (size_t j = 0; j<3; j++) {
            ofs.put(static_cast<char>(255 * std::max(0.f, std::min(1.f, framebuffer[i][j]))));
        }
    }
    ofs.close();
}

/// @brief Entry point: defines the scene (materials, spheres, lights) and renders.
///
/// Scene composition:
///   - Ivory sphere     (left, diffuse-dominant)
///   - Glass sphere     (center, refractive)
///   - Red rubber sphere (right, rough diffuse)
///   - Mirror sphere    (far right, highly reflective)
///   - Checkerboard ground plane at y = PLANE_Y
///   - Three point lights with varying positions and intensities
int main() {
    Material      ivory(1.0, Vec4f(0.6,  0.3, 0.1, 0.0), Vec3f(0.4, 0.4, 0.3),   50.);
    Material      glass(1.5, Vec4f(0.0,  0.5, 0.1, 0.8), Vec3f(0.6, 0.7, 0.8),  125.);
    Material red_rubber(1.0, Vec4f(0.9,  0.1, 0.0, 0.0), Vec3f(0.3, 0.1, 0.1),   10.);
    Material     mirror(1.0, Vec4f(0.0, 10.0, 0.8, 0.0), Vec3f(1.0, 1.0, 1.0), 1425.);

    std::vector<Sphere> spheres;
    spheres.push_back(Sphere(Vec3f(-3,    0,   -16), 2,      ivory));
    spheres.push_back(Sphere(Vec3f(-1.0, -1.5, -12), 2,      glass));
    spheres.push_back(Sphere(Vec3f( 1.5, -0.5, -18), 3, red_rubber));
    spheres.push_back(Sphere(Vec3f( 7,    5,   -18), 4,     mirror));

    std::vector<Light>  lights;
    lights.push_back(Light(Vec3f(-20, 20,  20), 1.5));
    lights.push_back(Light(Vec3f( 30, 50, -25), 1.8));
    lights.push_back(Light(Vec3f( 30, 20,  30), 1.7));

    render(spheres, lights);

    return 0;
}
