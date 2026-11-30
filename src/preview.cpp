#include "preview.h"

#include "camera.h"
#include "hittable.h"
#include "image.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

// Shared between the render thread and the window (main) thread.
struct shared_state {
    std::mutex mutex;
    image latest;              // the newest image, protected by mutex
    int samples_done = 0;      // protected by mutex
    bool new_image = false;    // protected by mutex
    std::atomic<bool> stop_requested = false;
    std::atomic<bool> finished = false;
};

}  // namespace

void render_with_preview(camera& cam, const hittable& world, int samples_per_pass,
                         const std::function<void(const image&)>& when_done) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        throw std::runtime_error(std::string("can't open a preview window: ") + SDL_GetError());
    }

    // The window starts at the image's size, scaled down to fit a typical screen.
    int image_height = std::max(1, int(cam.image_width / cam.aspect_ratio));
    double fit = std::min({1.0, 1280.0 / cam.image_width, 800.0 / image_height});
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("raytracer", int(cam.image_width * fit),
                                     int(image_height * fit), SDL_WINDOW_RESIZABLE, &window,
                                     &renderer)) {
        std::string error = SDL_GetError();
        SDL_Quit();
        throw std::runtime_error("can't open a preview window: " + error);
    }
    // Keep the image's proportions when the window is resized.
    SDL_SetRenderLogicalPresentation(renderer, cam.image_width, image_height,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24,
                                             SDL_TEXTUREACCESS_STREAMING, cam.image_width,
                                             image_height);

    shared_state state;
    image final_image;

    // The render runs on its own thread; this thread runs the window.
    std::jthread render_thread([&]() {
        final_image = cam.render(
            world,
            [&](const image& current, int samples) {
                std::lock_guard<std::mutex> lock(state.mutex);
                state.latest = current;
                state.samples_done = samples;
                state.new_image = true;
                return !state.stop_requested;  // keep going unless the window was closed
            },
            samples_per_pass);
        state.finished = true;
    });

    bool window_open = true;
    bool reported = false;
    while (window_open) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                window_open = false;
                state.stop_requested = true;
            }
        }

        {
            std::lock_guard<std::mutex> lock(state.mutex);
            if (state.new_image) {
                std::vector<std::uint8_t> bytes = to_rgb_bytes(state.latest);
                SDL_UpdateTexture(texture, nullptr, bytes.data(), state.latest.width * 3);
                std::string title = "raytracer: " + std::to_string(state.samples_done) + " / " +
                                    std::to_string(cam.samples_per_pixel) + " samples per pixel";
                SDL_SetWindowTitle(window, title.c_str());
                state.new_image = false;
            }
        }

        if (state.finished && !reported) {
            render_thread.join();
            when_done(final_image);
            reported = true;
            std::string title = "raytracer: done (" + std::to_string(cam.samples_per_pixel) +
                                " samples per pixel) - close the window to exit";
            SDL_SetWindowTitle(window, title.c_str());
        }

        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);  // about 60 updates per second is plenty
    }

    // Closed early: wait for the current pass to finish, then hand over what we have.
    if (!reported) {
        render_thread.join();
        when_done(final_image);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
