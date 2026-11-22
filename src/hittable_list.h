#pragma once

#include "hittable.h"
#include "interval.h"
#include "ray.h"

#include <memory>
#include <vector>
#include <utility>
#include <optional>

class hittable_list : public hittable {
    public:
        std::vector<std::shared_ptr<hittable>> objects;

        void add(std::shared_ptr<hittable> object) { objects.push_back(std::move(object)); }

        std::optional<hit_record> hit(const ray& r, interval ray_t) const override {
            std::optional<hit_record> closest;
            double closest_so_far = ray_t.max;

            for (const auto& object : objects) {
                if (auto rec = object->hit(r, interval(ray_t.min, closest_so_far))) {
                    closest_so_far = rec->t;
                    closest = rec;
                }
            }

            return closest;
        }
};