#include "IESIsoWidget.h"
#include "IESLoader.h"
#include <qwt_plot_canvas.h>
#include <qwt_plot_layout.h>
#include <qwt_plot_renderer.h>
#include <qwt_scale_draw.h>
#include <qwt_scale_engine.h>
#include <qwt_legend.h>
#include <qwt_plot_shapeitem.h>
#include <qwt_painter.h>
#include <QDebug>
#include <QPainter>
#include <cmath>
#include <algorithm>
#include <limits>

/** 构造IES 等照度绘图控件，初始化所需成员与默认状态。 */
IESIsoWidget::IESIsoWidget(std::shared_ptr<IESLoader> iesLoader, QWidget* parent)
    : QwtPlot(parent)
    , m_iesLoader(iesLoader)
    , m_spectrogram(nullptr)
    , m_grid(nullptr)
    , m_colorScale(nullptr)
    , m_rasterData(nullptr)
    , m_colorMap(nullptr)
{
    Init();
}

/** 析构IES 等照度绘图控件，结束其生命周期及相关资源管理。 */
IESIsoWidget::~IESIsoWidget()
{
    clearPlot();
	m_rasterData = nullptr;
	m_colorMap = nullptr;
    //if (m_rasterData) {
    //    delete m_rasterData;
    //}
    //if (m_colorMap) {
    //    delete m_colorMap;
    //}
}

/** 初始化等照度绘图区及其显示配置。 */
void IESIsoWidget::Init()
{
    // 设置画布
    QwtPlotCanvas* canvas = new QwtPlotCanvas();
    canvas->setFrameStyle(QFrame::Box | QFrame::Plain);
    canvas->setLineWidth(1);
    canvas->setPalette(Qt::white);
    setCanvas(canvas);

    // 设置坐标轴范围
    setAxisScale(QwtPlot::xBottom, -10, 10);
    setAxisScale(QwtPlot::yLeft, -10, 10);

    // 启用右侧坐标轴用于颜色标尺
    enableAxis(QwtPlot::yRight);
    axisWidget(QwtPlot::yRight)->setColorBarEnabled(true);

    // 创建颜色映射
    m_colorMap = new IESColorMap();

    // 创建网格
    m_grid = new QwtPlotGrid();
    m_grid->enableX(true);
    m_grid->enableY(true);

    m_grid->setMajorPen(QPen(Qt::black, 1, Qt::DotLine));
    //m_grid->setMinorPen(QPen(Qt::lightGray, 1, Qt::DotLine));
    m_grid->attach(this);
    m_grid->setVisible(false);

    // 设置布局
    plotLayout()->setAlignCanvasToScales(true);

    // 设置画布大小策略
    canvas->setMinimumSize(400, 300);

    // 启用交互
    canvas->setCursor(Qt::CrossCursor);
}

/** 销毁当前绘图项并清除关联的数据。 */
void IESIsoWidget::clearPlot()
{
    // 清除等值线曲线
    for (QwtPlotCurve* curve : m_contourCurves) {
        curve->detach();
        delete curve;
    }
    m_contourCurves.clear();

    // 清除光谱图
	if (m_spectrogram) {
		m_spectrogram->detach();
		delete m_spectrogram;
		m_spectrogram = nullptr;
		m_rasterData = nullptr;
	}
}

/** 根据当前模型数据和配置更新绘图区。 */
void IESIsoWidget::updatePlot()
{
    // 清除旧图形
    clearPlot();

    if ((*m_iesLoader).illuminanceGriddata.empty()) {
        qDebug() << "Illuminance data is empty!";
        return;
    }

    double halfRange = (*m_iesLoader).calculationWidth / 2.0;

    // 创建新的光谱图
    m_spectrogram = new QwtPlotSpectrogram("照度分布");
    m_spectrogram->setRenderHint(QwtPlotItem::RenderAntialiased, false);
    //m_spectrogram->setColorMap(m_colorMap);
	m_spectrogram->setColorMap(new IESColorMap());

	axisWidget(QwtPlot::yRight)->setColorMap(QwtInterval((*m_iesLoader).minIlluminance,	(*m_iesLoader).maxIlluminance),m_colorMap);

    // 创建并设置光栅数据
    m_rasterData = new IlluminanceRasterData();
    m_rasterData->setData((*m_iesLoader).illuminanceGriddata, halfRange);
    m_spectrogram->setData(m_rasterData);
    m_spectrogram->attach(this);

    // 设置光谱图的Z值，使其在网格下方
    m_spectrogram->setZ(0);

    double step = halfRange / 10;
    // 设置坐标轴范围
    setAxisScale(QwtPlot::xBottom, -halfRange, halfRange, step);
    setAxisScale(QwtPlot::yLeft, -halfRange, halfRange, step);

    // 更新右侧颜色标尺
    if ((*m_iesLoader).maxIlluminance > (*m_iesLoader).minIlluminance) {
        axisWidget(QwtPlot::yRight)->setColorMap(
            QwtInterval((*m_iesLoader).minIlluminance, (*m_iesLoader).maxIlluminance),
            m_colorMap
        );
        setAxisScale(QwtPlot::yRight, (*m_iesLoader).minIlluminance, (*m_iesLoader).maxIlluminance);
    }

    // 计算等值线
    if ((*m_iesLoader).m_levelSize > 0 && (*m_iesLoader).maxIlluminance > (*m_iesLoader).minIlluminance) {
        double dist = (*m_iesLoader).maxIlluminance - (*m_iesLoader).minIlluminance;
        double step = dist / (*m_iesLoader).m_levelSize;

        std::vector<double> levels;
        for (int i = 1; i < (*m_iesLoader).m_levelSize; i++) {
            levels.push_back((*m_iesLoader).minIlluminance + i * step);
        }
        if (levels.size() < 1)return;
        // 使用MarchingSquares生成等值线
        if (!(*m_iesLoader).illuminanceGriddata.empty()) {
            // 注意：MarchingSquares生成的数据需要修正90°翻转
            MarchingSquares contourPlot((*m_iesLoader).illuminanceGriddata,
                -halfRange, halfRange,
                -halfRange, halfRange);

            std::vector<MarchingSquares::levelPaths> contours = contourPlot.mkIsos(levels);

            // 创建等值线曲线
            for (size_t l = 0; l < contours.size(); l++) {
                for (size_t j = 0; j < contours[l].size(); j++) {
                    if (contours[l][j].size() > 4) {
                        QwtPlotCurve* curve = new QwtPlotCurve();
                        curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
                        curve->setPen(QPen(Qt::black, 1));
                        curve->setBrush(Qt::NoBrush);

                        QPolygonF points;
                        for (size_t i = 0; i < contours[l][j].size(); i++) {
                            // 修正90°翻转：交换x和y坐标
                            double x = contours[l][j][i].x();  // 原y坐标作为x坐标
                            double y = contours[l][j][i].y();  // 原x坐标作为y坐标
                            points << QPointF(x, y);
                        }

                        // 闭合曲线
                        if (points.size() > 2) {
                            points << points.first();
                        }

                        curve->setSamples(points);
                        curve->attach(this);
                        curve->setZ(10);  // 等值线在颜色映射之上

                        m_contourCurves.push_back(curve);
                    }
                }
            }
        }
    }
    //    //显示网格线
    if ((*m_iesLoader).m_bUseGrid)
    {
        m_grid->setVisible(true);
    }
    else
    {
        m_grid->setVisible(false);
    }
    // 重新绘制
    replot();

    qDebug() << "Plot updated. Illuminance range:" << (*m_iesLoader).minIlluminance << "-" << (*m_iesLoader).maxIlluminance;
}


// 同时需要更新 IESIsoWidget.h 中的 IlluminanceRasterData::value 函数：
// 由于我们修改了数据存储顺序（y作为第一维，x作为第二维），
// 我们需要相应地修改 value 函数中的索引计算

// 在 IESIsoWidget.h 中修改 IlluminanceRasterData 类的 value 函数：
/*
virtual double value(double x, double y) const override {
    if (m_data.empty() || m_gridSize == 0)
        return 0.0;

    // 检查是否在数据范围内
    if (x < m_xInterval.minValue() || x > m_xInterval.maxValue() ||
        y < m_yInterval.minValue() || y > m_yInterval.maxValue()) {
        return 0.0;
    }

    // 将坐标转换为网格索引
    // 注意：由于我们修改了数据存储顺序（y作为第一维，x作为第二维）
    // 所以这里需要：
    // - 用y得到第一维索引（j）
    // - 用x得到第二维索引（i）
    double normalizedX = (x - m_xInterval.minValue()) / m_xInterval.width();
    double normalizedY = (y - m_yInterval.minValue()) / m_yInterval.width();

    int i = static_cast<int>(normalizedX * (m_gridSize - 1));  // x方向，第二维
    int j = static_cast<int>(normalizedY * (m_gridSize - 1));  // y方向，第一维

    i = qBound(0, i, static_cast<int>(m_gridSize) - 1);
    j = qBound(0, j, static_cast<int>(m_gridSize) - 1);

    return m_data[j][i];  // 第一维是y，第二维是x
}
*/

/** 更新 XY 平面对应的等照度或光度图数据。 */
void IESIsoWidget::updateIESXY(double distance, double halfmap)
{
    (*m_iesLoader).fixtureX = 0;
    (*m_iesLoader).fixtureY = 0;
    (*m_iesLoader).fixtureZ = distance;
    (*m_iesLoader).calculationWidth = halfmap * 2;

    if ((*m_iesLoader).light.candela.size() < 1)
        return;

    (*m_iesLoader).calculateXYPlaneIlluminance();
    updatePlot();
}

/** 更新 YZ 平面对应的等照度或光度图数据。 */
void IESIsoWidget::updateIESYZ(double distance, double halfmap)
{
    (*m_iesLoader).fixtureX = distance;
    (*m_iesLoader).fixtureY = 0;
    (*m_iesLoader).fixtureZ = 0;
    (*m_iesLoader).calculationWidth = halfmap * 2;

    if ((*m_iesLoader).light.candela.size() < 1)
        return;

    //if()
    (*m_iesLoader).calculateYZPlaneIlluminance();
    updatePlot();
}

/** 更新 XZ 平面对应的等照度或光度图数据。 */
void IESIsoWidget::updateIESXZ(double distance, double halfmap)
{
    (*m_iesLoader).fixtureX = 0;
    (*m_iesLoader).fixtureY = distance;
    (*m_iesLoader).fixtureZ = 0;
    (*m_iesLoader).calculationWidth = halfmap * 2;

    if ((*m_iesLoader).light.candela.size() < 1)
        return;

    (*m_iesLoader).calculateXZPlaneIlluminance();
    updatePlot();
}

/** 更新 XY 平面对应的等照度或光度图数据。 */
void IESIsoWidget::updateIESXY_(double distance, double halfmap)
{
    (*m_iesLoader).fixtureX = 0;
    (*m_iesLoader).fixtureY = 0;
    (*m_iesLoader).fixtureZ = distance;
    (*m_iesLoader).calculationWidth = halfmap * 2;

    if ((*m_iesLoader).light.candela.size() < 1)
        return;

    (*m_iesLoader).calculateXY_PlaneIlluminance();
    updatePlot();
}

/** 更新 YZ 平面对应的等照度或光度图数据。 */
void IESIsoWidget::updateIESYZ_(double distance, double halfmap)
{
    (*m_iesLoader).fixtureX = distance;
    (*m_iesLoader).fixtureY = 0;
    (*m_iesLoader).fixtureZ = 0;
    (*m_iesLoader).calculationWidth = halfmap * 2;

    if ((*m_iesLoader).light.candela.size() < 1)
        return;

    (*m_iesLoader).calculateYZ_PlaneIlluminance();
    updatePlot();
}

/** 更新 XZ 平面对应的等照度或光度图数据。 */
void IESIsoWidget::updateIESXZ_(double distance, double halfmap)
{
    (*m_iesLoader).fixtureX = 0;
    (*m_iesLoader).fixtureY = distance;
    (*m_iesLoader).fixtureZ = 0;
    (*m_iesLoader).calculationWidth = halfmap * 2;

    if ((*m_iesLoader).light.candela.size() < 1)
        return;

    (*m_iesLoader).calculateXZ_PlaneIlluminance();
    updatePlot();
}