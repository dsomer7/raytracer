#pragma once

#include "aabb.h"
#include "hittable.h"
#include "hittable_list.h"
#include "interval.h"
#include "ray.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

// A bounding volume hierarchy: a binary tree of boxes. Each node's box contains
// everything below it, so a ray that misses the box can skip the whole subtree.
class bvh_node : public hittable {
    public:
        // Builds the tree over all objects in the list. (The list itself is not changed.)
        explicit bvh_node(const hittable_list& list) {
            std::vector<std::shared_ptr<hittable>> objects = list.objects;
            build(objects, 0, objects.size());
        }

        std::optional<hit_record> hit(const ray& r, interval ray_t) const override {
            if (!bbox.hit(r, ray_t)) {
                return std::nullopt;
            }

            auto hit_left = left->hit(r, ray_t);
            // Only accept a right hit that is closer than the left one.
            auto hit_right = right->hit(r, interval(ray_t.min, hit_left ? hit_left->t : ray_t.max));

            return hit_right ? hit_right : hit_left;
        }

        aabb bounding_box() const override { return bbox; }

    private:
        std::shared_ptr<hittable> left;
        std::shared_ptr<hittable> right;
        aabb bbox;

        // Private constructor for the inner nodes of the tree.
        bvh_node(std::vector<std::shared_ptr<hittable>>& objects, std::size_t start, std::size_t end) {
            build(objects, start, end);
        }

        // Makes this node the root of a tree over objects[start, end).
        void build(std::vector<std::shared_ptr<hittable>>& objects, std::size_t start, std::size_t end) {
            // The box around this node's objects.
            for (std::size_t k = start; k < end; ++k) {
                bbox = aabb(bbox, objects[k]->bounding_box());
            }

            std::size_t span = end - start;
            if (span == 0) {
                return;  // an empty scene: the box is empty, so hit() never looks at the children
            } else if (span == 1) {
                left = right = objects[start];
            } else if (span == 2) {
                left = objects[start];
                right = objects[start + 1];
            } else {
                // Sort the objects along the box's longest axis and split them in half.
                int axis = bbox.longest_axis();
                std::sort(objects.begin() + start, objects.begin() + end,
                          [axis](const std::shared_ptr<hittable>& a, const std::shared_ptr<hittable>& b) {
                              return a->bounding_box().axis_interval(axis).min <
                                     b->bounding_box().axis_interval(axis).min;
                          });

                std::size_t mid = start + span / 2;
                left = std::shared_ptr<bvh_node>(new bvh_node(objects, start, mid));
                right = std::shared_ptr<bvh_node>(new bvh_node(objects, mid, end));
            }
        }
};
