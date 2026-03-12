module;
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <sys/shm.h>
#include <xcb/xcb.h>
#include <xcb/xcb_image.h>
#include <xcb/xcb_util.h>

export module gfx.canvas.x11;

import gfx.canvas;
import gfx.drawable;
import gfx.renderer;
import gfx.types;
import std;

using namespace std::chrono_literals;

export namespace gfx {
template<template<typename> class Renderer>
class CanvasX11 : public ICanvas<CanvasX11<Renderer>> {
public:
    CanvasX11(ivec2 size)
        : ICanvas<CanvasX11>(size)
    {
        int screenp;
        conn_ = xcb_connect(nullptr, &screenp);
        if (xcb_connection_has_error(conn_)) {
            std::println("xcb_connect() failed");
            return;
        }

        xcb_screen_t* screen = xcb_aux_get_screen(conn_, screenp);
        depth_ = xcb_aux_get_depth(conn_, screen);

        auto const* rep = xcb_shm_query_version_reply(conn_, xcb_shm_query_version(conn_), nullptr);
        if (!rep || !rep->shared_pixmaps || rep->major_version < 1 || (rep->major_version == 1 && rep->minor_version == 0)) {
            std::println("No or insufficient shm support");
            return;
        }
        completionDrawEvent_ = xcb_get_extension_data(conn_, &xcb_shm_id)->first_event + XCB_SHM_COMPLETION;

        for (auto& buffer : buffers_) {
            buffer.image = xcb_image_create_native(conn_, size.w, size.h, xcb_image_format_t(rep->pixmap_format), 24, 0, ~0, 0);
            if (!buffer.image) {
                std::println("xcb_image_create_native() failed");
                return;
            }
            buffer.shminfo.shmid = shmget(IPC_PRIVATE, size.w * 4 * size.h, IPC_CREAT | 0777);
            if (buffer.shminfo.shmid < 0) {
                std::println("shmget() failed: {}", std::strerror(errno));
                return;
            }
            buffer.shminfo.shmaddr = buffer.image->data = (uint8_t*)(shmat(buffer.shminfo.shmid, nullptr, 0));
            buffer.shminfo.shmseg = xcb_generate_id(conn_);
            auto cookie = xcb_shm_attach_checked(conn_, buffer.shminfo.shmseg, buffer.shminfo.shmid, /*read_only=*/0);
            auto* err = xcb_request_check(conn_, cookie);
            if (err != nullptr) {
                std::println("xcb_shm_attach_checked() failed");
                return;
            }
            shmctl(buffer.shminfo.shmid, IPC_RMID, /*buf=*/nullptr);
        }

        window_ = xcb_generate_id(conn_);
        uint32_t mask = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
        uint32_t values[2] = {
            0x111111,
            XCB_EVENT_MASK_EXPOSURE
                | XCB_EVENT_MASK_KEY_PRESS
                | XCB_EVENT_MASK_KEY_RELEASE
                | XCB_EVENT_MASK_BUTTON_PRESS
                | XCB_EVENT_MASK_BUTTON_RELEASE
                | XCB_EVENT_MASK_POINTER_MOTION
        };
        xcb_create_window(
            conn_,
            /*depth=*/XCB_COPY_FROM_PARENT,
            window_,
            /*parent=*/screen->root,
            /*x=*/0, /*y=*/0,
            size.w, size.h,
            /*border_width=*/0,
            XCB_WINDOW_CLASS_INPUT_OUTPUT,
            screen->root_visual,
            mask, values);
        setTitle("canvas_x11");

        gc_ = xcb_generate_id(conn_);
        xcb_create_gc(conn_, gc_, window_, 0, nullptr);

        xcb_intern_atom_cookie_t wmProtocolsCookie = xcb_intern_atom(conn_, 1, 12, "WM_PROTOCOLS");
        xcb_intern_atom_reply_t* wmProtocols = xcb_intern_atom_reply(conn_, wmProtocolsCookie, nullptr);
        xcb_intern_atom_cookie_t wmDeleteWindowCookie = xcb_intern_atom(conn_, 0, 16, "WM_DELETE_WINDOW");
        wmDeleteWindow_ = xcb_intern_atom_reply(conn_, wmDeleteWindowCookie, nullptr);
        xcb_change_property(conn_, XCB_PROP_MODE_REPLACE, window_, wmProtocols->atom, XCB_ATOM_ATOM, 32, 1, &wmDeleteWindow_->atom);

        xcb_map_window(conn_, window_);
        xcb_flush(conn_);

        canPaint_ = true;
    }

    ~CanvasX11() override
    {
        for (auto& buffer : buffers_) {
            xcb_image_destroy(buffer.image);
            xcb_shm_detach(conn_, buffer.shminfo.shmseg);
            shmdt(buffer.shminfo.shmaddr);
        }
        xcb_disconnect(conn_);
    }

    void put(ivec2 pos, vec4 color) override
    {
        rgba32 c = color * 255.0f;
        uint32_t pixel = (c.a << 24) | (c.r << 16) | (c.g << 8) | (c.b);
        xcb_image_put_pixel(buffers_[backBufferIndex_].image, pos.x, pos.y, pixel);
    }

    void paint() override
    {
        Renderer<CanvasX11> renderer(*this);
        auto const canvasSize = this->size();
        auto const pixelsSize = usize(canvasSize.w) * 4 * canvasSize.h;

        while (canPaint_) {
            xcb_generic_event_t* event;
            while ((event = xcb_poll_for_event(conn_)) != nullptr) {
                uint8_t type = event->response_type & ~0x80;
                if (type == completionDrawEvent_) {
                    pendingDraw_ = false;
                } else if (type == XCB_CLIENT_MESSAGE) {
                    auto* ev = (xcb_client_message_event_t*)event;
                    if (ev->data.data32[0] == wmDeleteWindow_->atom) {
                        canPaint_ = false;
                    }
                } else if (type == XCB_MOTION_NOTIFY) {
                    auto* ev = (xcb_motion_notify_event_t*)event;
                    if (ev->event_x < canvasSize.x && ev->event_y < canvasSize.h) {
                        renderer.onMouseMotion(vec2(ev->event_x, ev->event_y));
                    }
                } else if (type == XCB_BUTTON_PRESS) {
                    auto* ev = (xcb_button_press_event_t*)event;
                    if (ev->event_x < canvasSize.x && ev->event_y < canvasSize.h) {
                        renderer.onMouseButtonDown(vec2(ev->event_x, ev->event_y));
                    }
                }
                free(event);
            }

            if (!pendingDraw_) {
                auto& buffer = buffers_[backBufferIndex_];
                memset(buffer.shminfo.shmaddr, 0, pixelsSize);
                renderer.render(std::chrono::steady_clock::now());
                xcb_image_shm_put(conn_, window_, gc_,
                    buffer.image, buffer.shminfo,
                    /*src_x=*/0, /*src_y=*/0,
                    /*dst_x=*/0, /*dst_y=*/0,
                    /*src_width=*/canvasSize.w, /*src_height=*/canvasSize.h,
                    /*send_event=*/1);
                xcb_flush(conn_);

                pendingDraw_ = true;
                backBufferIndex_ = 1 - backBufferIndex_;
            } else {
                std::this_thread::yield();
            }
        }
    }

    void setTitle(std::string const& title) override
    {
        xcb_change_property(conn_,
            XCB_PROP_MODE_REPLACE,
            window_,
            XCB_ATOM_WM_NAME,
            XCB_ATOM_STRING,
            8,
            title.size(),
            title.data());
    }

private:
    struct Buffer {
        xcb_shm_segment_info_t shminfo;
        xcb_image_t* image;
    };

    bool canPaint_;

    uint8_t depth_;
    xcb_connection_t* conn_;
    xcb_drawable_t window_;
    xcb_gcontext_t gc_;
    xcb_intern_atom_reply_t* wmDeleteWindow_;

    int backBufferIndex_ = 0;
    std::array<Buffer, 2> buffers_;
    uint8_t completionDrawEvent_;
    bool pendingDraw_ = false;
};

namespace x11 {
template<template<typename> class Renderer>
using Canvas = CanvasX11<Renderer>;

template<template<typename> class Renderer>
requires(std::derived_from<Renderer<Canvas<Renderer>>, IRenderer<Canvas<Renderer>>>)
void run(ivec2 size)
{
    Canvas<Renderer> canvas(size);
    canvas.paint();
}
} // namespace x11
} // namespace gfx
