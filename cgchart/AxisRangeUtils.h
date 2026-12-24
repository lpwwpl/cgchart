#pragma once

#include "PlotSetting.h"
#include <qwt_plot.h>
#include <qwt_scale_engine.h>
#include <cmath>
#include <algorithm>

// Manual input -> Qwt. Keep this separate from Qwt -> property editor.
namespace AxisRangeUtils {
	/** 检查手动坐标范围和步长是否有限且有效。 */
	inline bool validManual(const PlotSettings::AxisSettings& axis)
	{
		return !axis.autoRange && std::isfinite(axis.min) && std::isfinite(axis.max)
			&& std::isfinite(axis.step) && axis.min < axis.max && axis.step >= 0.0;
	}

	/** 将有效的手动范围、步长和方向应用到指定的坐标轴。 */
	inline bool applyManual(QwtPlot* plot, int id, const PlotSettings::AxisSettings& axis,
		bool inverted = false)
	{
		if (!plot || !validManual(axis)) return false;
		plot->axisScaleEngine(id)->setAttribute(QwtScaleEngine::Floating, true);
		plot->axisScaleEngine(id)->setAttribute(QwtScaleEngine::Inverted, inverted);
		plot->setAxisScale(id, inverted ? axis.max : axis.min, inverted ? axis.min : axis.max, axis.step);
		return true;
	}

	/** 在属性面板确认手动范围后应用坐标轴最大值、最小值和步长。 */
	inline void applyManualRanges(QwtPlot* plot, const PlotSettings& settings)
	{
		applyManual(plot, QwtPlot::xBottom, settings.xAxis, settings.origin == PlotSettings::BottomRight);
		applyManual(plot, QwtPlot::yLeft, settings.yAxis);
		if (plot->axisEnabled(QwtPlot::yRight))
			applyManual(plot, QwtPlot::yRight, settings.yAxis);
		plot->replot();
	}

	/** 从 Qwt 实际刻度范围读取最大值、最小值和主刻度步长。 */
	inline void readRange(QwtPlot* plot, int id, PlotSettings::AxisSettings& axis)
	{
		const QwtScaleDiv div = plot->axisScaleDiv(id);
		axis.min = std::min(div.lowerBound(), div.upperBound());
		axis.max = std::max(div.lowerBound(), div.upperBound());
		const QList<double> ticks = div.ticks(QwtScaleDiv::MajorTick);
		if (ticks.size() >= 2)
			axis.step = std::abs(ticks[1] - ticks[0]);
	}

	// Changing origin is a view operation, not a manual edit. Keep numeric
	// minimum/maximum ordered while Qwt displays the reversed X axis.
	/** 调整坐标原点或坐标轴方向。 */
	inline void applyOrigin(QwtPlot* plot, PlotSettings& settings)
	{
		const auto set = [&](int id, PlotSettings::AxisSettings& axis, bool reversed) {
			const QwtScaleDiv div = plot->axisScaleDiv(id);
			double lo = std::min(div.lowerBound(), div.upperBound());
			double hi = std::max(div.lowerBound(), div.upperBound());
			if (settings.origin == PlotSettings::Center) {
				const double half = (hi - lo) / 2.0;
				lo = -half; hi = half;
			}
			plot->axisScaleEngine(id)->setAttribute(QwtScaleEngine::Inverted, reversed);
			plot->setAxisScale(id, reversed ? hi : lo, reversed ? lo : hi,
				axis.autoRange ? 0.0 : axis.step);
			axis.min = lo; axis.max = hi;
		};
		set(QwtPlot::xBottom, settings.xAxis, settings.origin == PlotSettings::BottomRight);
		set(QwtPlot::yLeft, settings.yAxis, false);
		if (plot->axisEnabled(QwtPlot::yRight)) {
			const auto& y = settings.yAxis;
			plot->setAxisScale(QwtPlot::yRight, y.min, y.max, y.autoRange ? 0.0 : y.step);
		}
		plot->replot();
		if (settings.xAxis.autoRange)
			readRange(plot, QwtPlot::xBottom, settings.xAxis);
		if (settings.yAxis.autoRange)
			readRange(plot, QwtPlot::yLeft, settings.yAxis);
	}
}
