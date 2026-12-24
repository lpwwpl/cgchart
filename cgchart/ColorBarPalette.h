#pragma once

#include <algorithm>
#include <array>
#include <vector>

// Qt-independent palette definitions. Every stop is ordered from min to max.
namespace ColorBarPalette
{
enum class Scheme
{
    BlackToWhiteColor,
    WhiteToBlackColor,
    WhiteToBlackGrayScale,
    BlueToRed,
    RedToBlue,
    BlackToWhiteGrayScale
};

inline const std::array<Scheme, 6>& schemes()
{
    static constexpr std::array<Scheme, 6> values = {{
        Scheme::BlackToWhiteColor, Scheme::WhiteToBlackColor,
        Scheme::WhiteToBlackGrayScale, Scheme::BlueToRed,
        Scheme::RedToBlue, Scheme::BlackToWhiteGrayScale
    }};
    return values;
}

struct Stop
{
    double position;
    int red;
    int green;
    int blue;
};

/** 判断当前配色节点或数值映射配置是否有效。 */
inline bool isValid(Scheme scheme)
{
    const auto& values = schemes();
    return std::find(values.begin(), values.end(), scheme) != values.end();
}

/** 生成颜色节点顺序反转的配色方案。 */
inline std::vector<Stop> reversed(std::vector<Stop> stops)
{
    std::reverse(stops.begin(), stops.end());
    for (auto& stop : stops)
        stop.position = 1.0 - stop.position;
    return stops;
}

/** 获取指定配色方案的颜色节点。 */
inline std::vector<Stop> stops(Scheme scheme)
{
    // Images 1/2: color (not grayscale), fitted to the supplied gradient.
    const std::vector<Stop> blackToWhiteColor = {
        {0.00,   0,   0,  50},
        {0.10,   0,  60, 200},
        {0.25,   0, 200, 255},
        {0.40,   0, 200,   0},
        {0.55, 255, 255,   0},
        {0.70, 255, 150,   0},
        {0.85, 255,   0,   0},
        {1.00, 255, 255, 255}
    };

    // Images 4/5: full rainbow, with green at the center.
    const std::vector<Stop> blueToRed = {
        {0.00,   0,   0, 255},
        {0.25,   0, 255, 255},
        {0.50,   0, 255,   0},
        {0.75, 255, 255,   0},
        {1.00, 255,   0,   0}
    };

    // Images 3/6: pure grayscale, in opposite directions.
    const std::vector<Stop> blackToWhiteGray = {
        {0.00,   0,   0,   0},
        {1.00, 255, 255, 255}
    };

    switch (scheme)
    {
    case Scheme::BlackToWhiteColor:     return blackToWhiteColor;
    case Scheme::WhiteToBlackColor:     return reversed(blackToWhiteColor);
    case Scheme::WhiteToBlackGrayScale: return reversed(blackToWhiteGray);
    case Scheme::BlueToRed:             return blueToRed;
    case Scheme::RedToBlue:             return reversed(blueToRed);
    case Scheme::BlackToWhiteGrayScale: return blackToWhiteGray;
    }
    return blueToRed;
}
} // namespace ColorBarPalette
