#pragma once

#include <QWidget>
#include <qwt_polar_plot.h>
#include <qwt_polar_curve.h>
#include <qwt_polar_grid.h>
#include <qwt_polar_marker.h>
#include <qwt_legend.h>
#include <qwt_point_polar.h>
#include <qwt_series_data.h>
#include <vector>
#include <memory>
#include "common.h"
#include "IESLoader.h"
// 自定义极坐标数据类
class PolarSeriesData : public QwtSeriesData<QwtPointPolar>
{
public:
    /** 构造极坐标样本序列，初始化所需成员与默认状态。 */
    PolarSeriesData(const QVector<QwtPointPolar>& points = QVector<QwtPointPolar>())
        : m_points(points)
    {
    }

    /** 设置曲线样本点序列。 */
    void setPoints(const QVector<QwtPointPolar>& points)
    {
        m_points = points;
    }

    /** 返回数据系列的样本数量。 */
    virtual size_t size() const override
    {
        return m_points.size();
    }

    /** 返回指定索引处的样本点。 */
    virtual QwtPointPolar sample(size_t i) const override
    {
        if (i < static_cast<size_t>(m_points.size())) {
            return m_points[i];
        }
        return QwtPointPolar();
    }

    /** 计算数据系列的外接矩形范围。 */
    virtual QRectF boundingRect() const override
    {
        if (m_points.isEmpty()) {
            return QRectF();
        }

        double minRadius = std::numeric_limits<double>::max();
        double maxRadius = -std::numeric_limits<double>::max();

        for (const auto& point : m_points) {
            double radius = point.radius();
            minRadius = std::min(minRadius, radius);
            maxRadius = std::max(maxRadius, radius);
        }

        return QRectF(0, minRadius, 360, maxRadius - minRadius);
    }

private:
    QVector<QwtPointPolar> m_points;
};

// 带填充的极坐标曲线类
class FilledPolarCurve : public QwtPolarCurve
{ 
public:
    /** 构造带填充的极坐标曲线，初始化所需成员与默认状态。 */
    explicit FilledPolarCurve(
        std::shared_ptr<IESLoader> iesLoader,
        const QString& title = QString())
        : QwtPolarCurve(title)
        , m_iesLoader(iesLoader)
        , m_fillBrush(Qt::NoBrush)
        , m_angle(0)/*, m_type(eC0)*/
    {
    }

    /** 设置曲线填充区域的画刷。 */
    void setFillBrush(const QBrush& brush)
    {
        m_fillBrush = brush;
    }

    /** 根据坐标映射绘制自定义图元。 */
    virtual void draw(QPainter* painter,
        const QwtScaleMap& azimuthMap,
        const QwtScaleMap& radialMap,
        const QPointF& pole,
        double radius,
        const QRectF& canvasRect) const override
    {
        // 先调用基类绘制曲线
        QwtPolarCurve::draw(painter, azimuthMap, radialMap, pole, radius, canvasRect);

        // 如果有填充画刷，绘制填充区域
        if (m_fillBrush != Qt::NoBrush && dataSize() > 1)
        {
            painter->save();
            painter->setBrush(m_fillBrush);
            painter->setPen(Qt::NoPen);

            // 创建多边形路径
            QPolygonF polygon;

            // 将极坐标点转换为直角坐标
            for (size_t i = 0; i < dataSize(); ++i)
            {
                QwtPointPolar polarPoint = sample(i);
                double azimuth = azimuthMap.transform(polarPoint.azimuth());
                double radial = radialMap.transform(polarPoint.radius());

                double dx = std::sin(azimuth+ m_angle);
                double dy = -std::cos(azimuth+ m_angle);

                switch ((*m_iesLoader).light.m_IESType)
                {
                case eC0:
                case eC90:
                case eC270:
                {
                    QPointF direction(dx, dy);
                    QPointF point = pole + radial * direction;
                    polygon.append(point);
                }
                break;
                case eC360:
                case eC180:
                {
                    QPointF direction(dx, -dy);
                    QPointF point = pole + radial * direction;
                    polygon.append(point);
                }
                    break;
                case eB_9090:
                case eB090:
                case eA_9090:
                case eA090:
                {
                    QPointF direction(dy, dx);
                    QPointF point = pole + radial * direction;
                    polygon.append(point);
                }
                    break;
                default:
                    break;
                }
            }

            // 如果曲线不封闭，连接到中心点形成封闭区域
            if (!polygon.isEmpty())
            {
                // 连接到中心点
                polygon.append(pole);
                // 再连接回第一个点
                polygon.append(polygon.first());

                // 绘制填充多边形
                painter->drawPolygon(polygon);
            }

            painter->restore();
        }
    }

public:
    std::shared_ptr<IESLoader> m_iesLoader;
    double m_angle;
    QBrush m_fillBrush;
};

class IESLoader;

class IESPolarWidget : public QwtPolarPlot
{
    Q_OBJECT

private:
    std::shared_ptr<IESLoader> m_iesLoader;


private:
public:
    /** 构造IES 极坐标光度图，初始化所需成员与默认状态。 */
    IESPolarWidget(std::shared_ptr<IESLoader> iesLoader, QWidget* parent = nullptr);
    /** 析构IES 极坐标光度图，结束其生命周期及相关资源管理。 */
    ~IESPolarWidget();

    /** 重新加载 IES 数据并刷新当前光度图。 */
    void updateIES(double angle = 0);
    /** 创建绘图区、坐标轴、网格及图例。 */
    void initPlot();

    /** 生成 C0/C180 光强截面的绘图数据。 */
    QVector<QwtPointPolar> generateC0C180Profile(double angle = 0);  // c0-c180
    /** 生成 C90/C270 光强截面的绘图数据。 */
    QVector<QwtPointPolar> generateC90C270Profile(double angle = 0); // c90 - c270

public slots:
    /** 响应蓝色曲线填充状态变化并更新绘图。 */
    void on_chkFillBlue_stateChanged(int value);
    /** 响应红色曲线填充状态变化并更新绘图。 */
    void on_chkFillRed_stateChanged(int value);
    /** 响应红色曲线可见性变化并更新绘图。 */
    void on_chkViewRed_stateChanged(int value);
    /** 响应绿色曲线填充状态变化并更新绘图。 */
    void on_chkFillGreen_stateChanged(int value);
    /** 响应黄色曲线填充状态变化并更新绘图。 */
    void on_chkFillYellow_stateChanged(int value);
    /** 响应黄色曲线可见性变化并更新绘图。 */
    void on_chkViewYellow_stateChanged(int value);
    /** 响应滑块变化，调整光度曲线相关显示参数。 */
    void on_horizontalSlider_valueChanged(int value);
    /** 响应滑块变化，调整光度曲线相关显示参数。 */
    void on_horizontalSlider_2_valueChanged(int value);

private:
    QwtPolarCurve* m_curve0_180 = nullptr;
    QwtPolarCurve* m_curve90_270 = nullptr;
    QwtPolarGrid* m_grid = nullptr;

    QwtLegend* m_legend = nullptr;
    QPen m_pen0_180;
    QPen m_pen90_270;
    QBrush m_brush0_180;
    QBrush m_brush90_270;

};