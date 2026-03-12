// import gfx.canvas.sdl;
import gfx.canvas.x11;
import gfx.drawable;
import gfx.math;
import gfx.renderer;
import gfx.types;
import gfx.vec;
import std;

using namespace gfx::types;

template<typename Drawable>
class TriangleRenderer : public gfx::IRenderer<Drawable> {
private:
    struct Triangle {
        ivec2 v1, v2, v3;
    };

    enum class State {
        Idle,
        FirstVertexSet,
        SecondVertexSet,
    };

    ivec2 mousePos_;
    std::vector<Triangle> triangles_;
    Triangle activeTriangle_;
    State state_ = State::Idle;

    void drawLine(ivec2 a, ivec2 b, vec4 c)
    {
        auto& drawable = this->getDrawable();
        if (std::abs(b.y - a.y) < std::abs(b.x - a.x)) {
            if (a.x > b.x) {
                std::swap(a, b);
            }
            i32 dx = b.x - a.x;
            i32 dy = b.y - a.y;
            i32 yi = 1;
            if (dy < 0) {
                yi = -1;
                dy = -dy;
            }
            i32 d = 2 * dy - dx;
            i32 c1 = 2 * (dy - dx);
            i32 c2 = 2 * dy;
            i32 y = a.y;
            i32 x = a.x;
            while (x <= b.x) {
                drawable.put({ x, y }, c);
                if (d > 0) {
                    y = y + yi;
                    d = d + c1;
                } else {
                    d = d + c2;
                }
                x++;
            }
        } else {
            if (a.y > b.y) {
                std::swap(a, b);
            }
            i32 dx = b.x - a.x;
            i32 dy = b.y - a.y;
            i32 xi = 1;
            if (dx < 0) {
                xi = -1;
                dx = -dx;
            }
            i32 d = 2 * dx - dy;
            i32 c1 = 2 * (dx - dy);
            i32 c2 = 2 * dx;
            i32 x = a.x;
            i32 y = a.y;
            while (y <= b.y) {
                drawable.put({ x, y }, c);
                if (d > 0) {
                    x = x + xi;
                    d = d + c1;
                } else {
                    d = d + c2;
                }
                y++;
            }
        }
    }

public:
    using gfx::IRenderer<Drawable>::IRenderer;
    void render(gfx::time_point) override
    {
        for (auto& triangle : triangles_) {
            drawLine(triangle.v1, triangle.v2, { 0.3f, 0.3f, 0.3f, 1.0f });
            drawLine(triangle.v2, triangle.v3, { 0.3f, 0.3f, 0.3f, 1.0f });
            drawLine(triangle.v1, triangle.v3, { 0.3f, 0.3f, 0.3f, 1.0f });
        }
        switch (state_) {
        case State::Idle:
            break;
        case State::FirstVertexSet:
            drawLine(activeTriangle_.v1, mousePos_, { 1.0f, 0.0f, 0.0f, 1.0f });
            break;
        case State::SecondVertexSet:
            drawLine(activeTriangle_.v1, activeTriangle_.v2, { 1.0f, 0.0f, 0.0f, 1.0f });
            drawLine(activeTriangle_.v2, mousePos_, { 0.0f, 1.0f, 0.0f, 1.0f });
            break;
        }
    }

    void onMouseMotion([[maybe_unused]] vec2 pos) override
    {
        mousePos_ = gfx::map(pos, std::round<f32>);
    }

    void onMouseButtonDown([[maybe_unused]] vec2 pos) override
    {
        switch (state_) {
        case State::Idle:
            activeTriangle_.v1 = gfx::map(pos, std::round<f32>);
            state_ = State::FirstVertexSet;
            break;
        case State::FirstVertexSet:
            activeTriangle_.v2 = gfx::map(pos, std::round<f32>);
            state_ = State::SecondVertexSet;
            break;
        case State::SecondVertexSet:
            activeTriangle_.v3 = gfx::map(pos, std::round<f32>);
            state_ = State::Idle;
            triangles_.push_back(activeTriangle_);
            break;
        }
    }
};

int main()
{
    gfx::x11::run<TriangleRenderer>({ 1000, 1000 });
}
