# Understandable RayTracing in ~250 lines of bare C++

A minimal, dependency-free ray tracer written in plain C++11. This project is a fork of [ssloy/tinyraytracer](https://github.com/ssloy/tinyraytracer), originally created as support code for computer graphics lectures. It is not meant to be the ultimate rendering code or even physically realistic — it is meant to be **simple** and **readable**.

This project is distributed under the [DO WHAT THE FUCK YOU WANT TO PUBLIC LICENSE](https://en.wikipedia.org/wiki/WTFPL).

![Rendered output](https://raw.githubusercontent.com/ssloy/tinyraytracer/master/out.jpg)

## What it does

Cast one ray per pixel from a camera at the origin into a scene containing:

- **Four spheres** with distinct materials: ivory (diffuse), glass (refractive), red rubber (rough diffuse), and mirror (highly reflective)
- **A checkerboard ground plane** at y = -4 with procedurally generated two-tone pattern
- **Three point lights** with varying positions and intensities

Each ray recursively computes four lighting components weighted by the material's albedo:

| Component | Description |
|-----------|-------------|
| **Diffuse** | Lambertian shading (N · L) from all visible lights |
| **Specular** | Phong highlights (R · V)^n from all visible lights |
| **Reflect** | Recursive reflection ray (mirror-like surfaces) |
| **Refract** | Recursive refraction ray via Snell's law (glass, water) |

Shadow rays are cast toward each light source; occluded lights are skipped. The recursion depth is capped at 4. The result is a 1024×768 binary PPM image with basic tone mapping.

## Project structure

```
tinyraytracer/
├── geometry.h          # Minimal vector math library (2D/3D/4D vectors, dot/cross product, normalize)
├── tinyraytracer.cpp   # Main renderer: scene definition, ray tracing, image output
├── CMakeLists.txt      # CMake build configuration
├── Dockerfile          # Gitpod workspace image
├── .gitpod.yml         # Gitpod auto-build & preview task
└── Readme.md           # This file
```

### `geometry.h` — vector math

A header-only math library providing:

- **`vec<DIM, T>`** — generic N-dimensional vector template with specializations for 2D, 3D, and 4D
- **Named fields** — `v.x`, `v.y`, `v.z`, `v.w` alongside `operator[]` access
- **Operations** — dot product (`*`), addition (`+`), subtraction (`-`), scalar multiplication (`*`), negation (`-`), cross product (`cross()`)
- **Utilities** — `norm()` (Euclidean length), `normalize()` (scale to unit length)
- **Typedefs** — `Vec2f`, `Vec3f`, `Vec3i`, `Vec4f`

### `tinyraytracer.cpp` — the renderer

| Function / Struct | Purpose |
|-------------------|---------|
| `Light` | Point light source (position + intensity) |
| `Material` | Surface properties: refractive index, albedo weights `[diffuse, specular, reflect, refract]`, diffuse color, specular exponent |
| `Sphere` | Sphere primitive with `ray_intersect()` using geometric projection method |
| `reflect(I, N)` | Compute reflection direction about a surface normal |
| `refract(I, N, eta_t, eta_i)` | Compute refraction direction via Snell's law |
| `scene_intersect(...)` | Find closest ray intersection across all spheres and the checkerboard plane |
| `cast_ray(...)` | Recursively trace a ray, combining diffuse + specular + reflection + refraction |
| `render(...)` | Parallel (OpenMP) per-pixel ray casting and PPM image output |
| `main()` | Scene definition: materials, spheres, lights |

## Compilation

### With CMake (recommended)

```sh
git clone https://github.com/mbencik/tinyraytracer.git
cd tinyraytracer
mkdir build
cd build
cmake ..
make
./tinyraytracer
```

### Direct compilation (no CMake)

```sh
g++ -O3 -std=c++11 -fopenmp -o tinyraytracer tinyraytracer.cpp
./tinyraytracer
```

The output is written to `out.ppm` in the current directory. Convert to PNG with:

```sh
pnmtopng out.ppm > out.png    # requires netpbm
# or
convert out.ppm out.png        # requires ImageMagick
```

### Gitpod

Open the project in Gitpod for a free online dev environment:

[![Open in Gitpod](https://gitpod.io/button/open-in-gitpod.svg)](https://gitpod.io/#https://github.com/mbencik/tinyraytracer)

On open, the editor will compile & run the program as well as open the resulting image in the editor's preview. Just change the code in the editor and rerun the script (use the terminal's history) to see updated images.

## Design philosophy

- **Zero dependencies** — no external libraries, just the C++ standard library
- **Single-file renderer** — the entire ray tracing algorithm lives in `tinyraytracer.cpp`
- **Header-only math** — `geometry.h` provides just enough vector math, nothing more
- **Readable over clever** — the code prioritizes clarity for educational purposes

## What You'll Learn

### Vector math & C++ templates (`geometry.h`)
- **Template specialization** — one generic `vec<DIM,T>` interface, specialized implementations for 2D/3D/4D with named fields
- **Operator overloading** — dot product and scalar multiplication sharing `operator*`; `operator[]` for indexed access alongside `.x/.y/.z`
- **Const-correctness** — `norm() const` enables calling on const references; mutable vs const `operator[]`
- **Assertions as preconditions** — `assert(i < DIM)` catches out-of-bounds access at development time

### Ray-object intersection
- **Geometric projection method** — project sphere center onto ray, use Pythagorean theorem to find intersection distances (avoids quadratic formula)
- **Near/far solutions** — two intersection points from `tca ± thc`; fallback to far hit when ray origin is inside sphere
- **Ray-plane intersection** — solving `d = -(orig.y - plane_y) / dir.y` for axis-aligned planes
- **Closest-hit tracking** — iterate all objects, keep minimum distance as the visible surface

### Reflection & refraction physics
- **Reflection formula** — `I - 2(I·N)N`: subtract twice the normal component from the incident ray
- **Snell's law** — `sin(θt) = (ηi/ηt)·sin(θi)`: light bends at material boundaries; full derivation in code comments
- **Total Internal Reflection** — when `sin²(θt) > 1`, refraction is impossible; the ray reflects instead
- **Recursion bound proof** — flipping the normal negates the dot product, so `refract()` self-recursion runs at most once
- **Floating-point clamping** — `std::max(-1, std::min(1, x))` prevents `sqrt` of negative values from FP drift

### Recursive ray tracing
- **Depth-capped recursion** — `MAX_DEPTH` prevents infinite bouncing between parallel mirrors
- **Conditional recursion** — skip reflection/refraction rays when material albedo weight is zero (avoids wasted computation)
- **Self-intersection avoidance** — offset ray origin by `EPSILON` along the normal so rays don't hit the surface they just left
- **Shadow rays** — cast toward each light; if geometry blocks the path, skip that light's contribution

### Lighting models
- **Lambertian diffuse** — `max(0, N·L)`: brightness proportional to cosine of surface-normal/light angle
- **Phong specular** — `pow(max(0, R·V), exponent)`: shiny highlights from reflection-view alignment
- **Material albedo as blend weights** — `Vec4f [diffuse, specular, reflect, refract]` mixes four lighting components
- **Multiple light accumulation** — sum contributions from all sources in a loop

### Camera & image generation
- **Perspective projection** — `dir_z = -height / (2·tan(fov/2))`: field of view controls focal length
- **Pixel-to-ray mapping** — convert screen coordinates `(i, j)` to normalized world-space ray directions
- **Tone mapping** — normalize by max RGB component when values exceed 1.0 (simple HDR clamping)
- **Binary PPM output** — P6 format with raw byte writes via `ofs.put()`
- **OpenMP parallelization** — `#pragma omp parallel for` gives free multi-threading across scanlines

### Procedural texturing
- **Checkerboard from world position** — `(int(scale·x + bias) + int(scale·z)) & 1` generates a two-tone pattern without texture files
- **Bounded regions** — limit plane extent with `|x| < bound` and `z_near < z < z_far`

### C++ best practices
- **Named constants** — `constexpr` block eliminates magic numbers; single source of truth for tunable parameters
- **RAII** — `std::vector` and `std::ofstream` manage their own resources
- **Header-only templates** — no separate `.cpp` needed for template definitions
- **Doxygen documentation** — `/// @brief`, `@param`, `@return` make the code self-documenting

## What's NOT Covered (next steps)

| Topic | Why it matters |
|---|---|
| **Acceleration structures** (BVH, octrees) | Current code is O(n) per ray — won't scale to complex scenes |
| **Triangle meshes** | Only spheres and planes — real models need triangles |
| **Texture mapping** | UV coordinates and image textures — only procedural patterns here |
| **Global illumination** (path tracing) | Current model is direct lighting only — no color bleeding, caustics |
| **Anti-aliasing** | One ray per pixel causes jagged edges — needs supersampling |
| **Depth of field** | Everything is in focus — no aperture simulation |

## References

- Original project: [ssloy/tinyraytracer](https://github.com/ssloy/tinyraytracer)
- Wiki with detailed explanations: [ssloy/tinyraytracer/wiki](https://github.com/ssloy/tinyraytracer/wiki)
- Second raytracing chapter: [tinykaboom repository](https://github.com/ssloy/tinykaboom/wiki)
- Software rasterizer lectures: [tinyrenderer](https://github.com/ssloy/tinyrenderer/wiki)
