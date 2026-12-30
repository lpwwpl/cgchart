#include <QDoubleSpinBox>
#include "SpotDiagramWidget.h"
#include <qwt_plot_renderer.h>
#include <qwt_legend.h>
#include <qwt_plot_layout.h>
#include <qwt_scale_engine.h>
#include <qwt_plot_canvas.h>
#include <cmath>
#include <algorithm>
#include <limits>
#include <QTimer>
#include "SimplePropertyBrowser.h"
#include "QwtPropertyBrowser.h"
#include <QSplitter>
#include <QFileDialog>
// 初始化静态成员变量
constexpr double SpotDiagramPlotter::FIELD_SPACING;
constexpr double SpotDiagramPlotter::LEFT_AXIS_OFFSET;
 
SpotDiagramPlotter::SpotDiagramPlotter(QWidget* parent)
    : QWidget(parent), m_dataScale(20.0), m_isInitialPlot(true),
    m_maxSpotXRange(0.0), m_maxSpotYRange(0.0),
    m_leftScaleDraw(nullptr), m_rightScaleDraw(nullptr)
{
    // 初始化颜色映射
    m_colorMap["RGBOrange"] = QColor(255, 165, 0);
    m_colorMap["RGBYellow"] = QColor(255, 255, 0);
    m_colorMap["RGBGreen"] = QColor(0, 255, 0);
    m_colorMap["RGBCyan"] = QColor(0, 255, 255);

    // 创建界面
    //QVBoxLayout* mainLayout = new QVBoxLayout(this);
    m_toolbar_plot = new PlotBase(this);
    m_plot = m_toolbar_plot->m_plot;
    //m_legend = m_toolbar_plot->m_legend;
    m_grid = m_toolbar_plot->m_grid;
    m_settings = m_toolbar_plot->m_settings;

    // 设置初始大小
    resize(QSize(1280, 960));

    // 设置图表
    setupPlot();

    m_settings = new PlotSettings();
    m_simple_browser = new SimplePropertyBrowser(m_settings, m_plot, m_grid, m_toolbar_plot->m_legend, this);

    // 输入框在回车或失去焦点后才生效，避免输入过程中内容被改写；保留 6 位小数
    for (QDoubleSpinBox* spinBox : m_simple_browser->findChildren<QDoubleSpinBox*>()) {
        spinBox->setKeyboardTracking(false);
        spinBox->setDecimals(6);
    }

    connect(m_toolbar_plot, SIGNAL(signalFitView()), this, SLOT(fitView()));
    connect(m_toolbar_plot, SIGNAL(signalZoomIn()), this, SLOT(zoomIn()));
    connect(m_toolbar_plot, SIGNAL(signalZoomOut()), this, SLOT(zoomOut()));
    connect(m_toolbar_plot, SIGNAL(signalDisplayProperties(int)), this, SLOT(slotDisplayProperties(int)));
    connect(m_simple_browser, &SimplePropertyBrowser::signalUpdateScaleDiv,
        this, &SpotDiagramPlotter::applyManualAxisRanges);
    connect(m_simple_browser, &SimplePropertyBrowser::signalXScaleAxes,
        this, &SpotDiagramPlotter::updateXScaleAxes);
    connect(m_simple_browser, &SimplePropertyBrowser::signalYScaleAxes,
        this, &SpotDiagramPlotter::updateYScaleAxes);
    // 分割器
    m_splitter = new QSplitter(this);
    m_splitter->addWidget(m_toolbar_plot);
    m_splitter->addWidget(m_simple_browser);

    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 0);
    m_simple_browser->setMinimumWidth(300);
    m_simple_browser->setMaximumWidth(400);
    m_splitter->setCollapsible(1, false);
    m_splitter->setSizes({ 900, 300 });

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(m_splitter);
}

SpotDiagramPlotter::~SpotDiagramPlotter()
{
    clearAllCurves();

    // m_leftScaleDraw / m_rightScaleDraw 的所有权已经交给 QwtPlot。
    // QwtScaleWidget/QwtPlot 会在销毁时负责释放它们，不能在这里再次 delete。
    m_leftScaleDraw = nullptr;
    m_rightScaleDraw = nullptr;
}


bool SpotDiagramPlotter::loadDataFromFile(const QString& filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    // 清除现有数据
    m_spotData.clear();
    m_fieldRMS.clear();
    m_field100.clear();
    m_airyX.clear();
    m_airyY.clear();
    m_spotCenters.clear();
    clearAllCurves();
    m_fieldData.clear();
    m_originalFieldCenters.clear();

    QTextStream in(&file);
    bool inDataSection = false;

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();

        // 检查是否进入RMS数据部分
        if (line.contains("RMS") && !line.contains("INDEX")) {
            parseRMSData(in);
            continue;
        }

        // 检查是否进入100%数据部分
        if (line.contains("100%")) {
            parse100PercentData(in);
            continue;
        }

        // 检查是否进入AIRY数据部分
        if (line.contains("AIRY")) {
            parseAiryData(in);
            continue;
        }

        // 检查是否进入数据部分
        if (line.startsWith("INDEX")) {
            inDataSection = true;
            continue;
        }

        if (line.startsWith("#") || line.isEmpty()) {
            continue;
        }

        if (inDataSection) {
            parseDataLine(line);
        }
    }

    file.close();

    // 按视场索引分组存储数据
    for (const SpotData& data : m_spotData) {
        m_fieldData[data.fieldIndex].append(data);
    }

    return true;
}

void SpotDiagramPlotter::parseRMSData(QTextStream& in)
{
    // 读取接下来的三行RMS值
    for (int i = 0; i < 3; i++) {
        QString line = in.readLine().trimmed();
        bool ok;
        double rmsValue = line.toDouble(&ok);
        if (ok) {
            m_fieldRMS.append(rmsValue);
        }
    }
}

void SpotDiagramPlotter::parse100PercentData(QTextStream& in)
{
    // 读取接下来的三行100%直径值
    for (int i = 0; i < 3; i++) {
        QString line = in.readLine().trimmed();
        bool ok;
        double hundredValue = line.toDouble(&ok);
        if (ok) {
            m_field100.append(hundredValue);
        }
    }
}

void SpotDiagramPlotter::parseAiryData(QTextStream& in)
{
    // 跳过RX RY标题行
    in.readLine();

    // 读取三行Airy直径数据
    for (int i = 0; i < 3; i++) {
        QString line = in.readLine().trimmed();
        QStringList parts = line.split(QRegExp("\\s+"), QString::SkipEmptyParts);
        if (parts.size() >= 2) {
            bool ok1, ok2;
            double airyX = parts[0].toDouble(&ok1);
            double airyY = parts[1].toDouble(&ok2);
            if (ok1 && ok2) {
                m_airyX.append(airyX);
                m_airyY.append(airyY);
            }
        }
    }
}

void SpotDiagramPlotter::parseDataLine(const QString& line)
{
    QStringList parts = line.split(QRegExp("\\s+"), QString::SkipEmptyParts);
    if (parts.size() < 7) return;

    bool ok;
    SpotData data;

    data.index = parts[0].toInt(&ok);
    if (!ok) return;

    data.x = parts[1].toDouble(&ok);
    if (!ok) return;

    data.y = parts[2].toDouble(&ok);
    if (!ok) return;

    data.fieldIndex = parts[3].toInt(&ok);
    if (!ok) return;

    data.waveIndex = parts[4].toInt(&ok);
    if (!ok) return;

    data.wavelength = parts[5].toDouble(&ok);
    if (!ok) return;

    data.colorName = parts[6];

    m_spotData.append(data);
}

void SpotDiagramPlotter::setupPlot()
{
    // 启用右侧坐标轴
    m_plot->enableAxis(QwtPlot::yRight, true);

    // 设置网格
    m_grid->setPen(QPen(Qt::gray, 0, Qt::DotLine));

    // 添加缩放功能 - 右键拖拽矩形放大
    m_zoomer = new QwtPlotZoomer(QwtPlot::xBottom, QwtPlot::yLeft,
        m_plot->canvas());
    m_zoomer->setRubberBandPen(QPen(Qt::darkBlue, 2, Qt::SolidLine));
    m_zoomer->setTrackerPen(QPen(Qt::darkBlue));
    m_zoomer->setRubberBand(QwtPicker::RectRubberBand);
    m_zoomer->setTrackerMode(QwtPicker::ActiveOnly);

    // 设置鼠标模式：右键用于拖拽矩形放大
    m_zoomer->setMousePattern(QwtEventPattern::MouseSelect1, Qt::RightButton);
    m_zoomer->setMousePattern(QwtEventPattern::MouseSelect2, Qt::RightButton, Qt::ControlModifier);
    m_zoomer->setMousePattern(QwtEventPattern::MouseSelect3, Qt::RightButton, Qt::AltModifier);

    // 连接缩放信号
    connect(m_zoomer, &QwtPlotZoomer::zoomed, this, [this]() {
        m_settings->xAxis.autoRange = false;
        m_settings->yAxis.autoRange = false;
        updateLabelsForCurrentView();
        });

    // 设置缩放器的缩放栈最大深度
    m_zoomer->setMaxStackDepth(10);

    // 添加平移功能 - 左键移动
    m_panner = new MyPlotPanner(m_plot->canvas());
    // 设置左键为平移
    m_panner->setMouseButton(Qt::LeftButton);


    m_magnifier = new MyPlotMagnifier(m_plot->canvas());
    connect(m_magnifier, &MyPlotMagnifier::zoomed, this, &SpotDiagramPlotter::onZoomed);

    // 连接平移信号
    connect(m_panner, &MyPlotPanner::panFinished, this, [this]() {
        const QwtScaleDiv xDiv = m_plot->axisScaleDiv(QwtPlot::xBottom);
        const QwtScaleDiv yDiv = m_plot->axisScaleDiv(QwtPlot::yLeft);
        // 误差取范围的千分之一，单纯点击不算改变视图
        if (qAbs(xDiv.lowerBound() - m_initialXMin) > qAbs(xDiv.range()) * 1e-3) {
            m_settings->xAxis.autoRange = false;
        }
        if (qAbs(yDiv.lowerBound() - m_initialYMin) > qAbs(yDiv.range()) * 1e-3) {
            m_settings->yAxis.autoRange = false;
        }
        updateLabelsForCurrentView();
        });

    // 设置自动重绘
    m_plot->setAutoReplot(true);

    m_plot->canvas()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_plot->canvas(), &QWidget::customContextMenuRequested,
        this, &SpotDiagramPlotter::showContextMenu);
    // 安装事件过滤器
    m_plot->canvas()->installEventFilter(this);
}
void SpotDiagramPlotter::onZoomed()
{
    // 放大器已经改过一次范围，和滚动前的宽度比较得到滚轮方向
    const double currentWidth = m_plot->axisScaleDiv(QwtPlot::xBottom).range();
    const double previousWidth = m_initialXMax - m_initialXMin;

    // 向上滚动放大，向下滚动缩小
    if (currentWidth < previousWidth) {
        zoomOut();
    }
    else if (currentWidth > previousWidth) {
        zoomIn();
    }
}
QString SpotDiagramPlotter::getFieldName(int fieldIndex) const
{
    switch (fieldIndex) {
    case 0: return "F1";
    case 1: return "F2";
    case 2: return "F3";
    default: return QString("视场%1").arg(fieldIndex + 1);
    }
}

void SpotDiagramPlotter::clearAllCurves()
{
    // 清除所有曲线
    for (auto it = m_fieldCurves.begin(); it != m_fieldCurves.end(); ++it) {
        for (QwtPlotCurve* curve : it.value()) {
            curve->detach();
            delete curve;
        }
    }
    m_fieldCurves.clear();

    // 清除所有标记
    for (auto it = m_fieldMarkers.begin(); it != m_fieldMarkers.end(); ++it) {
        for (QwtPlotMarker* marker : it.value()) {
            marker->detach();
            delete marker;
        }
    }
    m_fieldMarkers.clear();
}

void SpotDiagramPlotter::calculateSpotDataRange()
{
    m_maxSpotXRange = 0.0;
    m_maxSpotYRange = 0.0;

    // 对于每个视场，计算其点列相对于中心的最大X和Y偏离
    for (auto it = m_fieldData.begin(); it != m_fieldData.end(); ++it) {
        const QVector<SpotData>& data = it.value();
        if (data.isEmpty()) continue;

        // 计算该视场的中心
        double centerX, centerY;
        calculateSpotCenter(data, centerX, centerY);

        // 计算该视场点列的最大X和Y偏离
        double maxXRangeForField = 0.0;
        double maxYRangeForField = 0.0;
        for (const SpotData& spot : data) {
            double dx = fabs(spot.x - centerX);
            double dy = fabs(spot.y - centerY);
            maxXRangeForField = qMax(maxXRangeForField, dx);
            maxYRangeForField = qMax(maxYRangeForField, dy);
        }

        // 更新全局最大范围
        m_maxSpotXRange = qMax(m_maxSpotXRange, maxXRangeForField);
        m_maxSpotYRange = qMax(m_maxSpotYRange, maxYRangeForField);
    }

    // 如果没有数据，设置一个默认范围
    if (m_maxSpotXRange <= 0) m_maxSpotXRange = 1.0;
    if (m_maxSpotYRange <= 0) m_maxSpotYRange = 1.0;
}

void SpotDiagramPlotter::plotSpotDiagrams()
{
    // 清除现有图形
    clearAllCurves();

    // 获取视场索引并排序
    QList<int> fieldIndices = m_fieldData.keys();
    std::sort(fieldIndices.begin(), fieldIndices.end());

    // 只取前3个视场
    int maxFields = qMin(3, fieldIndices.size());

    // 计算点列的实际范围
    calculateSpotDataRange();

    // 设置坐标轴范围
    // 每个点列在Y方向上的范围（从中心到边缘）
    double singleSpotYRange = m_maxSpotYRange * m_dataScale;

    // 每个点列在X方向上的范围
    double singleSpotXRange = m_maxSpotXRange * m_dataScale;

    // Y轴：3组点列，每组Y中心间隔3.4
    // 第一个点列中心在Y=0，第二个在Y=3.4，第三个在Y=6.8
    // Y轴范围需要包含所有点列
    double yMin = -singleSpotYRange;  // 第一个点列的最低点
    double yMax = (maxFields - 1) * FIELD_SPACING + singleSpotYRange;  // 最后一个点列的最高点

    // X轴：为Y轴范围的1/3
    double totalYRange = yMax - yMin;
    double totalXRange = totalYRange / 2.0;
    double xMin = -totalXRange / 2.0;
    double xMax = totalXRange / 2.0;

    // 存储点列中心坐标
    m_spotCenters.clear();
    m_originalFieldCenters.clear();

    // 为每个视场创建图形
    for (int i = 0; i < maxFields; i++) {
        int fieldIndex = fieldIndices[i];
        QString fieldName = getFieldName(fieldIndex);

        // 计算垂直偏移：每个点列的Y中心位置
        double verticalOffset = i * FIELD_SPACING;

        // 保存原始的中心位置
        m_originalFieldCenters[fieldIndex] = verticalOffset;

        // 计算点列中心（原始中心坐标）
        double centerX, centerY;
        calculateSpotCenter(m_fieldData[fieldIndex], centerX, centerY);
        m_spotCenters[fieldIndex] = qMakePair(centerX /** m_dataScale*/, centerY /** m_dataScale*/); // 中心坐标扩大

        // 添加点数据到图表（数据扩大并居中）
        addSpotDataToPlot(m_fieldData[fieldIndex], verticalOffset, fieldName, fieldIndex, centerX, centerY);
    }
    int index = 0;
    for (auto v : m_fieldCurves.values())
    {
        QVector<QwtPlotCurve*> curves = v;
        for (auto curve : curves)
        {
            MTFLine line;
            line.curve = curve;
            line.index = index;
            const QwtSymbol* sym = curve->symbol();
            QPen pen = sym->pen();
            line.m_style.pointColor = pen.color();
            line.m_style.pointStyle = QwtSymbol::Ellipse;
            line.m_style.pointSize = pen.width();
            line.m_style.lineStyle = (Qt::PenStyle)(Qt::CustomDashLine + 1);
            line.m_style.pointFilled = true;
            line.m_style.fillPointStyle = eSmallEllipse;
            m_settings->m_lines[index] = line;
            index++;
        }
    }


    m_simple_browser->updateLineCombo();
    m_simple_browser->setCurrentCurve(0);
    // 设置坐标轴范围
    m_plot->setAxisScale(QwtPlot::xBottom, xMin, xMax);
    m_plot->setAxisScale(QwtPlot::yLeft, yMin, yMax);
    m_plot->setAxisScale(QwtPlot::yRight, yMin, yMax);

    // 新数据默认使用自动范围
    m_settings->xAxis.autoRange = true;
    m_settings->yAxis.autoRange = true;

    // 保存初始视图范围
    saveInitialView();

    // 添加信息到刻度
    addInfoToTicks();

    // 同步左右Y轴刻度
    synchronizeAxisTicks();

    // 标记初始绘制完成
    m_isInitialPlot = false;

    // 重新绘制
    m_plot->replot();

    // 把实际坐标范围同步到属性面板
    updateAxesSettings();
}

void SpotDiagramPlotter::addSpotDataToPlot(const QVector<SpotData>& data, double verticalOffset,
    const QString& fieldName, int fieldIndex, double centerX, double centerY)
{
    if (data.isEmpty()) return;

    // 按颜色分组数据
    QMap<QString, QVector<QPointF>> colorData;

    for (const SpotData& spot : data) {
        QPointF point;
        // 点列居中：将每个点减去其视场中心
        point.setX((spot.x - centerX) * m_dataScale); // X坐标减去中心并扩大
        // Y坐标减去中心并扩大，然后添加垂直偏移
        point.setY((spot.y - centerY) * m_dataScale + verticalOffset);
        colorData[spot.colorName].append(point);
    }

    // 为每种颜色创建曲线
    for (auto it = colorData.begin(); it != colorData.end(); ++it) {
        const QString& colorName = it.key();
        const QVector<QPointF>& points = it.value();
  
        QwtPlotCurve* curve = new QwtPlotCurve(fieldName + " - " + colorName);

        // 设置数据
        QPolygonF polygon;
        for (const QPointF& point : points) {
            polygon.append(point);
        }
        curve->setSamples(polygon);

        // 设置颜色和样式
        QColor color = m_colorMap.value(colorName, Qt::black);
        curve->setPen(QPen(color, 0, Qt::NoPen)); // 无连线
        curve->setSymbol(new QwtSymbol(QwtSymbol::Ellipse,
            QBrush(color),
            QPen(color, 1),
            QSize(4, 4)));

        // 附加到图表
        curve->attach(m_plot);

        // 存储曲线对象
        m_fieldCurves[fieldIndex].append(curve);
        //line.curve = curve;
        //line.index = index;
        //line.m_style.pointColor = color;
        //line.m_style.pointStyle = QwtSymbol::Ellipse;
        //line.m_style.pointSize = 4;     
        //line.m_style.lineStyle = (Qt::PenStyle)(Qt::CustomDashLine + 1);
        //line.m_style.fillPointStyle = eSmallEllipse;
        //m_settings->m_lines[index] = line;
      
    }
}

void SpotDiagramPlotter::calculateSpotCenter(const QVector<SpotData>& data, double& centerX, double& centerY)
{
    if (data.isEmpty()) {
        centerX = 0;
        centerY = 0;
        return;
    }

    double sumX = 0, sumY = 0;
    for (const SpotData& spot : data) {
        sumX += spot.x;
        sumY += spot.y;
    }

    centerX = sumX / data.size();
    centerY = sumY / data.size();
}

void SpotDiagramPlotter::addInfoToTicks()
{
    // 获取视场索引并排序
    QList<int> fieldIndices = m_fieldData.keys();
    std::sort(fieldIndices.begin(), fieldIndices.end());

    // 只取前3个视场
    int maxFields = qMin(3, fieldIndices.size());

    // 准备左侧刻度位置和标签
    m_currentLeftTickLabels.clear();
    m_currentRightTickLabels.clear();

    for (int i = 0; i < maxFields; i++) {
        int fieldIndex = fieldIndices[i];
        double verticalOffset = i * FIELD_SPACING;  // 每个点列的Y中心位置
        QPair<double, double> center = m_spotCenters[fieldIndex];

        // 左侧刻度标签 - 显示视场名称和原始中心坐标（加上偏移量）
        // 左侧Y坐标加上偏移量 LEFT_AXIS_OFFSET
        QString leftLabel = QString("%1\nX:%2\nY:%3")
            .arg(getFieldName(fieldIndex))
            .arg(center.first, 0, 'f', 4)
            .arg(center.second + i* FIELD_SPACING /*LEFT_AXIS_OFFSET*/, 0, 'f', 4); // Y坐标加上偏移量
        m_currentLeftTickLabels[verticalOffset] = leftLabel;

        // 右侧刻度标签 - 显示RMS和100%直径
        if (fieldIndex < m_fieldRMS.size() && fieldIndex < m_field100.size()) {
            QString rightLabel = QString("%1\nRMS:%2\n100%:%3")
                .arg(getFieldName(fieldIndex))
                .arg(m_fieldRMS[fieldIndex] /** m_dataScale*/, 0, 'f', 4)
                .arg(m_field100[fieldIndex] /** m_dataScale*/, 0, 'f', 4);
            m_currentRightTickLabels[verticalOffset] = rightLabel;
        }
    }
}

void SpotDiagramPlotter::synchronizeAxisTicks()
{
    // QwtPlot::setAxisScaleDraw() 接管传入对象的所有权。
    // 重新设置时，旧的 ScaleDraw 会由 QwtScaleWidget 自动释放，
    // 因此这里不能手工 delete 旧对象。
    MultiLineScaleDraw* leftScaleDraw =
        new MultiLineScaleDraw(m_currentLeftTickLabels);
    MultiLineScaleDraw* rightScaleDraw =
        new MultiLineScaleDraw(m_currentRightTickLabels);

    m_plot->setAxisScaleDraw(QwtPlot::yLeft, leftScaleDraw);
    m_plot->setAxisScaleDraw(QwtPlot::yRight, rightScaleDraw);

    m_leftScaleDraw = leftScaleDraw;
    m_rightScaleDraw = rightScaleDraw;

    // 设置刻度标签样式
    m_plot->axisWidget(QwtPlot::yLeft)->setFont(QFont("Arial", 8));
    m_plot->axisWidget(QwtPlot::yRight)->setFont(QFont("Arial", 8));

    // 设置刻度对齐方式
    m_leftScaleDraw->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_rightScaleDraw->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    // 创建只包含点列中心位置的刻度划分
    QList<double> majorTicks;
    QList<double> minorTicks; // 空列表，不显示次要刻度

    // 只添加点列中心位置作为主刻度
    for (double tickPos : m_currentLeftTickLabels.keys()) {
        majorTicks.append(tickPos);
    }

    // 设置刻度划分
    double yMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    double yMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();

    QwtScaleDiv yScaleDiv(yMin, yMax, minorTicks, minorTicks, majorTicks);

    m_plot->setAxisScaleDiv(QwtPlot::yLeft, yScaleDiv);
    m_plot->setAxisScaleDiv(QwtPlot::yRight, yScaleDiv);
}

void SpotDiagramPlotter::reapplyScaleDraws()
{
    // 重新应用自定义刻度绘制
    if (m_leftScaleDraw && m_rightScaleDraw) {
        m_plot->setAxisScaleDraw(QwtPlot::yLeft, m_leftScaleDraw);
        m_plot->setAxisScaleDraw(QwtPlot::yRight, m_rightScaleDraw);
        m_plot->replot();
    }
}

void SpotDiagramPlotter::updateAxisTicks()
{
    // 获取当前Y轴范围
    double yMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    double yMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();

    // 创建只包含点列中心位置的刻度划分
    QList<double> majorTicks;
    QList<double> minorTicks; // 空列表，不显示次要刻度

    QMap<double, QString> leftLabels = m_currentLeftTickLabels;
    QMap<double, QString> rightLabels = m_currentRightTickLabels;

    // 手动范围：按步长生成数值刻度，同时保留视场标签
    const double step = m_settings->yAxis.step;
    if (!m_settings->yAxis.autoRange && step > 0.0 && (yMax - yMin) / step <= 200.0) {
        const double first = std::ceil(yMin / step);
        for (int i = 0; (first + i) * step <= yMax + step * 1e-6; ++i) {
            const double value = (first + i) * step;
            bool nearField = false;
            for (double center : m_currentLeftTickLabels.keys()) {
                if (qAbs(center - value) < step * 0.5) {
                    nearField = true;
                    break;
                }
            }
            if (!nearField) {
                const QString text = QString::number(value, 'g', 6);
                leftLabels[value] = text;
                rightLabels[value] = text;
            }
        }
    }

    if (m_leftScaleDraw && m_rightScaleDraw) {
        m_leftScaleDraw->updateTickLabels(leftLabels);
        m_rightScaleDraw->updateTickLabels(rightLabels);
    }

    // 只添加在范围内的主刻度
    for (double tickPos : leftLabels.keys()) {
        if (tickPos >= yMin && tickPos <= yMax) {
            majorTicks.append(tickPos);
        }
    }

    // 设置刻度划分
    QwtScaleDiv yScaleDiv(yMin, yMax, minorTicks, minorTicks, majorTicks);
	 
    m_plot->setAxisScaleDiv(QwtPlot::yLeft, yScaleDiv);
    m_plot->setAxisScaleDiv(QwtPlot::yRight, yScaleDiv);

    // 重新应用自定义刻度绘制
    reapplyScaleDraws();
}

void SpotDiagramPlotter::handleZoomed(const QRectF&)
{
    // 缩放完成后更新刻度显示
    updateLabelsForCurrentView();
}

void SpotDiagramPlotter::handlePanned(int dx, int dy)
{
    Q_UNUSED(dx);
    Q_UNUSED(dy);

    // 平移完成后更新刻度显示
    updateLabelsForCurrentView();
}

void SpotDiagramPlotter::updateTickLabelPositions()
{
    // 获取当前Y轴范围
    double currentYMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    double currentYMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();

    // 获取视场索引并排序
    QList<int> fieldIndices = m_fieldData.keys();
    std::sort(fieldIndices.begin(), fieldIndices.end());

    int maxFields = qMin(3, fieldIndices.size());

    // 计算当前Y轴的中点位置，用于确定哪些标签应该显示
    double currentYCenter = (currentYMin + currentYMax) / 2.0;

    // 更新标签位置
    QMap<double, QString> newLeftTickLabels;
    QMap<double, QString> newRightTickLabels;

    for (int i = 0; i < maxFields; i++) {
        int fieldIndex = fieldIndices[i];

        // 原始中心位置
        double originalCenter = m_originalFieldCenters[fieldIndex];

        // 计算当前视场中心应该显示的位置
        // 如果视场中心在当前可见范围内，就显示该标签
        if (originalCenter >= currentYMin && originalCenter <= currentYMax) {
            QPair<double, double> center = m_spotCenters[fieldIndex];

            // 左侧标签
            QString leftLabel = QString("%1\nX:%2\nY:%3")
                .arg(getFieldName(fieldIndex))
                .arg(center.first, 0, 'f', 4)
                .arg(center.second + FIELD_SPACING * m_current_factor *i /*LEFT_AXIS_OFFSET*/, 0, 'f', 4);
            newLeftTickLabels[originalCenter] = leftLabel;

            // 右侧标签
            if (fieldIndex < m_fieldRMS.size() && fieldIndex < m_field100.size()) {
                QString rightLabel = QString("%1\nRMS:%2\n100%:%3")
                    .arg(getFieldName(fieldIndex))
                    .arg(m_fieldRMS[fieldIndex] /** m_dataScale*/, 0, 'f', 4)
                    .arg(m_field100[fieldIndex] /** m_dataScale*/, 0, 'f', 4);
                newRightTickLabels[originalCenter] = rightLabel;
            }
        }
    }

    m_currentLeftTickLabels = newLeftTickLabels;
    m_currentRightTickLabels = newRightTickLabels;
    m_leftScaleDraw->updateTickLabels(m_currentLeftTickLabels);
    m_rightScaleDraw->updateTickLabels(m_currentRightTickLabels);
}
void SpotDiagramPlotter::updateXScaleAxes()
{
    // 自动范围：恢复数据加载时的原始范围
    m_initialXMin = m_initialXMin_orig;
    m_initialXMax = m_initialXMax_orig;
    m_plot->setAxisScale(QwtPlot::xBottom, m_initialXMin, m_initialXMax);

    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
}
void SpotDiagramPlotter::updateAxesSettings()
{
    m_settings->xAxis.min = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    m_settings->xAxis.max = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();
    m_settings->yAxis.min = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    m_settings->yAxis.max = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
    QwtScaleDiv temp = m_plot->axisScaleDiv(QwtPlot::xBottom);
    QList<double> ticks = temp.ticks(QwtScaleDiv::MajorTick);
    if (m_settings->xAxis.autoRange && ticks.size() >= 2)
        m_settings->xAxis.step = ticks[1] - ticks[0];
    temp = m_plot->axisScaleDiv(QwtPlot::yLeft);
    ticks = temp.ticks(QwtScaleDiv::MajorTick);
    if (m_settings->yAxis.autoRange && ticks.size() >= 2)
        m_settings->yAxis.step = ticks[1] - ticks[0];

    m_simple_browser->blockSignals(true);
    m_simple_browser->applyXAxisSettings();
    m_simple_browser->applyYAxisSettings();
    m_simple_browser->blockSignals(false);

    //更新当前的范围
    m_initialXMin = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    m_initialXMax = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();

    m_initialYMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    m_initialYMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
}
void SpotDiagramPlotter::updateYScaleAxes()
{
    m_current_factor = 1;
    m_initialYMin = m_initialYMin_orig;
    m_initialYMax = m_initialYMax_orig;

    m_plot->setAxisScale(QwtPlot::yLeft, m_initialYMin, m_initialYMax);
    m_plot->setAxisScale(QwtPlot::yRight, m_initialYMin, m_initialYMax);

    // 更新点列位置
    updateSpotPositions();

    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
}
void SpotDiagramPlotter::applyManualAxisRanges()
{
    if (!m_plot || !m_settings) return;

    if (!m_settings->xAxis.autoRange &&
        m_settings->xAxis.max > m_settings->xAxis.min)
    {
        m_plot->axisScaleEngine(QwtPlot::xBottom)->setAttribute(QwtScaleEngine::Floating, true);
        m_plot->setAxisScale(QwtPlot::xBottom,
            m_settings->xAxis.min, m_settings->xAxis.max,
            m_settings->xAxis.step > 0.0 ? m_settings->xAxis.step : 0.0);
    }

    if (!m_settings->yAxis.autoRange &&
        m_settings->yAxis.max > m_settings->yAxis.min)
    {
        m_plot->axisScaleEngine(QwtPlot::yLeft)->setAttribute(QwtScaleEngine::Floating, true);
        m_plot->axisScaleEngine(QwtPlot::yRight)->setAttribute(QwtScaleEngine::Floating, true);
        m_plot->setAxisScale(QwtPlot::yLeft,
            m_settings->yAxis.min, m_settings->yAxis.max,
            m_settings->yAxis.step > 0.0 ? m_settings->yAxis.step : 0.0);
        m_plot->setAxisScale(QwtPlot::yRight,
            m_settings->yAxis.min, m_settings->yAxis.max,
            m_settings->yAxis.step > 0.0 ? m_settings->yAxis.step : 0.0);
    }

    updateTickLabelPositions();
    updateAxisTicks();
    m_plot->replot();

    // 记录当前视图，供后续缩放使用
    m_initialXMin = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    m_initialXMax = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();
    m_initialYMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    m_initialYMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
}

void SpotDiagramPlotter::updateLabelsForCurrentView()
{
    // 更新标签位置
    updateTickLabelPositions();

    // 更新刻度显示
    updateAxisTicks();

    // 重新绘制
    m_plot->replot();

    updateAxesSettings();
}

void SpotDiagramPlotter::updateSpotPositions()
{
    // 获取当前Y轴范围
    double currentYMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    double currentYMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
    double currentYRange = currentYMax - currentYMin;

    // 获取视场索引并排序
    QList<int> fieldIndices = m_fieldCurves.keys();
    std::sort(fieldIndices.begin(), fieldIndices.end());

    int maxFields = qMin(3, fieldIndices.size());

    // 计算原始的Y轴总范围
    double singleSpotYRange = m_maxSpotYRange * m_dataScale;
    double originalYMin = -singleSpotYRange;
    double originalYMax = (maxFields - 1) * FIELD_SPACING + singleSpotYRange;
    double originalYRange = originalYMax - originalYMin;

    // 计算缩放因子
    double yScaleFactor = currentYRange / originalYRange;

    // 计算垂直偏移（考虑当前缩放因子）
    QMap<int, double> verticalOffsets;
    for (int i = 0; i < maxFields; i++) {
        int fieldIndex = fieldIndices[i];
        double originalOffset = i * FIELD_SPACING;
        verticalOffsets[fieldIndex] = currentYMin + (originalOffset - originalYMin) * yScaleFactor;
    }

    // 更新每个视场的点列位置
    for (auto it = m_fieldCurves.begin(); it != m_fieldCurves.end(); ++it) {
        int fieldIndex = it.key();
        double verticalOffset = verticalOffsets[fieldIndex];

        // 获取该视场的原始数据
        const QVector<SpotData>& fieldSpotData = m_fieldData[fieldIndex];

        // 计算该视场的中心
        double centerX, centerY;
        calculateSpotCenter(fieldSpotData, centerX, centerY);

        // 重新计算该视场下所有曲线的数据
        for (QwtPlotCurve* curve : it.value()) {
            // 按颜色重新分组数据
            QMap<QString, QVector<QPointF>> colorData;

            for (const SpotData& spot : fieldSpotData) {
                QPointF point;
                // 点列居中：将每个点减去其视场中心
                point.setX((spot.x - centerX) * m_dataScale); // X坐标减去中心并扩大
                point.setY((spot.y - centerY) * m_dataScale + verticalOffset); // Y坐标减去中心并扩大，然后添加新的垂直偏移

                // 根据曲线名称判断颜色
                if (curve->title().text().contains(spot.colorName)) {
                    colorData[spot.colorName].append(point);
                }
            }

            // 更新曲线数据
            for (auto colorIt = colorData.begin(); colorIt != colorData.end(); ++colorIt) {
                QPolygonF polygon;
                for (const QPointF& point : colorIt.value()) {
                    polygon.append(point);
                }
                curve->setSamples(polygon);
            }
        }
    }

    // 更新标签位置
    updateTickLabelPositions();

    // 更新刻度显示
    updateAxisTicks();
}

bool SpotDiagramPlotter::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_plot->canvas()) {
        // 处理鼠标释放事件，确保平移完成后更新标签
        if (event->type() == QEvent::MouseButtonRelease) {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                // 左键释放，可能是平移结束
                QTimer::singleShot(50, this, &SpotDiagramPlotter::updateLabelsForCurrentView);
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SpotDiagramPlotter::showContextMenu(const QPoint& pos)
{
    QMenu menu(this);
    menu.addAction(tr("重置视图"), this, &SpotDiagramPlotter::fitView);
    menu.addAction(tr("图例在左侧"), [this]() { setLegendPosition(true); });
    menu.addAction(tr("图例在右侧"), [this]() { setLegendPosition(false); });
    menu.addAction(m_toolbar_plot->m_legend->isVisible() ? tr("隐藏图例") : tr("显示图例"),
        [this]() { showLegend(!m_toolbar_plot->m_legend->isVisible()); });
    //menu.addAction(tr("清除选择"), this, &SpotDiagramPlotter::clearAllSelections);
    menu.addSeparator();
    menu.addAction(tr("保存SVG..."), [this]() {
        QString fn = QFileDialog::getSaveFileName(this, tr("保存SVG"), "", tr("SVG (*.svg)"));
        if (!fn.isEmpty()) m_toolbar_plot->saveAsSVG(fn);
        });
    menu.exec(m_plot->canvas()->mapToGlobal(pos));
}

void SpotDiagramPlotter::saveInitialView()
{
    // 保存初始视图范围
    QwtScaleDiv xScaleDiv = m_plot->axisScaleDiv(QwtPlot::xBottom);
    QwtScaleDiv yScaleDiv = m_plot->axisScaleDiv(QwtPlot::yLeft);

    m_initialXMin = xScaleDiv.lowerBound();
    m_initialXMax = xScaleDiv.upperBound();
    m_initialYMin = yScaleDiv.lowerBound();
    m_initialYMax = yScaleDiv.upperBound();

    m_initialXMin_orig = xScaleDiv.lowerBound();
    m_initialXMax_orig = xScaleDiv.upperBound();
    m_initialYMin_orig = yScaleDiv.lowerBound();
    m_initialYMax_orig = yScaleDiv.upperBound();

    m_current_factor = 1;
}

void SpotDiagramPlotter::restoreInitialView()
{
    m_initialXMin = m_initialXMin_orig;
    m_initialXMax = m_initialXMax_orig;
    m_initialYMin = m_initialYMin_orig;
    m_initialYMax = m_initialYMax_orig;

    // 恢复初始视图范围
    m_plot->setAxisScale(QwtPlot::xBottom, m_initialXMin, m_initialXMax);
    m_plot->setAxisScale(QwtPlot::yLeft, m_initialYMin, m_initialYMax);
    m_plot->setAxisScale(QwtPlot::yRight, m_initialYMin, m_initialYMax);

    m_current_factor = 1;

    // 更新点列位置
    updateSpotPositions();

    // 重新绘制
    m_plot->replot();
}

void SpotDiagramPlotter::setLegendPosition(bool leftSide)
{
    m_settings->legend.position = leftSide ? QwtPlot::LeftLegend : QwtPlot::RightLegend;
    m_simple_browser->applyLegendSettings();
}

void SpotDiagramPlotter::showLegend(bool show)
{
    m_settings->legend.visible = show;
    m_simple_browser->applyLegendSettings();
}
void SpotDiagramPlotter::zoomIn()
{
    m_settings->xAxis.autoRange = false;
    m_settings->yAxis.autoRange = false;

    //m_plot->setAxisScale(QwtPlot::xBottom,
    //    m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound() * 0.9,
    //    m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound() * 0.9);
    //m_plot->setAxisScale(QwtPlot::yLeft,
    //    m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound() * 0.9,
    //    m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound() * 0.9);
    //m_plot->replot();

    //m_settings->xAxis.min = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    //m_settings->xAxis.max = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();

    //m_settings->yAxis.min = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    //m_settings->yAxis.max = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();

    //m_simple_browser->applyXAxisSettings();
    //m_simple_browser->applyYAxisSettings();


    m_initialXMin = m_initialXMin * 0.9;
    m_initialXMax = m_initialXMax * 0.9;
    m_initialYMax = m_initialYMax * 0.9;
    m_initialYMin = m_initialYMin * 0.9;
    // 恢复初始视图范围
    m_plot->setAxisScale(QwtPlot::xBottom, m_initialXMin, m_initialXMax);
    m_plot->setAxisScale(QwtPlot::yLeft, m_initialYMin, m_initialYMax);
    m_plot->setAxisScale(QwtPlot::yRight, m_initialYMin, m_initialYMax);
    // 更新点列位置
    m_current_factor = m_current_factor * 0.9;

    updateTickLabelPositions();
    updateAxisTicks();

    m_plot->replot();
    updateAxesSettings();
}

void SpotDiagramPlotter::zoomOut()
{
    m_settings->xAxis.autoRange = false;
    m_settings->yAxis.autoRange = false;

    //m_plot->setAxisScale(QwtPlot::xBottom,
    //    m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound() * 1.1,
    //    m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound() * 1.1);
    //m_plot->setAxisScale(QwtPlot::yLeft,
    //    m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound() * 1.1,
    //    m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound() * 1.1);
    //m_plot->replot();

    //m_settings->xAxis.min = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    //m_settings->xAxis.max = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();

    //m_settings->yAxis.min = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    //m_settings->yAxis.max = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();

    //m_simple_browser->applyXAxisSettings();
    //m_simple_browser->applyYAxisSettings();

    m_initialXMin = m_initialXMin * 1.1;
    m_initialXMax = m_initialXMax * 1.1;
    m_initialYMax = m_initialYMax * 1.1;
    m_initialYMin = m_initialYMin * 1.1;
    // 恢复初始视图范围
    m_plot->setAxisScale(QwtPlot::xBottom, m_initialXMin, m_initialXMax);
    m_plot->setAxisScale(QwtPlot::yLeft, m_initialYMin, m_initialYMax);
    m_plot->setAxisScale(QwtPlot::yRight, m_initialYMin, m_initialYMax);

    m_current_factor = m_current_factor * 1.1;

    updateTickLabelPositions();
    updateAxisTicks();

    m_plot->replot();

    updateAxesSettings();
}

void SpotDiagramPlotter::fitView()
{
    m_settings->xAxis.autoRange = true;
    m_settings->yAxis.autoRange = true;
    //autoScaleAxes();
    //m_plot->replot();
    // 重置到初始视图
    restoreInitialView();

    // 重新应用自定义刻度绘制
    reapplyScaleDraws();

    m_plot->replot();

    updateAxesSettings();
}

void SpotDiagramPlotter::autoScaleAxes()
{
    double minX = std::numeric_limits<double>::max();
    double maxX = std::numeric_limits<double>::lowest();
    double minY = std::numeric_limits<double>::max();
    double maxY = std::numeric_limits<double>::lowest();
    bool hasData = false;
    for (const MTFLine& line : m_settings->m_lines) {
        if (!line.m_style.visible || line.data.isEmpty()) continue;
        hasData = true;
        for (const QPointF& p : line.data) {
            if (p.x() < minX) minX = p.x();
            if (p.x() > maxX) maxX = p.x();
            if (p.y() < minY) minY = p.y();
            if (p.y() > maxY) maxY = p.y();
        }
    }
    if (hasData) {
        double xMargin = (maxX - minX) * 0.05;
        double yMargin = (maxY - minY) * 0.05;
        if (xMargin <= 0) xMargin = 1.0;
        if (yMargin <= 0) yMargin = 0.1;

        m_plot->setAxisScale(QwtPlot::xBottom, minX - xMargin, maxX + xMargin);
        m_plot->setAxisScale(QwtPlot::yLeft, std::max(0.0, minY - yMargin), maxY + yMargin);
        QwtScaleDiv temp = m_plot->axisScaleDiv(QwtPlot::xBottom);
        QList<double> ticks = temp.ticks(QwtScaleDiv::MajorTick);
        m_settings->xAxis.min = minX - xMargin;
        m_settings->xAxis.max = maxX + xMargin;
        if (ticks.size() >= 2)
        m_settings->xAxis.step = ticks[1] - ticks[0];


        m_settings->yAxis.min = minY - yMargin;
        m_settings->yAxis.max = maxY + yMargin;
        temp = m_plot->axisScaleDiv(QwtPlot::yLeft);
        ticks = temp.ticks(QwtScaleDiv::MajorTick);
        if (ticks.size() >= 2)
        m_settings->yAxis.step = ticks[1] - ticks[0];

    }
    else {
        m_settings->xAxis.min = m_defaultXMin;
        m_settings->xAxis.max = m_defaultXMax;

        m_settings->yAxis.min = m_defaultYMin;
        m_settings->yAxis.max = m_defaultYMax;
    }
    m_simple_browser->applyXAxisSettings();
    m_simple_browser->applyYAxisSettings();
}
void SpotDiagramPlotter::slotDisplayProperties(int value)
{
    m_simple_browser->setVisible(value);
}
bool SpotDiagramPlotter::setData(
    std::shared_ptr<odesSolverDataStruct::dotChart> pChartData)
{
    if (!pChartData || pChartData->dotList.empty()) {
        return false;
    }

    m_spotData.clear();
    m_fieldData.clear();
    m_fieldRMS.clear();
    m_field100.clear();
    m_airyX.clear();
    m_airyY.clear();
    m_spotCenters.clear();
    m_originalFieldCenters.clear();
    clearAllCurves();


    /*
     * demo 中 fieldDotCase 的约定：
     *   radiusX             -> RMS
     *   radiusY             -> 100%
     *   originPoint.x()/y() -> AIRY RX/RY
     *
     * fieldIndex 用作 QVector 下标，因此赋值前必须先 resize。
     */
    int maxFieldIndex = -1;
    for (const auto& fieldCase : pChartData->fieldDotList) {
        if (fieldCase && fieldCase->fieldIndex >= 0) {
            maxFieldIndex = std::max(maxFieldIndex, fieldCase->fieldIndex);
        }
    }

    for (const auto& dot : pChartData->dotList) {
        if (dot && dot->viewFieldIndex >= 0) {
            maxFieldIndex = std::max(maxFieldIndex, dot->viewFieldIndex);
        }
    }

    if (maxFieldIndex >= 0) {
        const int fieldCount = maxFieldIndex + 1;
        m_fieldRMS.resize(fieldCount);
        m_field100.resize(fieldCount);
        m_airyX.resize(fieldCount);
        m_airyY.resize(fieldCount);

        std::fill(m_fieldRMS.begin(), m_fieldRMS.end(), 0.0);
        std::fill(m_field100.begin(), m_field100.end(), 0.0);
        std::fill(m_airyX.begin(), m_airyX.end(), 0.0);
        std::fill(m_airyY.begin(), m_airyY.end(), 0.0);
    }

    for (const auto& fieldCase : pChartData->fieldDotList) {
        if (!fieldCase) {
            continue;
        }

        const int fieldIndex = fieldCase->fieldIndex;
        if (fieldIndex < 0 || fieldIndex >= m_fieldRMS.size()) {
            continue;
        }

        m_fieldRMS[fieldIndex] = fieldCase->radiusX;
        m_field100[fieldIndex] = fieldCase->radiusY;
        m_airyX[fieldIndex] = fieldCase->originPoint.x();
        m_airyY[fieldIndex] = fieldCase->originPoint.y();
    }

    int index = 0;
    for (const auto& dot : pChartData->dotList) {
        if (!dot || dot->viewFieldIndex < 0) {
            continue;
        }

        SpotData data;
        data.index = index++;
        data.x = dot->X;
        data.y = dot->Y;
        data.fieldIndex = dot->viewFieldIndex;
        data.waveIndex = dot->waveIndex;
        data.wavelength = dot->waveLength;

        if (!dot->color.name.empty()) {
            data.colorName = QString::fromStdString(dot->color.name);
        }
        else {
            const QColor color = QColor::fromRgbF(
                dot->color.red,
                dot->color.green,
                dot->color.blue);
            data.colorName = color.name();
        }

        m_spotData.append(data);
        m_fieldData[data.fieldIndex].append(data);
    }

    if (m_spotData.isEmpty() || m_fieldData.isEmpty()) {
        return false;
    }

    plotSpotDiagrams();
    return true;
}
