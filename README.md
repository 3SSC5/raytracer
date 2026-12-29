# Raytracer

A ray tracer written from scratch in C++17. It loads 3D models from OBJ files and renders them using only the C++ standard library, with hand-written vector maths and no graphics engine.

![A teapot on a stepped stand, rendered by this ray tracer](docs/teapot.png)

*2,920 triangles, 16 rays per pixel, plus shadow rays.*

## Features

- **OBJ loading**, including corner normals and faces with more than three corners
- **Ray-triangle intersection** using a plane test and barycentric coordinates
- **A bounding volume hierarchy (BVH)**, so each ray skips almost all of the triangles
- **Multithreading**, with every core rendering rows at once
- **Antialiasing** with 16 rays per pixel, spread out using stratified sampling
- **Diffuse (Lambertian) shading** from a directional light, with a little ambient light
- **Smooth shading**, by blending the normals at a triangle's corners
- **Shadows**, using a second ray from each hit point towards the light
- **Backface culling**, plus consistent tie-breaking for rays that land exactly on a shared edge
- **A sky gradient** worked out from each ray's direction
- **An SDL2 viewer** for the PPM images it produces

## Performance

All renders are of the teapot above (2,920 triangles) at 2560 × 1600.

**Multithreading:** the full render, with 16 rays per pixel, shadows and smooth shading, on an AMD Ryzen 7 250 (8 cores, 16 threads):

| Threads | Time |
|---|---|
| 1 | 19.6 s |
| 16 | 3.4 s |

That's **5.7 times faster**. Threads take the next unrendered row from a shared atomic counter, so none of them sit idle while others work through the harder parts of the image.

**BVH:** measured before shadows and smooth shading were added, on one core of a 2.3 GHz Intel Xeon:

| Version | Rays per pixel | Time |
|---|---|---|
| Testing every triangle | 1 | 60.6 s |
| With the BVH | 1 | 1.2 s |
| With the BVH and antialiasing | 16 | 13.0 s |

The BVH makes the same render about **50 times faster**, and the output is byte-for-byte identical.

## Build and run

You need a C++17 compiler. The viewer also needs SDL2.

```bash
# Ubuntu / Debian
sudo apt install build-essential libsdl2-dev

mkdir -p build
g++ -std=c++17 -O3 -pthread src/main.cpp -o build/raytracer
g++ -std=c++17 -O3 sdl-render/viewer.cpp -o build/viewer -lSDL2
```

Render a model, then open the result:

```bash
./build/raytracer models/teapot_smooth.obj teapot.ppm
./build/viewer teapot.ppm
```

The image size is set by the `WIDTH` and `HEIGHT` constants at the top of `src/main.cpp`. Lower them for a faster preview. The number passed to `make_spots` sets the antialiasing: 4 means a 4 × 4 grid, so 16 rays per pixel.

## How it works

For every pixel, 16 rays `P(t) = O + tD` go from the camera through different spots in that pixel. Their colours are averaged, which smooths out jagged edges.

1. **Skip what can't be hit.** The triangles are sorted into a tree of boxes. If a ray misses a box, everything inside it is skipped.
2. **Find the plane.** Each triangle lies on a plane with normal `N`, the cross product of two of its edges. The ray meets that plane at `t = ((A - O) · N) / (D · N)`.
3. **Check it's inside.** The hit point is written in barycentric coordinates. If any weight is negative, the ray missed the triangle.
4. **Keep the closest.** The smallest positive `t` is the surface you see.
5. **Check for shadow.** A second ray goes from the hit point towards the light. If it hits anything, the point is in shadow.
6. **Shade it.** If the model has corner normals, they're blended using the barycentric weights, so curved surfaces look smooth. Lit points get `0.1 + 0.9 * max(0, N · L)`, where `L` points towards the light. Points in shadow only get the 0.1 of ambient light. Rays that hit nothing return the sky.

### Building the tree

Each box is split in two by sorting its triangles along its longest side and cutting the list in half, until at most four are left. The triangles are sorted in place in one shared list, and each leaf only stores where its part starts and ends.

## Project layout

| Path | What's in it |
|---|---|
| `src/vec3.hpp` | Vector maths |
| `src/ray.hpp` | Rays |
| `src/triangle.hpp` | Triangles and the intersection test |
| `src/aabb.hpp` | Bounding boxes and the ray-box test |
| `src/bvh.hpp` | Building and searching the BVH |
| `src/sampler.hpp` | Antialiasing sample positions |
| `src/objLoader.hpp` | OBJ file loading |
| `src/main.cpp` | Camera, shading and image output |
| `sdl-render/viewer.cpp` | PPM viewer |
| `models/` | Sample models |

## Roadmap

- [x] OBJ loading
- [x] Diffuse shading
- [x] Bounding volume hierarchy (BVH)
- [x] Antialiasing
- [x] Shadows
- [x] Smooth shading
- [x] Multithreading
- [ ] A camera that can be aimed