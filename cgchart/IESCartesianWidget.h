#pragma once
#include <QWidget>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_legend.h>
#include <qwt_plot_zoomer.h>
#include <qwt_plot_panner.h>
#include <qwt_plot_magnifier.h>
#include <vector>
#include <memory>
#include <qwt_scale_map.h>
#include <QPainter>

class IESLoader;

class IESCartesianWidget : public QwtPlot
{
    Q_OBJECT

private:
    std::shared_ptr<IESLoader> m_iesLoader;

public:
    /** 构造IES 直角坐标光度图，初始化所需成员与默认状态。 */
    IESCartesianWidget(std::shared_ptr<IESLoader> iesLoader, QWidget* parent = nullptr);
    /** 析构IES 直角坐标光度图，结束其生命周期及相关资源管理。 */
    ~IESCartesianWidget();

    /** 重新加载 IES 数据并刷新当前光度图。 */
    void updateIES(double angle = 0);
    /** 创建绘图区、坐标轴、网格及图例。 */
    void initPlot();

    /** 生成 C0/C180 光强截面的绘图数据。 */
    std::vector<QPointF> generateC0C180Profile(double angle = 0);  // c0-c180
    /** 生成 C90/C270 光强截面的绘图数据。 */
    std::vector<QPointF> generateC90C270Profile(double angle = 0); // c90-c270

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
    // 自定义曲线类，支持填充
    class FilledCurve : public QwtPlotCurve
    {
    public:
        /** 构造带填充的普通曲线，初始化所需成员与默认状态。 */
        explicit FilledCurve(const QString& title = QString())
            : QwtPlotCurve(title)
            , m_fillBrush(Qt::NoBrush)
        {
        }

        /** 设置曲线填充区域的画刷。 */
        void setFillBrush(const QBrush& brush)
        {
            m_fillBrush = brush;
        }

        /** 绘制曲线并根据配置绘制填充区域。 */
        virtual void drawCurve(QPainter* painter, int style,
            const QwtScaleMap& xMap,
            const QwtScaleMap& yMap,
            const QRectF& canvasRect,
            int from,
            int to) const override
        {
            // 先绘制填充
            if (m_fillBrush != Qt::NoBrush && dataSize() > 1)
            {
                drawFilled(painter, xMap, yMap, from, to);
            }

            // 然后绘制曲线
            QwtPlotCurve::drawCurve(painter, style, xMap, yMap, canvasRect, from, to);
        }

    private:
        /** 绘制光强曲线与基线之间的填充区域。 */
        void drawFilled(QPainter* painter,
            const QwtScaleMap& xMap,
            const QwtScaleMap& yMap,
            int from, int to) const
        {
            painter->save();
            painter->setBrush(m_fillBrush);
            painter->setPen(Qt::NoPen);

            QPolygonF polygon;

            // 添加数据点
            for (int i = from; i <= to; ++i)
            {
                const QPointF sample = data()->sample(i);
                const double x = xMap.transform(sample.x());
                const double y = yMap.transform(sample.y());
                polygon.append(QPointF(x, y));
            }

            // 创建封闭区域
            if (!polygon.isEmpty())
            {
                // 连接到X轴形成封闭区域
                QPointF lastPoint = polygon.last();
                polygon.append(QPointF(lastPoint.x(), yMap.transform(0)));

                QPointF firstPoint = polygon.first();
                polygon.append(QPointF(firstPoint.x(), yMap.transform(0)));

                // 绘制填充多边形
                painter->drawPolygon(polygon);
            }

            painter->restore();
        }

        QBrush m_fillBrush;
    };

    FilledCurve* m_curve0_180 = nullptr;
    FilledCurve* m_curve90_270 = nullptr;
    QwtPlotGrid* m_grid = nullptr;

    QPen m_pen0_180;
    QPen m_pen90_270;
    QBrush m_brush0_180;
    QBrush m_brush90_270;

    // 缩放和平移工具
    QwtPlotZoomer* m_zoomer = nullptr;
    QwtPlotPanner* m_panner = nullptr;
    QwtPlotMagnifier* m_magnifier = nullptr;
};