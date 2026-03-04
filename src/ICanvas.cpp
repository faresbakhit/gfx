export module gfx.canvas;

import gfx.drawable;
import gfx.renderer;
import gfx.types;
import std;

export namespace gfx {
template<typename Derived>
class ICanvas : public IDrawable {
public:
    virtual ~ICanvas()
    {
    }

    virtual void paint() = 0;
    virtual void setTitle(std::string const& title) = 0;

protected:
    ICanvas(ivec2 size, std::unique_ptr<IRenderer<Derived>> renderer)
        : IDrawable(size)
        , renderer_(std::move(renderer))
    {
    }

    std::unique_ptr<IRenderer<Derived>> renderer_;
};

} // namespace gfx
