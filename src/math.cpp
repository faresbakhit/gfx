export module gfx.math;

import std;

export namespace gfx {
using std::sin,
    std::cos,
    std::floor,
    std::ceil,
    std::round,
    std::trunc,
    std::midpoint;

template<std::floating_point F>
[[nodiscard]] constexpr F abs(F const& f)
{
    return std::abs(f);
}

template<std::integral I>
[[nodiscard]] constexpr I abs(I const& i)
{
    return i < I(0) ? -i : i;
}
} // namespace gfx
