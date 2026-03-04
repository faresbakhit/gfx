export module gfx.renderer;

import gfx.drawable;
import gfx.types;
import gfx.vec;
import std;

export namespace gfx {
template<typename Drawable>
class IRenderer {
    static_assert(std::is_base_of<IDrawable, Drawable>::value, "Drawable must inherit from IDrawable");

public:
    IRenderer()
    {
    }

    virtual ~IRenderer()
    {
    }

    virtual void render(Drawable& drawable, [[maybe_unused]] time_point time) = 0;
    virtual void onMotion([[maybe_unused]] vec2 pos) { }
};
} // namespace gfx
