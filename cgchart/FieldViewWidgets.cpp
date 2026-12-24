#include <QTimer>

#include "FieldViewWidgets.h"
#include "DataStruct.h"

#include <QAction>
#include <QComboBox>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTextStream>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <limits>

#include <qwt_scale_div.h>
#include <qwt_scale_engine.h>
#include <qwt_scale_map.h>
#include <qwt_scale_widget.h>
#include <qwt_text.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

FieldViewWidgets::FieldViewWidgets(
    QWidget* parent)
    : QWidget(parent)
{
    m_toolBar_plot =
        new PlotBase(this);

    m_plot =
        m_toolBar_plot->m_plot;

    m_grid =
        m_toolBar_plot->m_grid;

    m_settings =
        m_toolBar_plot->m_settings;

    connect(
        m_toolBar_plot,
        SIGNAL(signalFitView()),
        this,
        SLOT(fitView()));

    connect(
        m_toolBar_plot,
        SIGNAL(signalZoomIn()),
        this,
        SLOT(zoomIn()));

    connect(
        m_toolBar_plot,
        SIGNAL(signalZoomOut()),
        this,
        SLOT(zoomOut()));

    connect(
        m_toolBar_plot,
        SIGNAL(signalDisplayProperties(int)),
        this,
        SLOT(slotDisplayProperties(int)));

    m_splitter =
        new QSplitter(this);

    m_splitter->addWidget(
        m_toolBar_plot);

    QWidget* propertyPanel =
        new QWidget(this);

    QVBoxLayout* propertyLayout =
        new QVBoxLayout(propertyPanel);

    propertyLayout->setContentsMargins(
        0,
        0,
        0,
        0);

    propertyLayout->setSpacing(0);

    m_simple_browser =
        new QwtPropertyBrowser(
            m_settings,
            m_plot,
            m_grid,
            m_toolBar_plot->m_legend,
            propertyPanel);

    propertyLayout->addWidget(
        m_simple_browser,
        1);

    m_simple_browser->setMinimumWidth(
        300);

    m_simple_browser->setMaximumWidth(
        400);

    m_splitter->addWidget(
        propertyPanel);

    m_splitter->setStretchFactor(
        0,
        1);

    m_splitter->setStretchFactor(
        1,
        0);

    m_splitter->setCollapsible(
        1,
        false);

    m_splitter->setSizes(
        { 900, 300 });

    setupFieldMapTypeCombo();

    QVBoxLayout* mainLayout =
        new QVBoxLayout(this);

    mainLayout->setContentsMargins(
        0,
        0,
        0,
        0);

    mainLayout->setSpacing(0);

    mainLayout->addWidget(
        m_splitter);

    setupFieldViewPlot();
    setupInteractions();

    connect(
        m_simple_browser,
        SIGNAL(signalUpdateItemStyle(int)),
        this,
        SLOT(slotUpdateItemStyle(int)));

    connect(
        m_simple_browser,
        SIGNAL(signalXScaleAxes()),
        this,
        SLOT(updateXScaleAxes()));

    connect(
        m_simple_browser,
        SIGNAL(signalYScaleAxes()),
        this,
        SLOT(updateYScaleAxes()));

    connect(
        m_simple_browser,
        SIGNAL(signalUpdateScaleDiv()),
        this,
        SLOT(applyManualAxisRanges()));

    connect(
        m_simple_browser,
        &QwtPropertyBrowser::propertyChanged,
        this,
        &FieldViewWidgets::applyTickFonts);

    QTimer::singleShot(
        0,
        this,
        [this]() {
            if (!m_plot ||
                !m_simple_browser) {
                return;
            }

            m_plot->replot();
            updateAxesSettings();
        });

    setMinimumSize(
        640,
        480);
}


FieldViewWidgets::~FieldViewWidgets()
{
    clearData();
}

void FieldViewWidgets::setupFieldMapTypeCombo()
{
    QWidget* propertyPanel =
        m_simple_browser->parentWidget();

    if (!propertyPanel) {
        return;
    }

    QVBoxLayout* layout =
        qobject_cast<QVBoxLayout*>(
            propertyPanel->layout());

    if (!layout) {
        return;
    }

    QHBoxLayout* row =
        new QHBoxLayout();

    row->setContentsMargins(
        6,
        4,
        6,
        4);

    row->setSpacing(6);

    QLabel* label =
        new QLabel(
            QString::fromUtf8("视场图类型:"),
            propertyPanel);

    m_fieldMapTypeCombo =
        new QComboBox(
            propertyPanel);

    m_fieldMapTypeCombo->addItem(
        QString::fromUtf8("箭头"),
        Arrow);

    m_fieldMapTypeCombo->addItem(
        QString::fromUtf8("空心圆"),
        Circle);

    m_fieldMapTypeCombo->addItem(
        QString::fromUtf8("直线"),
        Line);

    m_fieldMapTypeCombo->addItem(
        QString::fromUtf8("锥角"),
        Cone);

    row->addWidget(
        label);

    row->addWidget(
        m_fieldMapTypeCombo,
        1);

    layout->insertLayout(
        0,
        row);

    connect(
        m_fieldMapTypeCombo,
        QOverload<int>::of(
            &QComboBox::currentIndexChanged),
        this,
        &FieldViewWidgets::slotFieldMapTypeChanged);
}

void FieldViewWidgets::setupFieldViewPlot()
{
    m_plot->setCanvasBackground(
        Qt::white);

    QwtText title(
        QString::fromUtf8("FOV"));

    title.setFont(
        QFont(
            QString::fromUtf8("sans"),
            12,
            QFont::Bold));

    m_plot->setTitle(title);

    m_settings->title =
        title.text();

    m_simple_browser->applyTitleSettings();

    m_plot->setAxisTitle(
        QwtPlot::xBottom,
        QString::fromUtf8("X"));

    m_plot->setAxisTitle(
        QwtPlot::yLeft,
        QString::fromUtf8("Y"));

    m_plot->setAxisScale(
        QwtPlot::xBottom,
        -m_defaultRange,
        m_defaultRange);

    m_plot->setAxisScale(
        QwtPlot::yLeft,
        -m_defaultRange,
        m_defaultRange);

    m_grid->enableX(true);
    m_grid->enableY(true);
    m_grid->enableXMin(true);
    m_grid->enableYMin(true);

    m_grid->setMajorPen(
        QPen(
            QColor(200, 200, 200),
            1,
            Qt::SolidLine));

    m_grid->setMinorPen(
        QPen(
            QColor(220, 220, 220),
            1,
            Qt::DotLine));

    m_grid->attach(
        m_plot);

    m_plot->canvas()->setContextMenuPolicy(
        Qt::CustomContextMenu);

    connect(
        m_plot->canvas(),
        &QWidget::customContextMenuRequested,
        this,
        [this](const QPoint& pos) {
            QMenu menu(this);

            QAction* resetAction =
                menu.addAction(
                    QString::fromUtf8("重置视图"));

            QAction* autoRangeAction =
                menu.addAction(
                    QString::fromUtf8("自动调整范围"));

            QAction* selectedAction =
                menu.exec(
                    m_plot->canvas()->mapToGlobal(
                        pos));

            if (selectedAction ==
                resetAction) {
                resetView();
            }
            else if (selectedAction ==
                     autoRangeAction) {
                autoScaleAxes();
            }
        });
}

void FieldViewWidgets::setupInteractions()
{
    m_panner =
        new MyPlotPanner(
            m_plot->canvas());

    m_panner->setMouseButton(
        Qt::LeftButton);

    m_magnifier =
        new MyPlotMagnifier(
            m_plot->canvas());

    m_magnifier->setMouseButton(
        Qt::RightButton,
        Qt::ControlModifier);

    m_magnifier->setWheelFactor(
        1.1);

    connect(
        m_panner,
        &MyPlotPanner::panFinished,
        this,
        &FieldViewWidgets::updateAxesSettings);

    connect(
        m_magnifier,
        &MyPlotMagnifier::zoomed,
        this,
        &FieldViewWidgets::updateAxesSettings);
}

void FieldViewWidgets::clearAllArrows()
{
    if (m_settings) {
        m_settings->m_items.clear();
    }

    for (ArrowItem* item :
         m_arrowItems) {
        if (!item) {
            continue;
        }

        item->detach();
        delete item;
    }

    m_arrowItems.clear();
}

void FieldViewWidgets::clearAllGlyphs()
{
    if (m_settings) {
        m_settings->m_items.clear();
    }

    for (FieldGlyphItem* item :
         m_glyphItems) {
        if (!item) {
            continue;
        }

        item->detach();
        delete item;
    }

    m_glyphItems.clear();
}

void FieldViewWidgets::clearData()
{
    m_fieldData.clear();

    maxMagnitude = 0.0;
    minMagnitude = 0.0;

    clearAllArrows();
    clearAllGlyphs();

    if (m_simple_browser) {
        m_simple_browser->updateItemCombo();
    }

    if (m_plot) {
        m_plot->replot();
    }
}

void FieldViewWidgets::slotUpdateItemStyle(
    int index)
{
    if (!m_settings ||
        !m_settings->m_items.contains(index)) {
        return;
    }

    MTFPlotItem& item =
        m_settings->m_items[index];

    if (!item.m_item) {
        return;
    }

    ArrowItem* arrowItem =
        dynamic_cast<ArrowItem*>(
            item.m_item);

    if (arrowItem) {
        arrowItem->setVisible(
            item.visible);

        arrowItem->m_width =
            item.m_width;

        arrowItem->m_color =
            item.m_color;

        arrowItem->m_x =
            item.m_x;

        arrowItem->m_y =
            item.m_y;

        arrowItem->m_angle =
            item.m_angle;

        arrowItem->m_length =
            item.m_length;
    }
    else {
        FieldGlyphItem* glyphItem =
            dynamic_cast<FieldGlyphItem*>(
                item.m_item);

        if (!glyphItem) {
            return;
        }

        glyphItem->setVisible(
            item.visible);

        glyphItem->width =
            item.m_width;

        glyphItem->color =
            item.m_color;

        glyphItem->x =
            item.m_x;

        glyphItem->y =
            item.m_y;

        glyphItem->angle =
            item.m_angle;

        glyphItem->length =
            item.m_length;
    }

    m_plot->replot();
}

void FieldViewWidgets::parseChartData(
    std::shared_ptr<
        odesSolverDataStruct::fieldMapChart> pChartData)
{
    m_fieldData.clear();

    maxMagnitude =
        std::numeric_limits<double>::lowest();

    minMagnitude =
        std::numeric_limits<double>::max();

    const size_t count =
        std::max(
            pChartData->point.size(),
            pChartData->startPoint.size());

    for (size_t i = 0;
         i < count;
         ++i) {
        if (i >= pChartData->point.size() &&
            i >= pChartData->startPoint.size()) {
            continue;
        }

        const odesSolverDataStruct::point2D start =
            i < pChartData->startPoint.size()
                ? pChartData->startPoint[i]
                : pChartData->point[i];

        FieldData data;

        data.index =
            static_cast<int>(i);

        data.xField =
            start.x();

        data.yField =
            start.y();

        double dx = 0.0;
        double dy = 0.0;

        if (i <
            pChartData->xDist.size()) {
            dx =
                pChartData->xDist[i];
        }

        if (i <
            pChartData->yDist.size()) {
            dy =
                pChartData->yDist[i];
        }

        if (i <
            pChartData->endPoint.size()) {
            dx =
                pChartData->endPoint[i].x() -
                start.x();

            dy =
                pChartData->endPoint[i].y() -
                start.y();
        }

        data.magnitude =
            std::sqrt(
                dx * dx +
                dy * dy);

        if (pChartData->drawType ==
                odesSolverDataStruct::scalarGraph &&
            i <
                pChartData->radiaus.size()) {
            data.magnitude =
                pChartData->radiaus[i];
        }

        if (i <
            pChartData->angles.size()) {
            data.angle =
                pChartData->angles[i];
        }
        else {
            data.angle =
                std::atan2(
                    dy,
                    dx) *
                180.0 /
                std::acos(-1.0);
        }

        m_fieldData.append(data);

        maxMagnitude =
            std::max(
                maxMagnitude,
                data.magnitude);

        minMagnitude =
            std::min(
                minMagnitude,
                data.magnitude);
    }

    if (m_fieldData.isEmpty()) {
        maxMagnitude = 0.0;
        minMagnitude = 0.0;
    }
}

bool FieldViewWidgets::setData(
    std::shared_ptr<
        odesSolverDataStruct::fieldMapChart> pChartData)
{
    if (!pChartData) {
        return false;
    }

    clearData();
    parseChartData(
        pChartData);

    if (m_fieldData.isEmpty()) {
        return false;
    }

    switch (pChartData->drawType) {
    case odesSolverDataStruct::scalarGraph:
        m_fieldMapType = Circle;
        break;

    case odesSolverDataStruct::vectorGraph:
        m_fieldMapType = Arrow;
        break;

    case odesSolverDataStruct::astigmatismGraph:
        m_fieldMapType = Line;
        break;

    case odesSolverDataStruct::comaGraph:
        m_fieldMapType = Cone;
        break;

    default:
        m_fieldMapType = Arrow;
        break;
    }

    if (m_fieldMapTypeCombo) {
        const QSignalBlocker blocker(
            m_fieldMapTypeCombo);

        m_fieldMapTypeCombo->setCurrentIndex(
            m_fieldMapType);
    }

    updateCurrentTypeView();

    return true;
}

void FieldViewWidgets::setDrawType(
    int drawType)
{
    if (drawType < Arrow ||
        drawType > Cone) {
        return;
    }

    m_fieldMapType =
        drawType;

    if (m_fieldMapTypeCombo) {
        const QSignalBlocker blocker(
            m_fieldMapTypeCombo);

        m_fieldMapTypeCombo->setCurrentIndex(
            drawType);
    }

    updateCurrentTypeView();
}

void FieldViewWidgets::slotFieldMapTypeChanged(
    int index)
{
    if (index < Arrow ||
        index > Cone) {
        return;
    }

    m_fieldMapType =
        index;

    updateCurrentTypeView();
}

void FieldViewWidgets::updateCurrentTypeView()
{
    if (m_fieldData.isEmpty()) {
        return;
    }

    updatePlot();
    saveInitialView();
    fitView();
}

void FieldViewWidgets::updatePlot()
{
    clearAllArrows();
    clearAllGlyphs();
    drawCurrentType();
}


void FieldViewWidgets::drawCurrentType()
{
    if (m_fieldMapType == Arrow) {
        autoScaleArrow();
        drawFieldArrows();
    }
    else {
        autoScaleGlyph();
        drawFieldGlyphs();
    }

    if (m_simple_browser) {
        m_simple_browser->updateItemCombo();
    }

    m_plot->replot();
}

void FieldViewWidgets::drawFieldArrows()
{
    const double xRange =
        m_plot->axisScaleDiv(
            QwtPlot::xBottom).range();

    const double yRange =
        m_plot->axisScaleDiv(
            QwtPlot::yLeft).range();

    const double baseArrowLength =
        qMin(
            xRange,
            yRange) *
        0.08;

    int index = 0;

    for (const FieldData& data :
         m_fieldData) {
        const double arrowLength =
            getArrowLength(
                data.magnitude) *
            baseArrowLength;

        const QColor arrowColor =
            getArrowColor(
                data.magnitude);

        const QPen arrowPen =
            getArrowPen(
                data.magnitude);

        ArrowItem* arrow =
            new ArrowItem(
                data.xField,
                data.yField,
                data.angle,
                arrowLength,
                arrowColor,
                arrowPen.widthF());

        arrow->attach(
            m_plot);

        m_arrowItems.append(
            arrow);

        MTFPlotItem item;
        item.index = index;
        item.m_x = data.xField;
        item.m_y = data.yField;
        item.m_angle = data.angle;
        item.m_color = arrowColor;
        item.m_length = arrowLength;
        item.m_width = arrowPen.widthF();
        item.m_group = 0;
        item.m_item = arrow;

        m_settings->m_items[index] =
            item;

        ++index;
    }
}

FieldGlyphItem* FieldViewWidgets::createGlyph(
    FieldMapType type,
    const FieldData& data) const
{
    FieldGlyphItem::Shape shape =
        FieldGlyphItem::Circle;

    if (type == Line) {
        shape =
            FieldGlyphItem::Line;
    }
    else if (type == Cone) {
        shape =
            FieldGlyphItem::Cone;
    }

    /*
     * Exactly the same sizing rule as
     * FieldGlyphWidget::loadFieldDataFile().
     */
    const double size =
        shape == FieldGlyphItem::Line
            ? data.magnitude
            : 0.12 +
                1.25 *
                    data.magnitude;

    return new FieldGlyphItem(
        shape,
        data.xField,
        data.yField,
        data.angle,
        size,
        Qt::black,
        0.8);
}

void FieldViewWidgets::drawFieldGlyphs()
{
    int index = 0;

    for (const FieldData& data :
         m_fieldData) {
        FieldGlyphItem* glyph =
            createGlyph(
                static_cast<FieldMapType>(
                    m_fieldMapType),
                data);

        glyph->attach(
            m_plot);

        m_glyphItems.append(
            glyph);

        MTFPlotItem item;
        item.index = index;
        item.m_x = data.xField;
        item.m_y = data.yField;
        item.m_angle = data.angle;
        item.m_length = glyph->length;
        item.m_color = glyph->color;
        item.m_width = glyph->width;
        item.m_group = 0;
        item.m_item = glyph;

        m_settings->m_items[index] =
            item;

        ++index;
    }
}

double FieldViewWidgets::getArrowLength(
    double magnitude) const
{
    if (maxMagnitude <=
        minMagnitude) {
        return 0.5;
    }

    const double normalized =
        (magnitude - minMagnitude) /
        (maxMagnitude - minMagnitude);

    return normalized * 1.2;
}

QPen FieldViewWidgets::getArrowPen(
    double magnitude) const
{
    double lineWidth = 1.0;

    if (maxMagnitude >
        minMagnitude) {
        const double normalized =
            (magnitude - minMagnitude) /
            (maxMagnitude - minMagnitude);

        lineWidth =
            1.0 +
            normalized * 2.0;
    }

    return QPen(
        getArrowColor(magnitude),
        lineWidth);
}

QColor FieldViewWidgets::getArrowColor(
    double magnitude) const
{
    double normalized = 0.5;

    if (maxMagnitude >
        minMagnitude) {
        normalized =
            (magnitude - minMagnitude) /
            (maxMagnitude - minMagnitude);
    }

    const int blueValue =
        100 +
        static_cast<int>(
            155 * normalized);

    const int greenValue =
        static_cast<int>(
            100 *
            (1.0 - normalized));

    return QColor(
        0,
        greenValue,
        blueValue);
}

void FieldViewWidgets::autoScaleArrow()
{
    if (m_fieldData.isEmpty()) {
        return;
    }

    double xMin =
        m_fieldData.first().xField;

    double xMax =
        xMin;

    double yMin =
        m_fieldData.first().yField;

    double yMax =
        yMin;

    for (const FieldData& data :
         m_fieldData) {
        xMin =
            qMin(
                xMin,
                data.xField);

        xMax =
            qMax(
                xMax,
                data.xField);

        yMin =
            qMin(
                yMin,
                data.yField);

        yMax =
            qMax(
                yMax,
                data.yField);
    }

    const double xRange =
        xMax - xMin;

    const double yRange =
        yMax - yMin;

    const double marginX =
        xRange * 0.1;

    const double marginY =
        yRange * 0.1;

    if (xRange < 1e-6 ||
        yRange < 1e-6) {
        m_plot->setAxisScale(
            QwtPlot::xBottom,
            -m_defaultRange,
            m_defaultRange);

        m_plot->setAxisScale(
            QwtPlot::yLeft,
            -m_defaultRange,
            m_defaultRange);

        return;
    }

    m_plot->setAxisScale(
        QwtPlot::xBottom,
        xMin - marginX,
        xMax + marginX);

    m_plot->setAxisScale(
        QwtPlot::yLeft,
        yMin - marginY,
        yMax + marginY);
}

void FieldViewWidgets::autoScaleGlyph()
{
    double xMin =
        std::numeric_limits<double>::max();

    double xMax =
        std::numeric_limits<double>::lowest();

    double yMin =
        std::numeric_limits<double>::max();

    double yMax =
        std::numeric_limits<double>::lowest();

    for (const FieldData& data :
         m_fieldData) {
        const double size =
            m_fieldMapType ==
                Line
                ? data.magnitude
                : 0.12 +
                    1.25 *
                        data.magnitude;

        const double reach =
            std::abs(size) *
            (m_fieldMapType ==
                 Cone
                 ? 1.75
                 : 1.0);

        xMin =
            std::min(
                xMin,
                data.xField - reach);

        xMax =
            std::max(
                xMax,
                data.xField + reach);

        yMin =
            std::min(
                yMin,
                data.yField - reach);

        yMax =
            std::max(
                yMax,
                data.yField + reach);
    }

    if (xMin > xMax ||
        yMin > yMax) {
        xMin = -16.0;
        xMax = 16.0;
        yMin = -16.0;
        yMax = 16.0;
    }

    double marginX =
        (xMax - xMin) * 0.05;

    double marginY =
        (yMax - yMin) * 0.05;

    if (marginX < 0.1) {
        marginX = 0.1;
    }

    if (marginY < 0.1) {
        marginY = 0.1;
    }

    m_plot->setAxisScale(
        QwtPlot::xBottom,
        xMin - marginX,
        xMax + marginX,
        0.0);

    m_plot->setAxisScale(
        QwtPlot::yLeft,
        yMin - marginY,
        yMax + marginY,
        0.0);
}

void FieldViewWidgets::resetView()
{
    autoScaleAxes();
}

void FieldViewWidgets::autoScaleAxes()
{
    if (m_settings &&
        !m_settings->xAxis.autoRange &&
        !m_settings->yAxis.autoRange) {
        applyManualAxisRanges();
        return;
    }

    if (m_fieldMapType ==
        Arrow) {
        autoScaleArrow();
    }
    else {
        autoScaleGlyph();
    }

    m_plot->replot();
    updateAxesSettings();
}

void FieldViewWidgets::saveInitialView()
{
    const QwtScaleDiv xScaleDiv =
        m_plot->axisScaleDiv(
            QwtPlot::xBottom);

    const QwtScaleDiv yScaleDiv =
        m_plot->axisScaleDiv(
            QwtPlot::yLeft);

    m_initialXMin =
        xScaleDiv.lowerBound();

    m_initialXMax =
        xScaleDiv.upperBound();

    m_initialYMin =
        yScaleDiv.lowerBound();

    m_initialYMax =
        yScaleDiv.upperBound();

    m_initialXMin_orig =
        xScaleDiv.lowerBound();

    m_initialXMax_orig =
        xScaleDiv.upperBound();

    m_initialYMin_orig =
        yScaleDiv.lowerBound();

    m_initialYMax_orig =
        yScaleDiv.upperBound();

    m_current_factor = 1.0;
}

void FieldViewWidgets::fitView()
{
    if (m_fieldData.isEmpty()) {
        return;
    }

    if (m_fieldMapType ==
        Arrow) {
        autoScaleArrow();
    }
    else {
        autoScaleGlyph();
    }

    m_plot->replot();
    saveInitialView();
    updateAxesSettings();
}

void FieldViewWidgets::zoomIn()
{
    if (m_fieldData.isEmpty()) {
        return;
    }

    m_initialXMin *= 0.9;
    m_initialXMax *= 0.9;
    m_initialYMin *= 0.9;
    m_initialYMax *= 0.9;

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

    m_current_factor *= 0.9;

    m_plot->replot();
    updateAxesSettings();
}

void FieldViewWidgets::zoomOut()
{
    if (m_fieldData.isEmpty()) {
        return;
    }

    m_initialXMin *= 1.1;
    m_initialXMax *= 1.1;
    m_initialYMin *= 1.1;
    m_initialYMax *= 1.1;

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

    m_current_factor *= 1.1;

    m_plot->replot();
    updateAxesSettings();
}

void FieldViewWidgets::updateXScaleAxes()
{
    if (!m_settings) {
        return;
    }

    if (!m_settings->xAxis.autoRange) {
        applyManualAxisRanges();
        return;
    }

    if (m_fieldMapType ==
        Arrow) {
        autoScaleArrow();
    }
    else {
        autoScaleGlyph();
    }

    m_plot->replot();
    updateAxesSettings();
}

void FieldViewWidgets::updateYScaleAxes()
{
    if (!m_settings) {
        return;
    }

    if (!m_settings->yAxis.autoRange) {
        applyManualAxisRanges();
        return;
    }

    if (m_fieldMapType ==
        Arrow) {
        autoScaleArrow();
    }
    else {
        autoScaleGlyph();
    }

    m_plot->replot();
    updateAxesSettings();
}

void FieldViewWidgets::applyManualAxisRanges()
{
    if (!m_plot ||
        !m_settings) {
        return;
    }

    if (!m_settings->xAxis.autoRange &&
        m_settings->xAxis.max >
            m_settings->xAxis.min) {
        m_plot->axisScaleEngine(
            QwtPlot::xBottom)
            ->setAttribute(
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
        m_settings->yAxis.max >
            m_settings->yAxis.min) {
        m_plot->axisScaleEngine(
            QwtPlot::yLeft)
            ->setAttribute(
                QwtScaleEngine::Floating,
                true);

        m_plot->setAxisScale(
            QwtPlot::yLeft,
            m_settings->yAxis.min,
            m_settings->yAxis.max,
            m_settings->yAxis.step > 0.0
                ? m_settings->yAxis.step
                : 0.0);
    }

    m_plot->replot();
}

void FieldViewWidgets::updateAxesSettings()
{
    if (!m_plot ||
        !m_settings ||
        !m_simple_browser) {
        return;
    }

    const QwtScaleDiv xDiv =
        m_plot->axisScaleDiv(
            QwtPlot::xBottom);

    const QwtScaleDiv yDiv =
        m_plot->axisScaleDiv(
            QwtPlot::yLeft);

    m_settings->xAxis.min =
        xDiv.lowerBound();

    m_settings->xAxis.max =
        xDiv.upperBound();

    const QList<double> xTicks =
        xDiv.ticks(
            QwtScaleDiv::MajorTick);

    if (xTicks.size() >= 2) {
        m_settings->xAxis.step =
            xTicks[1] - xTicks[0];
    }

    m_settings->yAxis.min =
        yDiv.lowerBound();

    m_settings->yAxis.max =
        yDiv.upperBound();

    const QList<double> yTicks =
        yDiv.ticks(
            QwtScaleDiv::MajorTick);

    if (yTicks.size() >= 2) {
        m_settings->yAxis.step =
            yTicks[1] - yTicks[0];
    }

    const bool oldBuilding =
        m_simple_browser->m_bBuilding;

    m_simple_browser->m_bBuilding =
        true;

    m_simple_browser->applyXAxisSettings();
    m_simple_browser->applyYAxisSettings();

    m_simple_browser->m_bBuilding =
        oldBuilding;
}

void FieldViewWidgets::applyTickFonts()
{
    if (!m_plot ||
        !m_settings) {
        return;
    }

    const auto applyFont =
        [this](
            int axis,
            const QFont& font) {
            m_plot->setAxisFont(
                axis,
                font);

            QwtScaleWidget* widget =
                m_plot->axisWidget(axis);

            if (widget) {
                widget->setFont(font);
                widget->updateGeometry();
                widget->update();
            }
        };

    applyFont(
        QwtPlot::xBottom,
        m_settings->xAxis.tickFont);

    applyFont(
        QwtPlot::yLeft,
        m_settings->yAxis.tickFont);

    m_plot->replot();
}

void FieldViewWidgets::showLegend(
    bool show)
{
    if (!m_settings ||
        !m_simple_browser) {
        return;
    }

    m_settings->legend.visible =
        show;

    m_simple_browser->
        applyLegendSettings();
}

void FieldViewWidgets::setLegendPosition(
    bool leftSide)
{
    if (!m_settings ||
        !m_simple_browser) {
        return;
    }

    m_settings->legend.position =
        leftSide
            ? QwtPlot::LeftLegend
            : QwtPlot::RightLegend;

    m_simple_browser->
        applyLegendSettings();
}

void FieldViewWidgets::slotDisplayProperties(
    int value)
{
    if (m_simple_browser) {
        m_simple_browser->setVisible(
            value != 0);
    }
}

bool FieldViewWidgets::loadFieldDataFile(
    const QString& filename)
{
    QFile file(filename);

    if (!file.open(
            QIODevice::ReadOnly |
            QIODevice::Text)) {
        QMessageBox::warning(
            this,
            QString::fromUtf8("错误"),
            QString::fromUtf8("无法打开文件: ") +
                filename);

        return false;
    }

    clearData();

    QTextStream in(&file);

    bool hasValidData = false;

    maxMagnitude =
        std::numeric_limits<double>::lowest();

    minMagnitude =
        std::numeric_limits<double>::max();

    while (!in.atEnd()) {
        const QString line =
            in.readLine().trimmed();

        if (line.isEmpty() ||
            line.startsWith(
                QString::fromUtf8("#")) ||
            line.startsWith(
                QString::fromUtf8("index"),
                Qt::CaseInsensitive)) {
            continue;
        }

        const QStringList parts =
            line.split(
                QRegularExpression(
                    QString::fromUtf8("\\s+")),
                QString::SkipEmptyParts);

        if (parts.size() < 4) {
            continue;
        }

        bool okIndex = false;
        bool okX = false;
        bool okY = false;
        bool okMagnitude = false;

        FieldData data;

        data.index =
            parts[0].toInt(
                &okIndex);

        data.xField =
            parts[1].toDouble(
                &okX);

        data.yField =
            parts[2].toDouble(
                &okY);

        data.magnitude =
            parts[3].toDouble(
                &okMagnitude);

        if (!okIndex ||
            !okX ||
            !okY ||
            !okMagnitude) {
            continue;
        }

        if (parts.size() >= 5) {
            bool okAngle = false;

            data.angle =
                parts[4].toDouble(
                    &okAngle);

            if (!okAngle) {
                continue;
            }
        }
        else {
            data.angle =
                std::atan2(
                    data.yField,
                    data.xField) *
                180.0 /
                std::acos(-1.0);
        }

        m_fieldData.append(
            data);

        maxMagnitude =
            std::max(
                maxMagnitude,
                data.magnitude);

        minMagnitude =
            std::min(
                minMagnitude,
                data.magnitude);

        hasValidData = true;
    }

    file.close();

    if (!hasValidData) {
        QMessageBox::warning(
            this,
            QString::fromUtf8("错误"),
            QString::fromUtf8(
                "文件中没有找到有效的视场数据"));

        return false;
    }

    updatePlot();
    saveInitialView();
    fitView();

    return true;
}
