export module gfx.drawable;

import gfx.types;
import std;

export namespace gfx {
class IDrawable {
public:
    virtual ~IDrawable()
    {
    }

    virtual void put(ivec2 pos, vec4 color) = 0;

    inline ivec2 size() const { return size_; }

protected:
    explicit IDrawable(ivec2 size)
        : size_(size)
    {
    }

    ivec2 size_;
};
} // namespace gfx
