#pragma once

#include "camera.h"
#include "hittable_list.h"

// Everything needed to render an image: what's in the world, and how to look at it.
struct scene {
    hittable_list world;
    camera cam;
};
