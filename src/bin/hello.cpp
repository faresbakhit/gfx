import gfx.canvas.sdl;
import gfx.canvas.x11;
import gfx.drawable;
import gfx.math;
import gfx.renderer;
import gfx.types;
import gfx.vec;
import std;

using namespace gfx::types;

template<typename Drawable>
class Renderer : public gfx::IRenderer<Drawable> {
    void render(Drawable& drawable, gfx::time_point t) override
    {
        auto const size = drawable.size();
        f32 const time = std::chrono::duration<float>(t.time_since_epoch()).count();
        for (i32 y = 0; y < size.h; y++) {
            for (i32 x = 0; x < size.w; x++) {
                float fx = float(x) / size.w;
                float fy = float(y) / size.h;
                float wave = 0.5f + 0.5f * gfx::sin(10.0f * fx + time * 2.0f);
                float intensity = gfx::abs(gfx::sin(5.0f * fy + wave * std::numbers::pi + time));

                vec4 c = {
                    intensity * (0.5f + 0.5f * gfx::sin(time)),
                    intensity * (0.5f + 0.5f * gfx::sin(time + 2.0f)),
                    intensity * (0.5f + 0.5f * gfx::sin(time + 4.0f)),
                    1.0f
                };
                drawable.put({ x, y }, gfx::abs(c));
            }
        }
    }

    void onMotion([[maybe_unused]] vec2 pos) override
    {
        mousePos_ = pos;
    }

    vec2 mousePos_;
};

int main()
{
    gfx::sdl::run<Renderer>({ 512, 512 });
}
