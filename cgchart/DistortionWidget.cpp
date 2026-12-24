#include "DistortionWidget.h"
#include <QVBoxLayout>
#include <QFile>
#include <QTextStream>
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
DistortionGridWidget::DistortionGridWidget(QWidget* parent)
    : QWidget(parent)
    , m_plot(nullptr)
    , m_panner(nullptr)
    , m_magnifier(nullptr)
{


    setupPlot();
    setupInteractions();

    setMinimumSize(960, 640);
}

DistortionGridWidget::~DistortionGridWidget()
{
    clearAllCurves();
}

void DistortionGridWidget::setupPlot()
{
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
    //connect(m_simple_browser, SIGNAL(signalUpdateScaleDiv()), this, SLOT(updateLabelsForCurrentView()));
    //signalXScaleAxes
	bool rrr = connect(m_simple_browser, &QwtPropertyBrowser::signalUpdateScaleDiv, this, &DistortionGridWidget::updateXY);
	rrr = false;
    //connect(m_simple_browser, SIGNAL(signalUpdateScaleDiv()), this, SLOT(applyManualAxisRanges()));
    bool ret = connect(m_simple_browser, SIGNAL(signalXScaleAxes()), this, SLOT(updateXScaleAxes()));
    connect(m_simple_browser, SIGNAL(signalYScaleAxes()), this, SLOT(updateYScaleAxes()));
    // 设置画布背景
    m_plot->setCanvasBackground(Qt::white);
    //m_plot->canvas()->setPaintAttribute(QwtPlotCanvas::BackingStore, true);

    // 设置图表标题
    QwtText title("Distortion Grid Visualization");
    title.setFont(QFont("Arial", 14, QFont::Bold));
    m_plot->setTitle(title);
    m_settings->title = title.text();

    // 设置坐标轴标签
    m_plot->setAxisTitle(QwtPlot::xBottom, "Horizontal FOV (mm)");
    m_plot->setAxisTitle(QwtPlot::yLeft, "Vertical FOV (mm)");

    // 设置坐标轴线
    m_plot->setAxisMaxMajor(QwtPlot::xBottom, 10);
    m_plot->setAxisMaxMinor(QwtPlot::xBottom, 5);
    m_plot->setAxisMaxMajor(QwtPlot::yLeft, 10);
    m_plot->setAxisMaxMinor(QwtPlot::yLeft, 5);

    // 添加网格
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

    // 设置刻度样式
    QPen tickPen(Qt::black, 1);
    //m_plot->setAxisPen(QwtPlot::xBottom, tickPen, true);
    //m_plot->setAxisPen(QwtPlot::yLeft, tickPen, true);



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


    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(m_splitter);

    m_simple_browser->applyTitleSettings();
}
void DistortionGridWidget::applyManualAxisRanges()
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

void DistortionGridWidget::updateX()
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

void DistortionGridWidget::updateY()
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

void DistortionGridWidget::updateXScaleAxes()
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
void DistortionGridWidget::updateYScaleAxes()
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

void DistortionGridWidget::setupInteractions()
{
    // 创建拖拽功能 (对应 QCP::iRangeDrag)
    m_panner = new MyPlotPanner(m_plot->canvas());
    m_panner->setMouseButton(Qt::LeftButton);

    // 创建缩放功能 (对应 QCP::iRangeZoom)
    m_magnifier = new MyPlotMagnifier(m_plot->canvas());
    m_magnifier->setMouseButton(Qt::RightButton, Qt::ControlModifier);
    m_magnifier->setWheelFactor(1.1);

    m_panner = new MyPlotPanner(m_plot->canvas());
    connect(m_panner, &MyPlotPanner::panFinished, this, &DistortionGridWidget::updateAxesSettings);

    //m_magnifier = new MyPlotMagnifier(m_plot->canvas());
    connect(m_magnifier, &MyPlotMagnifier::zoomed, this, &DistortionGridWidget::updateAxesSettings);

    // 启用抗锯齿
    //m_plot->canvas()->setPaintAttribute(QwtPlotCanvas::ImmediatePaint, false);
    //m_plot->canvas()->setPaintAttribute(QwtPlotCanvas::BackingStore, true);
}

void DistortionGridWidget::clearAllCurves()
{
    // 清理理想网格曲线
    for (auto curve : m_idealCurves) {
        curve->detach();
        delete curve;
    }
    m_idealCurves.clear();

    // 清理畸变网格曲线
    for (auto curve : m_distortedCurves) {
        curve->detach();
        delete curve;
    }
    m_distortedCurves.clear();
}

bool DistortionGridWidget::loadDistortionData(const QString& filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "无法打开文件:" << filename;
        return false;
    }

    // 清空旧数据
    m_distortionData.clear();
    m_gridData.clear();
    clearAllCurves();

    QTextStream in(&file);
    bool dataSection = false;
    m_maxRadialDistortion = 0.0;
    m_maxTangentialDistortion = 0.0;

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();

        if (line.isEmpty() || line.startsWith("#")) {
            continue;
        }

        if (line.contains("Rel X Fld") && line.contains("Real X")) {
            dataSection = true;
            continue;
        }

        if (dataSection) {
            QStringList fields = line.split(QRegularExpression("\\s+"), QString::SkipEmptyParts);

            if (fields.size() >= 8) {
                DistortionPoint point;
                point.relXFld = fields[0].toDouble();
                point.relYFld = fields[1].toDouble();
                point.paraxX = fields[2].toDouble();
                point.paraxY = fields[3].toDouble();
                point.realX = fields[4].toDouble();
                point.realY = fields[5].toDouble();
                point.radDist = fields[6].toDouble();
                point.tanDist = fields[7].toDouble();

                m_distortionData.append(point);

                // 更新最大畸变值
                if (std::abs(point.radDist) > std::abs(m_maxRadialDistortion)) {
                    m_maxRadialDistortion = point.radDist;
                }
                if (std::abs(point.tanDist) > std::abs(m_maxTangentialDistortion)) {
                    m_maxTangentialDistortion = point.tanDist;
                }
            }
        }
    }

    file.close();

    if (m_distortionData.isEmpty()) {
        qDebug() << "未找到有效数据";
        return false;
    }

    organizeGridData();
    plotGrids();



    saveInitialView();
    fitView();
    qDebug() << "成功加载" << m_distortionData.size() << "个数据点";
    qDebug() << "最大径向畸变:" << m_maxRadialDistortion << "%";
    qDebug() << "最大切向畸变:" << m_maxTangentialDistortion << "%";

    return true;
}

void DistortionGridWidget::organizeGridData()
{
    // 创建11x11网格
    m_gridData.resize(11);
    for (int i = 0; i < 11; ++i) {
        m_gridData[i].resize(11);
    }

    for (int row = 0; row < 11; ++row) {
        for (int col = 0; col < 11; ++col) {
            m_gridData[row][col] = m_distortionData[row * 11 + col];
        }
    }
}

void DistortionGridWidget::plotGrids()
{
    clearAllCurves();

    m_settings->m_lines.clear();
    //m_settings->m_bHasgroup = true;
    int index = 0;
    // 绘制理想网格
    plotIdealGrid(index);

    // 绘制畸变网格
    plotDistortedGrid(index);
    m_simple_browser->updateLineCombo();
    // 设置坐标范围
    m_plot->setAxisScale(QwtPlot::xBottom, xMin - marginX, xMax + marginX);
    m_plot->setAxisScale(QwtPlot::yLeft, yMin - marginY, yMax + marginY);

    updateInfoText();

    // 重新绘制
    m_plot->replot();
}

void DistortionGridWidget::plotIdealGrid(int& index)
{
    // 重置范围变量
    xMin = std::numeric_limits<double>::max();
    yMin = std::numeric_limits<double>::max();
    xMax = std::numeric_limits<double>::lowest();
    yMax = std::numeric_limits<double>::lowest();

    // 绘制理想网格的水平线
    for (int x = 0; x < 11; ++x) {
        QVector<QPointF> points;
        points.reserve(11);

        for (int y = 0; y < 11; ++y) {
            double px = m_gridData[x][y].paraxX;
            double py = m_gridData[x][y].paraxY;

            points.append(QPointF(px, py));

            // 更新范围
            xMin = std::min(xMin, px);
            yMin = std::min(yMin, py);
            xMax = std::max(xMax, px);
            yMax = std::max(yMax, py);
        }

        QwtPlotCurve* curve = new QwtPlotCurve();
        curve->setSamples(points);
        curve->setPen(QPen(QColor(0, 0, 255, 180), 1.5, Qt::SolidLine));
        curve->setRenderHint(QwtPlotItem::RenderAntialiased);
        curve->setItemAttribute(QwtPlotItem::Legend, false);
        curve->attach(m_plot);

        m_idealCurves.append(curve);


        MTFLine line;
        line.index = index;
        line.m_group = 0;
        line.curve = curve;
        line.m_style.pointSize = 0;
        line.m_style.lineColor = QColor(0, 0, 255, 180);
        line.m_style.lineStyle = Qt::SolidLine;
        //line.m_style.lineStyle = circleCurve->style();
        line.label = curve->title().text();
        line.curve->setTitle(QString("Line %1%2").arg(line.index)
            .arg(line.label.isEmpty() ? "" : ": " + line.label));
        m_settings->m_lines[index++] = line;
    }





    // 绘制理想网格的垂直线
    for (int y = 0; y < 11; ++y) {
        QVector<QPointF> points;
        points.reserve(11);

        for (int x = 0; x < 11; ++x) {
            double px = m_gridData[x][y].paraxX;
            double py = m_gridData[x][y].paraxY;

            points.append(QPointF(px, py));

            // 更新范围（虽然已经更新过，但为了安全再次更新）
            xMin = std::min(xMin, px);
            yMin = std::min(yMin, py);
            xMax = std::max(xMax, px);
            yMax = std::max(yMax, py);
        }

        QwtPlotCurve* curve = new QwtPlotCurve();
        curve->setSamples(points);
        curve->setPen(QPen(QColor(0, 0, 255, 180), 1.5, Qt::SolidLine));
        curve->setRenderHint(QwtPlotItem::RenderAntialiased);
        curve->setItemAttribute(QwtPlotItem::Legend, false);
        curve->attach(m_plot);

        m_idealCurves.append(curve);


        MTFLine line;
        line.index = index;
        line.m_group = 0;
        line.curve = curve;
        line.m_style.lineColor = QColor(0, 0, 255, 180);
        line.m_style.lineStyle = Qt::SolidLine;
        //line.m_style.lineStyle = circleCurve->style();
        line.label = curve->title().text();
        line.curve->setTitle(QString("Line %1%2").arg(line.index)
            .arg(line.label.isEmpty() ? "" : ": " + line.label));
        m_settings->m_lines[index++] = line;
    }

    // 计算边距
    xRange = (xMax - xMin) / 2;
    yRange = (yMax - yMin) / 2;
    marginX = xRange * 0.1;
    marginY = yRange * 0.1;
}

void DistortionGridWidget::plotDistortedGrid(int& index)
{
    // 绘制畸变网格的水平线
    for (int x = 0; x < 11; ++x) {
        QVector<QPointF> points;
        points.reserve(11);

        for (int y = 0; y < 11; ++y) {
            double rx = m_gridData[x][y].realX;
            double ry = m_gridData[x][y].realY;

            points.append(QPointF(rx, ry));

            // 更新范围以包含畸变数据
            xMin = std::min(xMin, rx);
            yMin = std::min(yMin, ry);
            xMax = std::max(xMax, rx);
            yMax = std::max(yMax, ry);
        }

        QwtPlotCurve* curve = new QwtPlotCurve();
        curve->setSamples(points);
        curve->setPen(QPen(QColor(255, 0, 0, 200), 2.0, Qt::SolidLine));
        curve->setRenderHint(QwtPlotItem::RenderAntialiased);
        curve->setItemAttribute(QwtPlotItem::Legend, false);
        curve->attach(m_plot);

        m_distortedCurves.append(curve);


        MTFLine line;
        line.index = index;
        line.m_group = 1;
        line.curve = curve;
        line.m_style.lineColor = QColor(255, 0, 0, 200);
        line.m_style.lineStyle = Qt::SolidLine;
        //line.m_style.lineStyle = circleCurve->style();
        line.label = curve->title().text();
        line.curve->setTitle(QString("Line %1%2").arg(line.index)
            .arg(line.label.isEmpty() ? "" : ": " + line.label));
        m_settings->m_lines[index++] = line;
    }

    // 绘制畸变网格的垂直线
    for (int y = 0; y < 11; ++y) {
        QVector<QPointF> points;
        points.reserve(11);

        for (int x = 0; x < 11; ++x) {
            double rx = m_gridData[x][y].realX;
            double ry = m_gridData[x][y].realY;

            points.append(QPointF(rx, ry));

            // 更新范围
            xMin = std::min(xMin, rx);
            yMin = std::min(yMin, ry);
            xMax = std::max(xMax, rx);
            yMax = std::max(yMax, ry);
        }

        QwtPlotCurve* curve = new QwtPlotCurve();
        curve->setSamples(points);
        curve->setPen(QPen(QColor(255, 0, 0, 200), 2.0, Qt::SolidLine));
        curve->setRenderHint(QwtPlotItem::RenderAntialiased);
        curve->setItemAttribute(QwtPlotItem::Legend, false);
        curve->attach(m_plot);

        m_distortedCurves.append(curve);



        MTFLine line;
        line.index = index;
        line.m_group = 1;
        line.curve = curve;
        line.m_style.lineColor = QColor(255, 0, 0, 200);
        line.m_style.lineStyle = Qt::SolidLine;
        //line.m_style.lineStyle = circleCurve->style();
        line.label = curve->title().text();
        line.curve->setTitle(QString("Line %1%2").arg(line.index)
            .arg(line.label.isEmpty() ? "" : ": " + line.label));
        m_settings->m_lines[index++] = line;
    }

    // 重新计算边距，考虑畸变数据
    xRange = (xMax - xMin) / 2;
    yRange = (yMax - yMin) / 2;
    marginX = xRange * 0.1;
    marginY = yRange * 0.1;
}

void DistortionGridWidget::updateInfoText()
{
    // 创建信息文本标签
    QwtText infoText;
    QString info = QString("Distortion Analysis:\n"
        "Max Radial Dist: %1%\n"
        "Max Tangential Dist: %2%\n"
        "Data Points: %3")
        .arg(m_maxRadialDistortion, 0, 'f', 2)
        .arg(m_maxTangentialDistortion, 0, 'f', 2)
        .arg(m_distortionData.size());

    infoText.setText(info);
    infoText.setFont(QFont("Arial", 9));
    infoText.setColor(Qt::black);
    infoText.setBackgroundBrush(QBrush(QColor(255, 255, 255, 230)));
    infoText.setBorderRadius(4);
    infoText.setBorderPen(QPen(Qt::black));

    // 使用QwtPlotMarker来显示文本
    //QwtPlotMarker* marker = new QwtPlotMarker();
    //marker->setValue(xMin + marginX, yMax - marginY);  // 左上角位置
    //marker->setLabel(infoText);
    //marker->setLabelAlignment(Qt::AlignLeft | Qt::AlignTop);
    //marker->setSpacing(8);
    //marker->attach(m_plot);
}


void DistortionGridWidget::zoomOut()
{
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

    // 重新绘制
    m_plot->replot();

    updateAxesSettings();
    //m_simple_browser->applyXAxisSettings();
    //m_simple_browser->applyYAxisSettings();
}

void DistortionGridWidget::fitView()
{
    autoScaleAxes();
    m_plot->replot();
}
void DistortionGridWidget::updateAxesSettings()
{
    m_settings->xAxis.min = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    m_settings->xAxis.max = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();
    m_settings->yAxis.min = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    m_settings->yAxis.max = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
    QwtScaleDiv temp = m_plot->axisScaleDiv(QwtPlot::xBottom);
    QList<double> ticks = temp.ticks(QwtScaleDiv::MajorTick);
    m_settings->xAxis.step = ticks[1] - ticks[0];
    temp = m_plot->axisScaleDiv(QwtPlot::yLeft);
    ticks = temp.ticks(QwtScaleDiv::MajorTick);
    m_settings->yAxis.step = ticks[1] - ticks[0];

    m_simple_browser->blockSignals(true);
    m_simple_browser->applyXAxisSettings();
    m_simple_browser->applyYAxisSettings();
    m_simple_browser->blockSignals(false);

    m_initialXMin = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    m_initialXMax = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();

    m_initialYMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    m_initialYMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
}
void DistortionGridWidget::autoScaleAxes()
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

void DistortionGridWidget::zoomIn()
{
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
    // 重新绘制
    m_plot->replot();

    updateAxesSettings();
    //m_simple_browser->applyXAxisSettings();
    //m_simple_browser->applyYAxisSettings();
}

void DistortionGridWidget::saveInitialView()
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

void DistortionGridWidget::slotDisplayProperties(int value)
{
    m_simple_browser->setVisible(value);
}
bool DistortionGridWidget::setData(
    std::shared_ptr<odesSolverDataStruct::chart> pChartData)
{
const auto& relLine = pChartData->chartLineList[0];
    const auto& paraxLine = pChartData->chartLineList[1];
    const auto& realLine = pChartData->chartLineList[2];
    const auto& distLine = pChartData->chartLineList[3];
    if (!relLine || !paraxLine || !realLine || !distLine)
        return false;

    const size_t count = std::min(
        std::min(relLine->pointList.size(), paraxLine->pointList.size()),
        std::min(realLine->pointList.size(), distLine->pointList.size()));
    if (count == 0)
        return false;

    m_distortionData.clear();
    m_gridData.clear();
    clearAllCurves();
    m_maxRadialDistortion = 0.0;
    m_maxTangentialDistortion = 0.0;

    for (size_t i = 0; i < count; ++i) {
        const auto& rel = relLine->pointList[i];
        const auto& parax = paraxLine->pointList[i];
        const auto& real = realLine->pointList[i];
        const auto& dist = distLine->pointList[i];
        if (!rel || !parax || !real || !dist)
            continue;

        DistortionPoint point;
        point.relXFld = rel->X;
        point.relYFld = rel->Y;
        point.paraxX = parax->X;
        point.paraxY = parax->Y;
        point.realX = real->X;
        point.realY = real->Y;
        point.radDist = dist->X;
        point.tanDist = dist->Y;
        m_distortionData.append(point);

        if (std::abs(point.radDist) > std::abs(m_maxRadialDistortion))
            m_maxRadialDistortion = point.radDist;
        if (std::abs(point.tanDist) > std::abs(m_maxTangentialDistortion))
            m_maxTangentialDistortion = point.tanDist;
    }

    if (m_distortionData.size() != 121)
        return false;

    organizeGridData();
    plotGrids();
    saveInitialView();
    fitView();
    return true;

}
