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
    IRenderer(Drawable& drawable)
        : drawable_(drawable)
    {
    }

    virtual ~IRenderer()
    {
    }

    virtual void render([[maybe_unused]] time_point time) = 0;
    virtual void onMouseMotion([[maybe_unused]] vec2 pos) { }
    virtual void onMouseButtonDown([[maybe_unused]] vec2 pos) { }
    void setDrawable(Drawable& drawable) { drawable_ = drawable; }

protected:
    Drawable& getDrawable() { return drawable_; }

private:
    Drawable& drawable_;
};
} // namespace gfx
