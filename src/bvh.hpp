#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <vector>

#include "aabb.hpp"
#include "ray.hpp"
#include "triangle.hpp"
#include "vec3.hpp"

// A box in the tree. Only leaves hold triangles: those from start up to, but not
// including, end in the shared list. Other nodes leave that range empty.
struct node {
    aabb box;
    std::unique_ptr<node> left_child;
    std::unique_ptr<node> right_child;
    std::size_t start = 0;
    std::size_t end = 0;
};

// A tree of boxes around the triangles. A ray that misses a box can skip
// everything inside it.
class BVH {
    private:
        // Boxes with this many triangles or fewer aren't split any further.
        static constexpr std::size_t MAX_LEAF_SIZE = 4;

        // Distances closer than this count as a tie.
        static constexpr double EPSILON = 1e-9;

        std::vector<Triangle> tris;

        std::unique_ptr<node> root;

        // Builds the part of the tree that holds the triangles from start to end.
        std::unique_ptr<node> build(std::size_t start, std::size_t end) {
            auto output = std::make_unique<node>();

            for (std::size_t i = start; i < end; i++) {
                output->box.grow(tris[i].box());
            }

            if (end - start <= MAX_LEAF_SIZE) {
                output->start = start;
                output->end = end;
                return output;
            }

            // Split across the longest side, which keeps the two halves compact.
            vec3 distances = output->box.hi - output->box.lo;
            double longest = std::max({distances.x, distances.y, distances.z});

            // Sorting in place means no triangles are copied for each box. Every box owns
            // one stretch of the list, and its children only reorder their own halves, so
            // the ranges stored in finished leaves stay correct.
            if (longest == distances.x) {
                std::sort(tris.begin() + start, tris.begin() + end,
                    [](const Triangle& a, const Triangle& b) { return a.center().x < b.center().x; });
            }
            else if (longest == distances.y) {
                std::sort(tris.begin() + start, tris.begin() + end,
                    [](const Triangle& a, const Triangle& b) { return a.center().y < b.center().y; });
            }
            else {
                std::sort(tris.begin() + start, tris.begin() + end,
                    [](const Triangle& a, const Triangle& b) { return a.center().z < b.center().z; });
            }

            output->left_child = build(start, start + (end - start) / 2);
            output->right_child = build(start + (end - start) / 2, end);

            return output;
        }

        // Whether curr should replace record. If two hits tie, as on a shared edge, the
        // triangle facing the ray more directly wins.
        bool isBetter(const hit_record& record, const hit_record& curr, const ray& casted) const {
            bool closer = curr.t < record.t - EPSILON;
            bool tied = std::fabs(curr.t - record.t) <= EPSILON;
            bool facesMore = dot(curr.normal, casted.dir()) < dot(record.normal, casted.dir()) - EPSILON;

            return curr.hit && (closer || (tied && facesMore));
        }

        // Closest hit inside this node, or a miss with t at infinity.
        hit_record search(const ray& casted, const node& target) const {
            hit_record record;
            record.t = aabb::inf;

            if (target.box.hit(casted)) {
                for (std::size_t i = target.start; i < target.end; i++) {
                    hit_record temp = tris[i].hit(casted);

                    if (isBetter(record, temp, casted)) {
                        record = temp;
                    }
                }

                if (target.left_child) {
                    hit_record search1 = search(casted, *(target.left_child));
                    hit_record search2 = search(casted, *(target.right_child));

                    return isBetter(search1, search2, casted) ? search2 : search1;
                }
            }

            return record;
        }

    public:
        BVH(const std::vector<Triangle>& triangles) : tris {triangles}, root {build(0, triangles.size())} {}

        // Closest triangle the ray hits, if any.
        hit_record hit(const ray& casted) const {
            return search(casted, *root);
        }

        // Box around the whole model.
        aabb bounds() const {
            return root->box;
        }
};
