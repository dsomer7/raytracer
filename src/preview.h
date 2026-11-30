#pragma once

#include "camera.h"
#include "hittable.h"
#include "image.h"

#include <functional>

// Renders progressively while showing the image in a window, updated after every pass.
// `when_done` is called once with the final image: when the render finishes, or, if the
// window is closed early, with the passes finished so far. The window stays open after
// the render finishes, until it's closed.
void render_with_preview(camera& cam, const hittable& world, int samples_per_pass,
                         const std::function<void(const image&)>& when_done);
