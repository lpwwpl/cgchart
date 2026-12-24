#pragma once
#include <QWidget>
#include <QVector>
#include <QPointF>
#include <memory>
#include "tiny_ies.hpp"
#include "contours.h"
#include <qwt_plot.h>
#include <qwt_plot_spectrogram.h>
#include <qwt_color_map.h>
#include <qwt_scale_widget.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_marker.h>
#include <qwt_plot_legenditem.h>



// 等照度线
struct IsoluxCurve {
    double illuminanceLevel;
    std::vector<QPointF> points;
    QColor color;
};

// 自定义颜色映射
class IESColorMap : public QwtLinearColorMap
{
public:
    /** 构造IES 光度颜色映射，初始化所需成员与默认状态。 */
    IESColorMap()
        : QwtLinearColorMap(Qt::blue, Qt::red)
    {
        // 设置颜色渐变
        addColorStop(0.0, Qt::blue);
        addColorStop(0.25, QColor(0, 255, 255));   // 青色
        addColorStop(0.5, Qt::green);
        addColorStop(0.75, Qt::yellow);
        addColorStop(1.0, Qt::red);
    }
};

// 用于QwtPlotSpectrogram的数据类
class IlluminanceRasterData : public QwtRasterData
{
public:
    /** 构造照度栅格数据对象，初始化所需成员与默认状态。 */
    IlluminanceRasterData()
        : m_gridSize(0)
        , m_halfRange(0)
    {
        // 初始化默认区间
        m_xInterval = QwtInterval(-10, 10);
        m_yInterval = QwtInterval(-10, 10);
        m_zInterval = QwtInterval(0, 1000);
    }

    /** 析构照度栅格数据对象，结束其生命周期及相关资源管理。 */
    virtual ~IlluminanceRasterData() {}

    /** 设置输入数据及其范围，供当前图表或栅格绘制使用。 */
    void setData(const std::vector<std::vector<double>>& data, double halfRange) {
        m_data = data;
        m_gridSize = data.size();
        m_halfRange = halfRange;

        if (m_gridSize > 0) {
            // 设置X轴和Y轴的范围
            m_xInterval = QwtInterval(-m_halfRange, m_halfRange);
            m_yInterval = QwtInterval(-m_halfRange, m_halfRange);

            // 计算Z轴范围（照度值范围）
            double minZ = std::numeric_limits<double>::max();
            double maxZ = std::numeric_limits<double>::lowest();

            for (const auto& row : data) {
                for (double value : row) {
                    if (value < minZ) minZ = value;
                    if (value > maxZ) maxZ = value;
                }
            }

            // 确保范围有效
            if (minZ > maxZ) {
                minZ = 0;
                maxZ = 1;
            }
            else if (minZ == maxZ) {
                maxZ = minZ + 1;
            }

            m_zInterval = QwtInterval(minZ, maxZ);
        }
    }

    // 实现纯虚函数 interval
    /** 返回栅格在指定坐标轴上的数据区间。 */
    virtual QwtInterval interval(Qt::Axis axis) const override {
        switch (axis) {
        case Qt::XAxis:
            return m_xInterval;
        case Qt::YAxis:
            return m_yInterval;
        case Qt::ZAxis:
            return m_zInterval;
        default:
            return QwtInterval();
        }
    }

    /** 获取给定坐标或索引对应的数值。 */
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

    // 可选：实现更高效的边界框检查
    /** 返回栅格数据的建议像素范围。 */
    virtual QRectF pixelHint(const QRectF& area) const override {
        Q_UNUSED(area);
        if (m_gridSize == 0)
            return QRectF();

        double cellWidth = m_xInterval.width() / m_gridSize;
        double cellHeight = m_yInterval.width() / m_gridSize;
        return QRectF(m_xInterval.minValue(), m_yInterval.minValue(),
            cellWidth, cellHeight);
    }

private:
    std::vector<std::vector<double>> m_data;
    int m_gridSize;
    double m_halfRange;
    QwtInterval m_xInterval;
    QwtInterval m_yInterval;
    QwtInterval m_zInterval;
};

class IESLoader;

class IESIsoWidget : public QwtPlot
{
    Q_OBJECT

private:
    std::shared_ptr<IESLoader> m_iesLoader;

public:
    /** 构造IES 等照度绘图控件，初始化所需成员与默认状态。 */
    IESIsoWidget(std::shared_ptr<IESLoader> iesLoader, QWidget* parent = nullptr);
    /** 析构IES 等照度绘图控件，结束其生命周期及相关资源管理。 */
    ~IESIsoWidget();

    /** 初始化等照度绘图区及其显示配置。 */
    void Init();

    /** 更新 XY 平面对应的等照度或光度图数据。 */
    void updateIESXY(double distance, double halfmap);
    /** 更新 YZ 平面对应的等照度或光度图数据。 */
    void updateIESYZ(double distance, double halfmap);
    /** 更新 XZ 平面对应的等照度或光度图数据。 */
    void updateIESXZ(double distance, double halfmap);

    /** 更新 XY 平面对应的等照度或光度图数据。 */
    void updateIESXY_(double distance, double halfmap);
    /** 更新 YZ 平面对应的等照度或光度图数据。 */
    void updateIESYZ_(double distance, double halfmap);
    /** 更新 XZ 平面对应的等照度或光度图数据。 */
    void updateIESXZ_(double distance, double halfmap);

    /** 根据当前模型数据和配置更新绘图区。 */
    void updatePlot();

    // 计算函数
    //void calculateXZPlaneIlluminance();
    //void calculateYZPlaneIlluminance();
    //void calculateXYPlaneIlluminance();
    //void calculateXZ_PlaneIlluminance();
    //void calculateYZ_PlaneIlluminance();
    //void calculateXY_PlaneIlluminance();

    // 照度计算
    //double calculateIlluminanceAtPoint(double x, double y, double z);
    //double calculateIlluminanceAtPoint_(double x, double y, double z);

    // 设置网格可见性
    /** 控制网格是否可见。 */
    void setGridVisible(bool visible) {
        m_grid->setVisible(visible);
        replot();
    }

    // 设置等值线级别数量
    //void setLevelSize(int levelSize) {
    //    m_levelSize = levelSize;
    //}

    //// 设置点数
    //void setNumPoints(int numPoints) {
    //    m_numOfPoints = numPoints;
    //}

private:
    //void updateColorMapData();
    /** 销毁当前绘图项并清除关联的数据。 */
    void clearPlot();

public:
    // Qwt组件
    QwtPlotSpectrogram* m_spectrogram;
    QwtPlotGrid* m_grid;
    QwtScaleWidget* m_colorScale;
    IlluminanceRasterData* m_rasterData;

    // 数据
    //double calculationWidth;
    //double gridSpacing;
    //double maxIlluminance;
    //double minIlluminance;

    //std::vector<double> illuminanceLevels;
    std::vector<IsoluxCurve> isoluxCurves;
    //std::vector<IlluminancePoint> illuminanceGrid;
    //std::vector<std::vector<double>> illuminanceGriddata;

    //double fixtureX;
    //double fixtureY;
    //double fixtureZ;
    //int m_levelSize;
    //bool m_bUseGrid;
    //int m_numOfPoints;

    std::vector<QwtPlotCurve*> m_contourCurves;  // 存储等值线曲线
    IESColorMap* m_colorMap;                     // 颜色映射
};