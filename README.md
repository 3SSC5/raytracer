# Raytracer

A ray tracer written from scratch in C++17. It loads 3D models from OBJ files and renders them using only the C++ standard library, with hand-written vector maths and no graphics engine.

![A teapot on a stepped stand, rendered by this ray tracer](docs/teapot.png)

*2,920 triangles, one ray per pixel.*

## Features

- **OBJ loading**, including faces with more than three corners and `v/vt/vn` style indices
- **Ray-triangle intersection** using a plane test and barycentric coordinates
- **Diffuse (Lambertian) shading** from a directional light
- **Backface culling**, plus consistent tie-breaking for rays that land exactly on a shared edge
- **A sky gradient** worked out from each ray's direction
- **An SDL2 viewer** for the PPM images it produces

## Build and run

You need a C++17 compiler. The viewer also needs SDL2.

```bash
# Ubuntu / Debian
sudo apt install build-essential libsdl2-dev

mkdir -p build
g++ -std=c++17 -O3 src/main.cpp -o build/raytracer
g++ -std=c++17 -O3 sdl-render/viewer.cpp -o build/viewer -lSDL2
```

Render a model, then open the result:

```bash
./build/raytracer models/teapot.obj teapot.ppm
./build/viewer teapot.ppm
```

The image size is set by the `WIDTH` and `HEIGHT` constants at the top of `src/main.cpp`. Lower them for a faster preview.

## How it works

For every pixel, a ray `P(t) = O + tD` goes from the camera through that pixel and into the scene.

1. **Find the plane.** Each triangle lies on a plane with normal `N`, the cross product of two of its edges. The ray meets that plane at `t = ((A - O) · N) / (D · N)`.
2. **Check it's inside.** The hit point is written in barycentric coordinates. If any weight is negative, the ray missed the triangle.
3. **Keep the closest.** The smallest positive `t` over all the triangles is the surface you see.
4. **Shade it.** Brightness is `max(0, N · L)`, where `L` points towards the light. Rays that hit nothing return the sky.

## Project layout

| Path | What's in it |
|---|---|
| `src/vec3.hpp` | Vector maths |
| `src/ray.hpp` | Rays |
| `src/triangle.hpp` | Triangles and the intersection test |
| `src/objLoader.hpp` | OBJ file loading |
| `src/main.cpp` | Camera, shading and image output |
| `sdl-render/viewer.cpp` | PPM viewer |
| `models/` | Sample models |

## Roadmap

- [x] OBJ loading
- [x] Diffuse shading
- [ ] Bounding volume hierarchy (BVH), so each ray skips most of the triangles
- [ ] Antialiasing
- [ ] Shadows
- [ ] Smooth shading
- [ ] Multithreading
