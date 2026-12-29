#include "MTFViewWidget.h"
#include <QVBoxLayout>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QMouseEvent>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QApplication>
#include <cmath>
#include <limits>
#include <QPen>
#include <qwt_text.h>
#include <qwt_symbol.h>
#include <qwt_plot_renderer.h>
#include <qwt_scale_engine.h>
#include <qwt_scale_widget.h>

#include "DataStruct.h"
 
MTFViewer::MTFViewer(QWidget* parent)
    : QWidget(parent)
    , m_toolBar_plot(nullptr)
    , m_splitter(nullptr)
    , m_panner(nullptr)
    , m_magnifier(nullptr)
    , m_picker(nullptr)
    , m_currentSelectedIndex(-1)
{
    // 初始化默认颜色
    m_defaultColors = {
        QColor(255, 0, 0),     // 红色
        QColor(0, 0, 255),     // 蓝色
        QColor(0, 255, 0),     // 绿色
        QColor(255, 0, 255),   // 洋红
        QColor(0, 255, 255),   // 青色
        QColor(255, 165, 0)    // 橙色
    };


    setupUI();
    setupInteractions();
    setMinimumSize(1024, 600);

    //QCoreApplication::setOrganizationName("MySoft");
    QCoreApplication::setApplicationName("MTFViewer");

    //m_simple_browser->m_grid = m_grid;
    //m_simple_browser->m_legend = m_legend;

    //loadSettings();      // 加载保存的设置
    //applySettings();     // 应用到绘图
}

MTFViewer::~MTFViewer()
{
    //saveSettings();
    clearData();
}

void MTFViewer::setupUI()
{
    // 属性浏览器
    //m_browser = new QwtPropertyBrowser(this);
    //m_browser->setPlot(m_plot);
    //connect(m_browser, &QwtPropertyBrowser::propertyChanged, this, &MTFViewer::syncPlotFromBrowser);
    m_toolBar_plot = new PlotBase(this);
    m_plot = m_toolBar_plot->m_plot;
    m_grid = m_toolBar_plot->m_grid;
    //m_legend = m_toolBar_plot->m_legend;
    m_settings = m_toolBar_plot->m_settings;
    connect(m_toolBar_plot, SIGNAL(signalFitView()), this, SLOT(fitView()));
    connect(m_toolBar_plot, SIGNAL(signalZoomIn()), this, SLOT(zoomIn()));
    connect(m_toolBar_plot, SIGNAL(signalZoomOut()), this, SLOT(zoomOut()));
    connect(m_toolBar_plot, SIGNAL(signalDisplayProperties(int)), this, SLOT(slotDisplayProperties(int)));
    m_simple_browser = new QwtPropertyBrowser(m_settings, m_plot,m_grid, m_toolBar_plot->m_legend, this);
    connect(m_simple_browser, SIGNAL(signalXScaleAxes()), this, SLOT(updateXScaleAxes()));
    connect(m_simple_browser, SIGNAL(signalYScaleAxes()), this, SLOT(updateYScaleAxes()));
    connect(m_simple_browser, SIGNAL(signalUpdateScaleDiv()), this, SLOT(updateAxesSettings()));
    //m_simple_browser = new SimplePropertyBrowser(m_settings,m_plot,this);
    // 分割器
    m_splitter = new QSplitter(this);
    m_splitter->addWidget(m_toolBar_plot);
    m_splitter->addWidget(m_simple_browser);

    m_splitter->setStretchFactor(0, 1); 
    m_splitter->setStretchFactor(1, 0); 
    m_simple_browser->setMinimumWidth(300);
    m_simple_browser->setMaximumWidth(400);
    m_splitter->setCollapsible(1,false);
    m_splitter->setSizes({ 900, 300 });


    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(m_splitter);

    // 右键菜单
    m_plot->canvas()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_plot->canvas(), &QWidget::customContextMenuRequested,
        this, &MTFViewer::showContextMenu);
    // 双击重置
    m_plot->canvas()->installEventFilter(this);
}
void MTFViewer::setupInteractions()
{
    m_panner = new MyPlotPanner(m_plot->canvas());
    m_panner->setMouseButton(Qt::LeftButton);

    m_magnifier = new MyPlotMagnifier(m_plot->canvas());
    m_magnifier->setMouseButton(Qt::RightButton, Qt::ControlModifier);
    m_magnifier->setWheelFactor(1.1);

    connect(m_panner, &MyPlotPanner::panFinished, this, &MTFViewer::updateAxesSettings);
    connect(m_magnifier, &MyPlotMagnifier::zoomed, this, &MTFViewer::updateAxesSettings);

    m_picker = new QwtPlotPicker(QwtPlot::xBottom, QwtPlot::yLeft,
        QwtPlotPicker::CrossRubberBand,
        QwtPicker::AlwaysOn,
        m_plot->canvas());
    m_picker->setStateMachine(new QwtPickerDragPointMachine());
    m_picker->setTrackerPen(QColor(Qt::black));
    m_picker->setTrackerFont(QFont("Arial", 10));
    connect(m_picker, SIGNAL(selected(const QPointF&)),
        this, SLOT(onPlotClicked(const QPointF&)));
}

bool MTFViewer::loadFromFile(const QString& filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit errorOccurred(QString("无法打开文件: %1").arg(filename));
        return false;
    }
    QTextStream in(&file);
    QString data = in.readAll();
    file.close();
    return loadFromString(data);
}

bool MTFViewer::loadFromString(const QString& data)
{
    m_settings->m_lines.clear();
    m_currentSelectedIndex = -1;

    QStringList lines = data.split('\n', QString::SkipEmptyParts);
    MTFLine currentLine;
    bool readingData = false;
    bool hasValidData = false;

    for (const QString& line : lines) {
        QString trimmed = line.trimmed();
        if (trimmed.startsWith("# CHART NAME:")) {
            if (readingData && !currentLine.data.isEmpty()) {
                m_settings->m_lines[currentLine.index]= (currentLine);
                currentLine = MTFLine();
                hasValidData = true;
            }
            readingData = false;
        }
        else if (trimmed.startsWith("LINE INDEX:")) {
            if (readingData && !currentLine.data.isEmpty()) {
                m_settings->m_lines[currentLine.index] = (currentLine);
                hasValidData = true;
            }
            currentLine = MTFLine();
            currentLine.index = trimmed.split(":").last().trimmed().toInt();
            currentLine.m_style.visible = true;
            readingData = false;
        }
        else if (trimmed.startsWith("LINE LABEL:")) {
            currentLine.label = trimmed.split(":").last().trimmed();
        }
        else if (trimmed.startsWith("LINE COLOR:")) {
            currentLine.colorName = trimmed.split(":").last().trimmed();
            currentLine.m_style.lineColor = getColorFromName(currentLine.colorName);
            currentLine.m_style.pointColor = currentLine.m_style.lineColor;
        }
        else if (trimmed.startsWith("INDEX")) {
            readingData = true;
        }
        else if (readingData && !trimmed.isEmpty() && !trimmed.startsWith("#")) {
            QStringList parts = trimmed.split(' ', QString::SkipEmptyParts);
            if (parts.size() >= 3) {
                bool ok1, ok2;
                double x = parts[1].toDouble(&ok1);
                double y = parts[2].toDouble(&ok2);
                if (ok1 && ok2) {
                    currentLine.data.append(QPointF(x, y));
                    hasValidData = true;
                }
            }
        }
    }

    if (!currentLine.data.isEmpty()) {
        m_settings->m_lines[currentLine.index] = (currentLine);
        hasValidData = true;
    }

    if (hasValidData) {   
        plotData();

        m_simple_browser->updateLineCombo();
        m_simple_browser->setCurrentCurve(0);
        emit dataLoaded(true);
        return true;
    }
    else {
        emit errorOccurred("未找到有效的MTF数据");
        return false;
    }
}

void MTFViewer::clearData()
{
    for (auto& line : m_settings->m_lines) {
        if (line.curve) {
            line.curve->detach();
            delete line.curve;
            line.curve = nullptr;
        }
    }
    m_settings->m_lines.clear();
    m_plot->replot();
    m_currentSelectedIndex = -1;
}

void MTFViewer::plotData()
{
    // 清除旧曲线
    for (auto& line : m_settings->m_lines) {
        if (line.curve) {
            line.curve->detach();
            delete line.curve;
            line.curve = nullptr;
        }
    }

    // 创建新曲线
    for (int i = 0; i < m_settings->m_lines.size(); ++i) {
        MTFLine& line = m_settings->m_lines[i];
        line.curve = new QwtPlotCurve();
        line.curve->setSamples(line.data);
        line.curve->setRenderHint(QwtPlotItem::RenderAntialiased);
        line.curve->setTitle(QString("Line %1%2").arg(line.index)
            .arg(line.label.isEmpty() ? "" : ": " + line.label));
        line.curve->setItemAttribute(QwtPlotItem::Legend, line.m_style.legendVisible);
        line.curve->setVisible(line.m_style.visible);
        line.m_style.pointSize = 0;
        line.curve->attach(m_plot);
        m_simple_browser->updateCurveStyle(i);  // 应用样式
    }

    // 图例点击连接
    if (m_toolBar_plot->m_legend) {
        disconnect(m_toolBar_plot->m_legend, SIGNAL(checked(const QVariant&, bool, int)),
            this, SLOT(onLegendChecked(const QVariant&, bool, int)));
        connect(m_toolBar_plot->m_legend, SIGNAL(checked(const QVariant&, bool, int)),
            this, SLOT(onLegendChecked(const QVariant&, bool, int)));
    }
    m_simple_browser->updateLegendItemsStyle();
   

    autoScaleAxes();

    m_plot->replot();   

    saveInitialView();

    fitView();
}

void MTFViewer::onLegendChecked(const QVariant& itemInfo, bool on, int)
{
    // 查找对应的曲线
    QwtPlotItem* item = m_plot->infoToItem(itemInfo);
    if (item && item->rtti() == QwtPlotItem::Rtti_PlotCurve) {
        QwtPlotCurve* curve = static_cast<QwtPlotCurve*>(item);

        // 更新曲线可见性
        //curve->set(on);
        // 更新数据中的可见性
        for (int i = 0; i < m_settings->m_lines.size(); ++i) {
            if (m_settings->m_lines[i].curve == curve) {
                updateCurveSelection(i, on);
                break;
            }
        }

        m_plot->replot();
    }
}


void MTFViewer::onPlotClicked(const QPointF& pos)
{
    double minDist = std::numeric_limits<double>::max();
    QwtPlotCurve* nearest = nullptr;
    int nearestIdx = -1;

    for (int i = 0; i < m_settings->m_lines.size(); ++i) {
        if (!m_settings->m_lines[i].m_style.visible || !m_settings->m_lines[i].curve) continue;
        QwtPlotCurve* curve = m_settings->m_lines[i].curve;
        for (int j = 0; j < curve->dataSize(); ++j) {
            QPointF p = curve->sample(j);
            double dist = hypot(p.x() - pos.x(), p.y() - pos.y());
            if (dist < minDist) {
                minDist = dist;
                nearest = curve;
                nearestIdx = i;
            }
        }
    }

    if (nearest && minDist < 0.5) 
    {
        bool newSel = !m_settings->m_lines[nearestIdx].selected;
        clearAllSelections();
        updateCurveSelection(nearestIdx, newSel);
    }
    else {
        m_simple_browser->setCurrentCurve(0);
    }
}

void MTFViewer::updateCurveSelection(int idx, bool selected)
{
    if (idx < 0 || idx >= m_settings->m_lines.size()) return;
    m_settings->m_lines[idx].selected = selected;
    m_currentSelectedIndex = selected ? idx : -1;
    if (m_settings->m_lines[idx].curve) {
        QPen pen = m_settings->m_lines[idx].curve->pen();
        pen.setWidth(selected ? 4 : m_settings->m_lines[idx].m_style.lineWidth);
        m_settings->m_lines[idx].curve->setPen(pen);
        updateLegendSelection(m_settings->m_lines[idx].curve, selected);
    }
    m_simple_browser->setCurrentCurve(idx);
    m_plot->replot();
}

void MTFViewer::clearAllSelections()
{
    for (int i = 0; i < m_settings->m_lines.size(); ++i) {
        if (m_settings->m_lines[i].selected) updateCurveSelection(i, false);
    }
    m_currentSelectedIndex = -1;
}

void MTFViewer::updateLegendSelection(QwtPlotCurve* curve, bool selected)
{
    if (!m_toolBar_plot->m_legend || !curve) return;
    QList<QwtLegendLabel*> labels = m_toolBar_plot->m_legend->findChildren<QwtLegendLabel*>();
    for (QwtLegendLabel* label : labels) {
        if (label->text() == curve->title().text()) {
            QFont f = label->font();
            f.setBold(selected);
            label->setFont(f);
        }
    }
}

void MTFViewer::setXRange(double min, double max)
{
    m_settings->xAxis.min = min;
    m_settings->xAxis.max = max;
    m_settings->xAxis.autoRange = false;
    m_plot->setAxisScale(QwtPlot::xBottom, min, max);
    m_plot->replot();
}

void MTFViewer::setYRange(double min, double max)
{
    m_settings->yAxis.min = min;
    m_settings->yAxis.max = max;
    m_settings->yAxis.autoRange = false;
    m_plot->setAxisScale(QwtPlot::yLeft, min, max);
    m_plot->replot();
}



void MTFViewer::autoScaleAxes()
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

        m_settings->xAxis.step = ticks[1]-ticks[0];

        m_settings->yAxis.min = minY - yMargin;
        m_settings->yAxis.max = maxY + yMargin;
        temp = m_plot->axisScaleDiv(QwtPlot::yLeft);
        ticks = temp.ticks(QwtScaleDiv::MajorTick);
        m_settings->yAxis.step = ticks[1] - ticks[0];      
    }
    else {
        m_settings->xAxis.min = m_defaultXMin;
        m_settings->xAxis.max = m_defaultXMax;

        m_settings->yAxis.min = m_defaultYMin;
        m_settings->yAxis.max = m_defaultYMax;
    }
    m_plot->replot();
    updateAxesSettings();
    //m_simple_browser->applyXAxisSettings();
    //m_simple_browser->applyYAxisSettings();
}

void MTFViewer::setTitle(const QString& title)
{
    m_settings->title = title;
    m_simple_browser->applyTitleSettings();
}

void MTFViewer::setLegendPosition(bool leftSide)
{
    m_settings->legend.position = leftSide ? QwtPlot::LeftLegend : QwtPlot::RightLegend;
    m_simple_browser->applyLegendSettings();
}

void MTFViewer::showLegend(bool show)
{
    m_settings->legend.visible = show;
    m_simple_browser->applyLegendSettings();
}

QColor MTFViewer::getColorFromName(const QString& colorName)
{
    if (colorName == "RGBRed") return QColor(255, 0, 0);
    if (colorName == "RGBGreen") return QColor(0, 255, 0);
    if (colorName == "RGBBlue") return QColor(0, 0, 255);
    if (colorName == "RGBOrange") return QColor(255, 165, 0);
    if (colorName == "RGBYellow") return QColor(255, 255, 0);
    if (colorName == "RGBCyan") return QColor(0, 255, 255);
    return QColor();
}


bool MTFViewer::eventFilter(QObject* object, QEvent* event)
{
    if (object && object == m_plot) // 判断事件属主对象
    {
        switch (event->type())
        {
        case QEvent::Wheel:
        {
            m_settings->xAxis.min = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
            m_settings->xAxis.max = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();

            m_settings->yAxis.min = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
            m_settings->yAxis.max = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();

            m_simple_browser->applyXAxisSettings();
            m_simple_browser->applyYAxisSettings();
            break;
        }
        default:;
        }
    }
    return QObject::eventFilter(object, event);
}

void MTFViewer::zoomIn()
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

    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
}

void MTFViewer::zoomOut()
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

    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
}

void MTFViewer::fitView()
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

    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
}

void MTFViewer::showContextMenu(const QPoint& pos)
{
    QMenu menu(this);
    menu.addAction(tr("重置视图"), this, &MTFViewer::fitView);
    menu.addAction(tr("图例在左侧"), [this]() { setLegendPosition(true); });
    menu.addAction(tr("图例在右侧"), [this]() { setLegendPosition(false); });
    menu.addAction(m_toolBar_plot->m_legend->isVisible() ? tr("隐藏图例") : tr("显示图例"),
        [this]() { showLegend(!m_toolBar_plot->m_legend->isVisible()); });
    menu.addAction(tr("清除选择"), this, &MTFViewer::clearAllSelections);
    menu.addSeparator();
    menu.addAction(tr("保存SVG..."), [this]() {
        QString fn = QFileDialog::getSaveFileName(this, tr("保存SVG"), "", tr("SVG (*.svg)"));
        if (!fn.isEmpty()) m_toolBar_plot->saveAsSVG(fn);
        });
    menu.exec(m_plot->canvas()->mapToGlobal(pos));
}

void MTFViewer::updateXScaleAxes()
{
    m_initialXMin = m_initialXMin_orig * m_current_factor;
    m_initialXMax = m_initialXMax_orig * m_current_factor;
    // 恢复初始视图范围
    m_plot->setAxisScale(QwtPlot::xBottom, m_initialXMin, m_initialXMax);

    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
}
void MTFViewer::updateYScaleAxes()
{
    m_initialYMin = m_initialYMin_orig * m_current_factor;
    m_initialYMax = m_initialYMax_orig * m_current_factor;

    m_plot->setAxisScale(QwtPlot::yLeft, m_initialYMin, m_initialYMax);
    m_plot->setAxisScale(QwtPlot::yRight, m_initialYMin, m_initialYMax);

    // 重新绘制
    m_plot->replot();
    updateAxesSettings();
}
void MTFViewer::updateAxesSettings()
{
    if (!m_settings->xAxis.autoRange)
    {
        m_plot->axisScaleEngine(QwtPlot::xBottom)->setAttribute(QwtScaleEngine::Floating, true);
        m_plot->setAxisScale(QwtPlot::xBottom, m_settings->xAxis.min, m_settings->xAxis.max,
            m_settings->xAxis.step > 0.0 ? m_settings->xAxis.step : 0.0);
    }
    else
    {
        const QwtScaleDiv div = m_plot->axisScaleDiv(QwtPlot::xBottom);
        m_settings->xAxis.min = div.lowerBound();
        m_settings->xAxis.max = div.upperBound();
        const QList<double> ticks = div.ticks(QwtScaleDiv::MajorTick);
        if (ticks.size() >= 2) m_settings->xAxis.step = std::abs(ticks[1] - ticks[0]);
    }

    if (!m_settings->yAxis.autoRange)
    {
        m_plot->axisScaleEngine(QwtPlot::yLeft)->setAttribute(QwtScaleEngine::Floating, true);
        m_plot->setAxisScale(QwtPlot::yLeft, m_settings->yAxis.min, m_settings->yAxis.max,
            m_settings->yAxis.step > 0.0 ? m_settings->yAxis.step : 0.0);
        m_plot->setAxisScale(QwtPlot::yRight, m_settings->yAxis.min, m_settings->yAxis.max,
            m_settings->yAxis.step > 0.0 ? m_settings->yAxis.step : 0.0);
    }
    else
    {
        const QwtScaleDiv div = m_plot->axisScaleDiv(QwtPlot::yLeft);
        m_settings->yAxis.min = div.lowerBound();
        m_settings->yAxis.max = div.upperBound();
        const QList<double> ticks = div.ticks(QwtScaleDiv::MajorTick);
        if (ticks.size() >= 2) m_settings->yAxis.step = std::abs(ticks[1] - ticks[0]);
    }

    m_plot->replot();

    m_simple_browser->blockSignals(true);
    m_simple_browser->applyXAxisSettings();
    m_simple_browser->applyYAxisSettings();
    m_simple_browser->blockSignals(false);


    m_initialXMin = m_plot->axisScaleDiv(QwtPlot::xBottom).lowerBound();
    m_initialXMax = m_plot->axisScaleDiv(QwtPlot::xBottom).upperBound();

    m_initialYMin = m_plot->axisScaleDiv(QwtPlot::yLeft).lowerBound();
    m_initialYMax = m_plot->axisScaleDiv(QwtPlot::yLeft).upperBound();
}
void MTFViewer::saveInitialView()
{
    // 保存初始视图范围
    m_initialXMin = m_settings->xAxis.min;
    m_initialXMax = m_settings->xAxis.max;
    m_initialYMin = m_settings->yAxis.min;
    m_initialYMax = m_settings->yAxis.max;

    m_initialXMin_orig = m_initialXMin;
    m_initialXMax_orig = m_initialXMax;
    m_initialYMin_orig = m_initialYMin;
    m_initialYMax_orig = m_initialYMax;

    m_current_factor = 1;
}

void MTFViewer::slotDisplayProperties(int value)
{
    m_simple_browser->setVisible(value);
}
bool MTFViewer::setData(std::shared_ptr<odesSolverDataStruct::chart> pChartData)
{
    if (!pChartData || pChartData->chartLineList.empty())
        return false;

    m_settings->m_lines.clear();
    m_currentSelectedIndex = -1;

    int index = 0;
    for (const auto& sourceLine : pChartData->chartLineList) {
        if (!sourceLine || sourceLine->pointList.empty())
            continue;

        MTFLine line;
        line.index = index;
        line.label = QString::fromStdString(sourceLine->lineLabel);
        line.m_style.visible = sourceLine->isDraw;
        line.m_style.lineWidth = std::isnan(sourceLine->lineWidth) ? 2.0 : sourceLine->lineWidth;
        line.m_style.lineColor = QColor::fromRgbF(
            sourceLine->color.red,
            sourceLine->color.green,
            sourceLine->color.blue);
        line.m_style.pointColor = line.m_style.lineColor;

        for (const auto& point : sourceLine->pointList) {
            if (point)
                line.data.append(QPointF(point->X, point->Y));
        }

        if (!line.data.isEmpty())
            m_settings->m_lines[index++] = line;
    }

    if (m_settings->m_lines.isEmpty())
        return false;

    if (!pChartData->chartName.empty())
        setTitle(QString::fromStdString(pChartData->chartName));

    plotData();
    m_simple_browser->updateLineCombo();
    m_simple_browser->setCurrentCurve(0);
    emit dataLoaded(true);
    return true;
}
