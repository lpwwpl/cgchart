#include "FootprintWidget.h"
#include <QDebug>
#include <QRegularExpression>
#include <QPainter>
#include <cmath>
#include <limits>
#include <algorithm>
#include <qwt_text.h>
#include <QSplitter>
#include <qwt_scale_div.h>
#include "DataStruct.h"
#include <qwt_scale_engine.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

FootprintWidget::FootprintWidget(QWidget* parent)
    : QWidget(parent)
    , m_plot(nullptr)
    , m_panner(nullptr)
    , m_magnifier(nullptr)
    , m_grid(nullptr)
    //,m_
{


    // 设置图表
    setupPlot();
    setupInteractions();

    setMinimumSize(960, 640);
}

FootprintWidget::~FootprintWidget()
{
    clearAllCurves();
}

void FootprintWidget::setupPlot()
{
    // 创建QwtPlot实例
    //m_plot = new QwtPlot(this);
    m_toolBar_plot = new PlotBase(this);
    m_plot = m_toolBar_plot->m_plot;

    m_grid = m_toolBar_plot->m_grid;
    //m_legend = m_toolBar_plot->m_legend;
    m_settings = m_toolBar_plot->m_settings;
    connect(m_toolBar_plot, SIGNAL(signalFitView()), this, SLOT(fitView()));
    connect(m_toolBar_plot, SIGNAL(signalZoomIn()), this, SLOT(zoomIn()));
    connect(m_toolBar_plot, SIGNAL(signalZoomOut()), this, SLOT(zoomOut()));
    connect(m_toolBar_plot, SIGNAL(signalDisplayProperties(int)), this, SLOT(slotDisplayProperties(int)));
    m_simple_browser = new QwtPropertyBrowser(m_settings, m_plot, m_grid, m_toolBar_plot->m_legend, this);

	bool rrr = connect(m_simple_browser, &QwtPropertyBrowser::signalUpdateScaleDiv, this, &FootprintWidget::updateXY);
	  
    //connect(m_simple_browser, SIGNAL(signalUpdateScaleDiv()), this, SLOT(applyManualAxisRanges()));
    connect(m_simple_browser, SIGNAL(signalXScaleAxes()), this, SLOT(updateXScaleAxes()));
    connect(m_simple_browser, SIGNAL(signalYScaleAxes()), this, SLOT(updateYScaleAxes()));


    // 设置画布背景
    m_plot->setCanvasBackground(Qt::white);
    //m_plot->canvas()->setPaintAttribute(QwtPlotCanvas::BackingStore, true);

    // 设置标题
    QwtText title("Footprint Limits on Surface 1");
    title.setFont(QFont("sans", 12, QFont::Bold));
    m_plot->setTitle(title);

    // 设置坐标轴标签
    m_plot->setAxisTitle(QwtPlot::xBottom, "X Position");
    m_plot->setAxisTitle(QwtPlot::yLeft, "Y Position");

    // 设置坐标轴范围（初始范围，后续会根据数据调整）
    m_plot->setAxisScale(QwtPlot::xBottom, -10, 10);
    m_plot->setAxisScale(QwtPlot::yLeft, -85, 10);

    // 设置网格
    m_grid->enableX(true);
    m_grid->enableY(true);
    m_grid->enableXMin(true);
    m_grid->enableYMin(true);

    // 设置主网格线样式
    QPen majorGridPen(QColor(200, 200, 200), 1, Qt::SolidLine);
    m_grid->setMajorPen(majorGridPen);

    // 设置次网格线样式
    QPen minorGridPen(QColor(220, 220, 220), 1, Qt::DotLine);
    m_grid->setMinorPen(minorGridPen);

    m_grid->attach(m_plot);

    // 设置坐标轴样式
    QPen axisPen(Qt::black, 2);
    //m_plot->setAxisPen(QwtPlot::xBottom, axisPen);
    //m_plot->setAxisPen(QwtPlot::yLeft, axisPen);

    // 设置图例
    //m_legend->setDefaultItemMode(QwtLegendData::Checkable);
    //m_plot->insertLegend(m_legend, QwtPlot::RightLegend);

    //// 设置图例样式
    //m_legend->setFont(QFont("Helvetica", 9));






    //m_simple_browser = new SimplePropertyBrowser(m_settings,m_plot,this);
    // 分割器
    m_splitter = new QSplitter(this);
    m_splitter->addWidget(m_toolBar_plot);
    m_splitter->addWidget(m_simple_browser);

    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 0);
    m_simple_browser->setMinimumWidth(300);
    m_simple_browser->setMaximumWidth(400);
    m_splitter->setCollapsible(1, false);
    m_splitter->setSizes({ 900, 300 });


    // 创建主布局
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);


    mainLayout->addWidget(m_splitter);

    // 启用抗锯齿
    //m_plot->canvas()->setPaintAttribute(QwtPlotCanvas::ImmediatePaint, false);
}

void FootprintWidget::setupInteractions()
{
    // 创建拖拽功能
    m_panner = new MyPlotPanner(m_plot->canvas());
    m_panner->setMouseButton(Qt::LeftButton);

    // 创建缩放功能
    m_magnifier = new MyPlotMagnifier(m_plot->canvas());
    m_magnifier->setMouseButton(Qt::RightButton, Qt::ControlModifier);
    m_magnifier->setWheelFactor(1.1);

    connect(m_panner, &MyPlotPanner::panFinished, this, &FootprintWidget::updateAxesSettings);
    connect(m_magnifier, &MyPlotMagnifier::zoomed, this, &FootprintWidget::updateAxesSettings);
}
void FootprintWidget::updateAxesSettings()
{
    m_settings->xAxis.min = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    m_settings->xAxis.max = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();
    m_settings->yAxis.min = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    m_settings->yAxis.max = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
    QwtScaleDiv temp = m_plot->axisScaleDiv(QwtPlot::xBottom);
    QList<double> ticks = temp.ticks(QwtScaleDiv::MajorTick);
    if (ticks.size() >= 2) {
        m_settings->xAxis.step = ticks[1] - ticks[0];
    }

    temp = m_plot->axisScaleDiv(QwtPlot::yLeft);
    ticks = temp.ticks(QwtScaleDiv::MajorTick);
    if (ticks.size() >= 2) {
        m_settings->yAxis.step = ticks[1] - ticks[0];
    }

    m_simple_browser->blockSignals(true);
    m_simple_browser->applyXAxisSettings();
    m_simple_browser->applyYAxisSettings();
    m_simple_browser->blockSignals(false);

    m_initialXMin = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    m_initialXMax = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();

    m_initialYMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    m_initialYMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
}
void FootprintWidget::clearAllCurves()
{
    // 清理圆曲线
    for (auto curve : m_circleCurves) {
        curve->detach();
        delete curve;
    }
    m_circleCurves.clear();

    // 清理图例曲线
    for (auto curve : m_legendCurves) {
        curve->detach();
        delete curve;
    }
    m_legendCurves.clear();
}

QVector<QPointF> FootprintWidget::createCirclePoints(double centerX, double centerY, double radius, int segments)
{
    QVector<QPointF> points;
    points.reserve(segments + 1);

    for (int i = 0; i <= segments; ++i) {
        double angle = 2.0 * M_PI * i / segments;
        double x = centerX + radius * cos(angle);
        double y = centerY + radius * sin(angle);
        points.append(QPointF(x, y));
    }

    return points;
}

QVector<QPointF> FootprintWidget::createRectanglePoints(double left, double right, double top, double bottom)
{
    QVector<QPointF> points;
    points.reserve(5);

    // 顺时针创建矩形点
    points.append(QPointF(left, top));
    points.append(QPointF(right, top));
    points.append(QPointF(right, bottom));
    points.append(QPointF(left, bottom));
    points.append(QPointF(left, top)); // 闭合矩形

    return points;
}

bool FootprintWidget::loadDataFromFile(const QString& filename)
{
    m_footprintData.clear();

    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Cannot open file:" << filename;
        return false;
    }

    QTextStream in(&file);
    QString line;
    FootprintData currentData;
    bool readingData = false;

    QRegularExpression fieldRegex("Field\\s+(\\w+)");
    QRegularExpression leftRegex("LEFT\\s+([-\\d.]+)");
    QRegularExpression rightRegex("RIGHT\\s+([-\\d.]+)");
    QRegularExpression topRegex("TOP\\s+([-\\d.]+)");
    QRegularExpression bottomRegex("BOTTOM\\s+([-\\d.]+)");
    QRegularExpression radiusRegex("RADIUS\\s+([-\\d.]+)");

    while (!in.atEnd()) {
        line = in.readLine().trimmed();

        if (line.startsWith("Footprint limits on surface")) {
            readingData = true;
            currentData = FootprintData();
            continue;
        }

        if (readingData) {
            QRegularExpressionMatch match;

            if ((match = fieldRegex.match(line)).hasMatch()) {
                currentData.field = match.captured(1);
            }
            else if ((match = leftRegex.match(line)).hasMatch()) {
                currentData.left = match.captured(1).toDouble();
            }
            else if ((match = rightRegex.match(line)).hasMatch()) {
                currentData.right = match.captured(1).toDouble();
            }
            else if ((match = topRegex.match(line)).hasMatch()) {
                currentData.top = match.captured(1).toDouble();
            }
            else if ((match = bottomRegex.match(line)).hasMatch()) {
                currentData.bottom = match.captured(1).toDouble();
            }
            else if ((match = radiusRegex.match(line)).hasMatch()) {
                currentData.radius = match.captured(1).toDouble();

                // 完成一个数据块的读取
                if (!currentData.field.isEmpty()) {
                    m_footprintData.append(currentData);
                }
                readingData = false;
            }
        }
    }

    file.close();

    qDebug() << "Loaded" << m_footprintData.size() << "footprint records";
    for (const auto& data : m_footprintData) {
        qDebug() << "Field:" << data.field
            << "Left:" << data.left << "Right:" << data.right
            << "Top:" << data.top << "Bottom:" << data.bottom
            << "Radius:" << data.radius;
    }

    return !m_footprintData.isEmpty();
}

QColor FootprintWidget::getFieldColor(const QString& field)
{
    static QMap<QString, QColor> colorMap = {
        {"0", Qt::red},
        {"1", Qt::green},
        {"2", Qt::blue},
        {"3", Qt::magenta},
        {"all", Qt::darkYellow}
    };

    return colorMap.value(field, Qt::gray);
}

void FootprintWidget::plotFootprints()
{
    // 清除之前的曲线
    clearAllCurves();

    // 计算总体范围
    for (const FootprintData& data : m_footprintData) {
        if (data.field == "all") {
            // 对于"all"字段，圆心在(0,0)，半径为data.radius
            maxRadius = std::max(maxRadius, std::abs(data.radius));
            minX = std::min(minX, -data.radius);
            maxX = std::max(maxX, data.radius);
            minY = std::min(minY, -data.radius);
            maxY = std::max(maxY, data.radius);
        }
        else {
            // 对于其他字段，计算包围矩形
            minX = std::min(minX, data.left);
            maxX = std::max(maxX, data.right);
            minY = std::min(minY, data.bottom);
            maxY = std::max(maxY, data.top);

            // 计算半径（取矩形半宽和半高中较大的一个）
            double xHalfRange = (data.right - data.left) / 2;
            double yHalfRange = (data.top - data.bottom) / 2;
            double radius = std::max(xHalfRange, yHalfRange);
            maxRadius = std::max(maxRadius, radius);
        }
    }
    int index = 0;
    m_settings->m_lines.clear();
    // 绘制每个Footprint
    for (const FootprintData& data : m_footprintData) {
        QColor color = getFieldColor(data.field);
        QColor fillColor = color;
        fillColor.setAlpha(50); // 半透明填充

        QwtPlotCurve* circleCurve = nullptr;
        if (data.field == "all") {
            // 绘制整个视场的圆
            QVector<QPointF> circlePoints = createCirclePoints(0, 0, data.radius);

            circleCurve = new QwtPlotCurve(QString("Field %1").arg(data.field));
            circleCurve->setSamples(circlePoints);

            // 设置圆样式（虚线）
            QPen circlePen(color, 1);
            circlePen.setStyle(Qt::DashLine);
            circleCurve->setPen(circlePen);
            circleCurve->setRenderHint(QwtPlotItem::RenderAntialiased);
            circleCurve->setItemAttribute(QwtPlotItem::Legend, false);
            circleCurve->attach(m_plot);

            m_circleCurves.append(circleCurve);



            MTFLine line;
            line.curve = circleCurve;
            line.index = index;
            line.m_style.lineWidth = 1;           
            line.m_style.pointSize = 1;
            line.m_style.lineColor = color;
            line.m_style.pointColor = color;
            line.m_style.lineStyle = Qt::DashLine;
            //line.m_style.lineStyle = circleCurve->style();
            line.label = circleCurve->title().text();
            line.curve->setTitle(QString("Line %1%2").arg(line.index)
                .arg(line.label.isEmpty() ? "" : ": " + line.label));
            m_settings->m_lines[index++] = line;
        }
        else {
            // 计算圆心和半径
            double centerX = (data.left + data.right) / 2.0;
            double centerY = (data.top + data.bottom) / 2.0;

            double xHalfRange = (data.right - data.left) / 2;
            double yHalfRange = (data.top - data.bottom) / 2;
            double radius = std::max(xHalfRange, yHalfRange);

            // 绘制圆
            QVector<QPointF> circlePoints = createCirclePoints(centerX, centerY, radius);

            circleCurve = new QwtPlotCurve(QString("Field %1").arg(data.field));
            circleCurve->setSamples(circlePoints);

            // 设置圆样式（虚线）
            QPen circlePen(color, 1);
            circlePen.setStyle(Qt::DashLine);
            circleCurve->setPen(circlePen);
            circleCurve->setRenderHint(QwtPlotItem::RenderAntialiased);
            circleCurve->setItemAttribute(QwtPlotItem::Legend, false);
            circleCurve->attach(m_plot);

            m_circleCurves.append(circleCurve);


            MTFLine line;
            line.curve = circleCurve;
            line.m_style.lineWidth = 1;
            line.m_style.pointSize = 1;
            line.m_style.lineColor = color;
            line.m_style.pointColor = color;
            line.index = index;
            line.m_style.lineStyle = Qt::DashLine;
            //line.m_style.lineStyle = circleCurve->style();
            line.label = circleCurve->title().text();
            line.curve->setTitle(QString("Line %1%2").arg(line.index)
                .arg(line.label.isEmpty() ? "" : ": " + line.label));
            m_settings->m_lines[index++] = line;

            // 可选：绘制矩形（如果需要）
            // QVector<QPointF> rectPoints = createRectanglePoints(data.left, data.right, data.top, data.bottom);
            // QwtPlotCurve* rectCurve = new QwtPlotCurve();
            // rectCurve->setSamples(rectPoints);
            // rectCurve->setPen(QPen(color, 2));
            // rectCurve->setBrush(QBrush(fillColor));
            // rectCurve->attach(m_plot);
            // m_circleCurves.append(rectCurve);
        }

        // 创建图例项（使用一个不可见的点来创建图例）
        //QwtPlotCurve* legendCurve = new QwtPlotCurve(QString("Field %1").arg(data.field));
        //QVector<QPointF> legendPoint;
        //legendPoint.append(QPointF(0, 0)); // 随便一个点，不显示

        //legendCurve->setSamples(legendPoint);
        //legendCurve->setPen(QPen(color, 2));
        //legendCurve->setBrush(QBrush(fillColor));
        //legendCurve->setSymbol(new QwtSymbol(QwtSymbol::NoSymbol));
        //legendCurve->setItemAttribute(QwtPlotItem::Legend, true);
        //legendCurve->setRenderHint(QwtPlotItem::RenderAntialiased);
        //legendCurve->attach(m_plot);

        //m_legendCurves.append(legendCurve);
        //m_simple_browser->updateCurveStyle(index);  // 应用样式
    }
    m_simple_browser->updateLineCombo();
    m_simple_browser->setCurrentCurve(0);

    // 计算总体范围（包括所有圆）
    double range = maxRadius;
    range = std::max(range, std::max(std::abs(minX), std::abs(maxX)));
    range = std::max(range, std::max(std::abs(minY), std::abs(maxY)));

    // 添加边距
    double margin = range * 0.1;

    // 设置坐标轴范围
    m_plot->setAxisScale(QwtPlot::xBottom, -range - margin, range + margin);
    m_plot->setAxisScale(QwtPlot::yLeft, -range - margin, range + margin);


    // 重新绘制
    m_plot->replot();

    saveInitialView();
}

void FootprintWidget::zoomOut()
{
    m_initialXMin = m_initialXMin * 1.1;
    m_initialXMax = m_initialXMax * 1.1;
    m_initialYMax = m_initialYMax * 1.1;
    m_initialYMin = m_initialYMin * 1.1;
    // 恢复初始视图范围
    m_plot->setAxisScale(QwtPlot::xBottom, m_initialXMin, m_initialXMax);
    m_plot->setAxisScale(QwtPlot::yLeft, m_initialYMin, m_initialYMax);
    m_plot->setAxisScale(QwtPlot::yRight, m_initialYMin, m_initialYMax);

    m_current_factor = m_current_factor * 1.1;
    //m_simple_browser->applyXAxisSettings();
    //m_simple_browser->applyYAxisSettings();
    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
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
}

void FootprintWidget::fitView()
{
    autoScaleAxes();
    m_plot->replot();
}

void FootprintWidget::autoScaleAxes()
{
    m_initialXMin = m_initialXMin_orig;
    m_initialXMax = m_initialXMax_orig;
    m_initialYMin = m_initialYMin_orig;
    m_initialYMax = m_initialYMax_orig;

    m_plot->setAxisScale(
        QwtPlot::xBottom,
        m_initialXMin,
        m_initialXMax);
    m_plot->setAxisScale(
        QwtPlot::yLeft,
        m_initialYMin,
        m_initialYMax);
    m_plot->setAxisScale(
        QwtPlot::yRight,
        m_initialYMin,
        m_initialYMax);

    m_current_factor = 1.0;
    m_plot->replot();
    updateAxesSettings();
}


void FootprintWidget::zoomIn()
{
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
    //m_simple_browser->applyXAxisSettings();
    //m_simple_browser->applyYAxisSettings();
    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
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
}

void FootprintWidget::applyManualAxisRanges()
{
    if (!m_plot || !m_settings) {
        return;
    }

    if (!m_settings->xAxis.autoRange &&
        m_settings->xAxis.max > m_settings->xAxis.min) {
        m_plot->axisScaleEngine(QwtPlot::xBottom)->setAttribute(
            QwtScaleEngine::Floating,
            true);
        m_plot->setAxisScale(
            QwtPlot::xBottom,
            m_settings->xAxis.min,
            m_settings->xAxis.max,
            m_settings->xAxis.step > 0.0
                ? m_settings->xAxis.step
                : 0.0);
    }

    if (!m_settings->yAxis.autoRange &&
        m_settings->yAxis.max > m_settings->yAxis.min) {
        m_plot->axisScaleEngine(QwtPlot::yLeft)->setAttribute(
            QwtScaleEngine::Floating,
            true);
        m_plot->axisScaleEngine(QwtPlot::yRight)->setAttribute(
            QwtScaleEngine::Floating,
            true);

        const double step =
            m_settings->yAxis.step > 0.0
                ? m_settings->yAxis.step
                : 0.0;

        m_plot->setAxisScale(
            QwtPlot::yLeft,
            m_settings->yAxis.min,
            m_settings->yAxis.max,
            step);
        m_plot->setAxisScale(
            QwtPlot::yRight,
            m_settings->yAxis.min,
            m_settings->yAxis.max,
            step);
    }

    m_plot->replot();
}

void FootprintWidget::updateX()
{
    if (!m_settings || !m_plot) {
        return;
    }

    if (m_settings->xAxis.min >= m_settings->xAxis.max) {
        return;
    }

    m_plot->setAxisScale(
        QwtPlot::xBottom,
        m_settings->xAxis.min,
        m_settings->xAxis.max,
        m_settings->xAxis.step);
    m_plot->replot();
}

void FootprintWidget::updateY()
{
    if (!m_settings || !m_plot) {
        return;
    }

    if (m_settings->yAxis.min >= m_settings->yAxis.max) {
        return;
    }

    m_plot->setAxisScale(
        QwtPlot::yLeft,
        m_settings->yAxis.min,
        m_settings->yAxis.max,
        m_settings->yAxis.step);
    m_plot->setAxisScale(
        QwtPlot::yRight,
        m_settings->yAxis.min,
        m_settings->yAxis.max,
        m_settings->yAxis.step);
    m_plot->replot();
}

void FootprintWidget::updateXScaleAxes()
{
    m_initialXMin = m_initialXMin_orig * m_current_factor;
    m_initialXMax = m_initialXMax_orig * m_current_factor;

    m_plot->setAxisScale(
        QwtPlot::xBottom,
        m_initialXMin,
        m_initialXMax);

    m_plot->replot();
    updateAxesSettings();
}

void FootprintWidget::updateYScaleAxes()
{
    m_initialYMin = m_initialYMin_orig * m_current_factor;
    m_initialYMax = m_initialYMax_orig * m_current_factor;

    m_plot->setAxisScale(
        QwtPlot::yLeft,
        m_initialYMin,
        m_initialYMax);
    m_plot->setAxisScale(
        QwtPlot::yRight,
        m_initialYMin,
        m_initialYMax);

    m_plot->replot();
    updateAxesSettings();
}


void FootprintWidget::saveInitialView()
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

void FootprintWidget::slotDisplayProperties(int value)
{
    m_simple_browser->setVisible(value);
}

bool FootprintWidget::setData(
    std::shared_ptr<odesSolverDataStruct::chart> pChartData)
{
m_footprintData.clear();
    minX = std::numeric_limits<double>::max();
    maxX = std::numeric_limits<double>::lowest();
    minY = std::numeric_limits<double>::max();
    maxY = std::numeric_limits<double>::lowest();
    maxRadius = 0.0;

    for (const auto& sourceLine : pChartData->chartLineList) {
        if (!sourceLine || sourceLine->pointList.empty())
            continue;

        FootprintData data;
        data.field = QString::fromStdString(sourceLine->lineLabel);
        data.left = std::numeric_limits<double>::max();
        data.right = std::numeric_limits<double>::lowest();
        data.top = std::numeric_limits<double>::lowest();
        data.bottom = std::numeric_limits<double>::max();

        for (const auto& point : sourceLine->pointList) {
            if (!point)
                continue;
            data.left = std::min(data.left, point->X);
            data.right = std::max(data.right, point->X);
            data.bottom = std::min(data.bottom, point->Y);
            data.top = std::max(data.top, point->Y);
        }

        if (data.left > data.right || data.bottom > data.top)
            continue;

        data.radius = std::max(
            (data.right - data.left) * 0.5,
            (data.top - data.bottom) * 0.5);
        m_footprintData.append(data);
    }

    if (m_footprintData.isEmpty())
        return false;

    plotFootprints();
    updateAxesSettings();
    return true;

}
