#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include "cgchartExport.h"
// Shared, Qt-independent forward and inverse numeric mapping for both the
// legend and Qwt spectrograms. Color palette stops are always in [0, 1].
namespace ColorBarScale
{
enum class Mode { Linear, Log };

/** 判断当前配色节点或数值映射配置是否有效。 */
inline bool isValid(Mode mode)
{
    return mode == Mode::Linear || mode == Mode::Log;
}

// A positive log ratio, calculated stably even for very narrow or wide ranges.
/** 计算对数比例，避免直接相除的溢出问题。 */
inline double logRatio(double high, double low)
{
    const double relative = (high - low) / low;
    return std::isfinite(relative) ? std::log1p(relative)
                                   : std::log(high) - std::log(low);
}

class CGCHART_API Mapping
{
public:
    /** 构造数值映射对象，初始化所需成员与默认状态。 */
    Mapping(double minimum, double maximum, Mode mode)
        : m_min(minimum), m_max(maximum), m_width(maximum - minimum)
    {
        if (!std::isfinite(m_min) || !std::isfinite(m_max)
            || !std::isfinite(m_width) || m_width <= 0.0 || !isValid(mode))
            return;

        m_valid = true;
        if (mode == Mode::Linear)
            return;

        if (m_min > 0.0)
        {
            m_kind = Kind::Positive;
            m_logWidth = logRatio(m_max, m_min);
        }
        else if (m_max < 0.0)
        {
            // A mirrored logarithm keeps negative numbers in numeric order.
            m_kind = Kind::Negative;
            m_logWidth = logRatio(-m_min, -m_max);
        }
        else
        {
            // Zero cannot be represented by an ordinary logarithm. Use a
            // smooth signed-log transform with a range-relative scale so all
            // values, including 0, remain finite and monotonically ordered.
            m_kind = Kind::Symmetric;
            m_threshold = std::max(std::max(std::abs(m_min), std::abs(m_max)) * 1e-3,
                                   std::numeric_limits<double>::denorm_min());
            m_logMinimum = signedLog(m_min);
            m_logWidth = signedLog(m_max) - m_logMinimum;
        }
    }

    /** 检查当前数值映射参数是否有效。 */
    bool valid() const { return m_valid; }
    /** 检查给定范围和映射模式是否与当前配置相同。 */
    bool matches(double minimum, double maximum) const
    {
        return m_min == minimum && m_max == maximum;
    }

    /** 将实际数值换算为归一化位置。 */
    double position(double value) const
    {
        if (!m_valid || !std::isfinite(value))
            return std::numeric_limits<double>::quiet_NaN();
        if (value <= m_min)
            return 0.0;
        if (value >= m_max)
            return 1.0;

        double position = 0.0;
        switch (m_kind)
        {
        case Kind::Linear:
            position = (value - m_min) / m_width;
            break;
        case Kind::Positive:
            position = logRatio(value, m_min) / m_logWidth;
            break;
        case Kind::Negative:
            // log(|min|/|value|) / log(|min|/|max|)
            position = logRatio(-m_min, -value) / m_logWidth;
            break;
        case Kind::Symmetric:
            position = (signedLog(value) - m_logMinimum) / m_logWidth;
            break;
        }
        return std::min(std::max(position, 0.0), 1.0);
    }

    /** 根据归一化位置反算映射数值。 */
    double valueAt(double position) const
    {
        if (!m_valid || !std::isfinite(position))
            return std::numeric_limits<double>::quiet_NaN();
        if (position <= 0.0)
            return m_min;
        if (position >= 1.0)
            return m_max;

        double value = 0.0;
        switch (m_kind)
        {
        case Kind::Linear:
            value = m_min + m_width * position;
            break;
        case Kind::Positive:
            value = positiveValue(m_min, position * m_logWidth);
            break;
        case Kind::Negative:
            value = -positiveValue(-m_max, (1.0 - position) * m_logWidth);
            break;
        case Kind::Symmetric:
        {
            const double transformed = m_logMinimum + position * m_logWidth;
            value = std::copysign(m_threshold * std::expm1(std::abs(transformed)), transformed);
            break;
        }
        }
        value = std::min(std::max(value, m_min), m_max);
        return value == 0.0 ? 0.0 : value;
    }

private:
    enum class Kind { Linear, Positive, Negative, Symmetric };

    /** 计算保留符号的对数映射值。 */
    double signedLog(double value) const
    {
        return std::copysign(std::log1p(std::abs(value) / m_threshold), value);
    }

    /** 反算正值对数映射的实际数值。 */
    static double positiveValue(double low, double logOffset)
    {
        // Preserve precision for almost-equal endpoints, and avoid overflow
        // in exp(logOffset) for a wide interval by exponentiating the sum.
        if (logOffset < 0.5)
            return low + low * std::expm1(logOffset);
        return std::exp(std::log(low) + logOffset);
    }

    double m_min;
    double m_max;
    double m_width;
    double m_logMinimum = 0.0;
    double m_logWidth = 0.0;
    double m_threshold = 1.0;
    Kind m_kind = Kind::Linear;
    bool m_valid = false;
};
} // namespace ColorBarScale
