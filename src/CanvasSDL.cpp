module;
#include <SDL3/SDL.h>

export module gfx.canvas.sdl;

import gfx.canvas;
import gfx.drawable;
import gfx.renderer;
import gfx.types;
import std;

using namespace std::chrono_literals;

export namespace gfx {
template<template<typename> class Renderer>
class CanvasSDL : public ICanvas<CanvasSDL<Renderer>> {
public:
    CanvasSDL(ivec2 size)
        : ICanvas<CanvasSDL>(size)
    {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Couldn't initialize SDL: %s", SDL_GetError());
            return;
        }

        if (!SDL_CreateWindowAndRenderer("canvas_sdl", size.w, size.h, SDL_WINDOW_RESIZABLE, &window_, &sdlRenderer_)) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Couldn't create window and/or renderer: %s", SDL_GetError());
            return;
        }

        SDL_SetRenderVSync(sdlRenderer_, SDL_RENDERER_VSYNC_ADAPTIVE);

        SDL_Rect viewportRect { 0, 0, size.w, size.h };
        SDL_SetRenderViewport(sdlRenderer_, &viewportRect);

        texture_ = SDL_CreateTexture(sdlRenderer_,
            SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING,
            size.w, size.h);
        SDL_SetTextureBlendMode(texture_, SDL_BLENDMODE_NONE);
        SDL_SetTextureScaleMode(texture_, SDL_SCALEMODE_NEAREST);

        canPaint_ = true;
    }

    ~CanvasSDL() override
    {
        SDL_DestroyTexture(texture_);
        SDL_DestroyRenderer(sdlRenderer_);
        SDL_DestroyWindow(window_);
        SDL_Quit();
    }

    void put(ivec2 pos, vec4 color) override
    {
        pixels_[pos.y * this->size_.w + pos.x] = color * 255.0f;
    }

    void paint() override
    {
        Renderer<CanvasSDL> renderer;
        int pitch;
        SDL_SetRenderDrawColor(sdlRenderer_, 0x11, 0x11, 0x11, 0xFF);
        SDL_LockTexture(texture_, nullptr, (void**)&pixels_, &pitch);
        auto const canvasSize = this->size();
        auto const pixelsSize = usize(pitch) * usize(canvasSize.h);
        while (canPaint_) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                switch (event.type) {
                case SDL_EVENT_MOUSE_MOTION:
                    if (event.motion.x < canvasSize.w && event.motion.y < canvasSize.h) {
                        renderer->onMouseMotion({ event.motion.x, event.motion.y });
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (event.button.x < canvasSize.w && event.button.y < canvasSize.h) {
                        renderer->onMouseButtonDown({ event.button.x, event.button.y });
                    }
                    break;
                case SDL_EVENT_QUIT:
                    canPaint_ = false;
                    break;
                default:
                    break;
                }
            }
            SDL_RenderClear(sdlRenderer_);
            memset(pixels_, 0, pixelsSize);
            renderer->render(std::chrono::steady_clock::now());
            SDL_UnlockTexture(texture_);
            SDL_RenderTexture(sdlRenderer_, texture_, nullptr, nullptr);
            SDL_RenderPresent(sdlRenderer_);
            SDL_LockTexture(texture_, nullptr, (void**)&pixels_, &pitch);
        }
        SDL_UnlockTexture(texture_);
    }

    void setTitle(std::string const& title) override
    {
        SDL_SetWindowTitle(window_, title.c_str());
    }

private:
    bool canPaint_;
    rgba32* pixels_;
    SDL_Window* window_ = nullptr;
    SDL_Renderer* sdlRenderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;
};

namespace sdl {
template<template<typename> class Renderer>
using Canvas = CanvasSDL<Renderer>;

template<template<typename> class Renderer>
requires(std::derived_from<Renderer<Canvas<Renderer>>, IRenderer<Canvas<Renderer>>>)
void run(ivec2 size)
{
    Canvas<Renderer> canvas(size);
    canvas.paint();
}
} // namespace sdl
} // namespace gfx
