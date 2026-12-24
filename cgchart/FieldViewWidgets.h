#ifndef FIELDVIEWWIDGETS_H
#define FIELDVIEWWIDGETS_H

#include <QColor>
#include <QPen>
#include <QList>
#include <QVector>
#include <QWidget>

#include <memory>

#include <qwt_plot.h>
#include <qwt_plot_grid.h>
#include <qwt_scale_map.h>

#include "PlotSetting.h"
#include "QwtPropertyBrowser.h"
#include "PlotBase.h"
#include "FieldViewWidget.h"
#include "FieldGlyphWidget.h"

namespace odesSolverDataStruct
{
    struct fieldMapChart;
}

class QComboBox;
class QSplitter;
class QToolBar;



class FieldViewWidgets : public QWidget
{
    Q_OBJECT

public:
    explicit FieldViewWidgets(QWidget* parent = nullptr);
    ~FieldViewWidgets() override;

    bool loadFieldDataFile(const QString& filename);

    bool setData(
        std::shared_ptr<odesSolverDataStruct::fieldMapChart> pChartData);

    void setDrawType(int drawType);

    void clearData();
    void resetView();
    void autoScaleAxes();
    void saveInitialView();

public Q_SLOTS:
    void slotUpdateItemStyle(int index);
    void zoomIn();
    void zoomOut();
    void fitView();

    void updateXScaleAxes();
    void updateYScaleAxes();
    void updateAxesSettings();
    void applyManualAxisRanges();
    void applyTickFonts();

    void showLegend(bool show);
    void setLegendPosition(bool leftSide);

    void slotDisplayProperties(int value);
    void slotFieldMapTypeChanged(int index);

private:
    enum FieldMapType
    {
        Arrow = 0,
        Circle = 1,
        Line = 2,
        Cone = 3
    };

private:
    void setupFieldViewPlot();
    void setupInteractions();
    void setupFieldMapTypeCombo();

    void updatePlot();
    void drawCurrentType();
    void drawFieldArrows();
    void drawFieldGlyphs();

    void clearAllArrows();
    void clearAllGlyphs();

    void autoScaleArrow();
    void autoScaleGlyph();

    void updateCurrentTypeView();

    void parseChartData(
        std::shared_ptr<odesSolverDataStruct::fieldMapChart> pChartData);

    QPen getArrowPen(double magnitude) const;
    double getArrowLength(double magnitude) const;
    QColor getArrowColor(double magnitude) const;

    FieldGlyphItem* createGlyph(
        FieldMapType type,
        const FieldData& data) const;

private:
    QwtPlot* m_plot = nullptr;

    MyPlotPanner* m_panner = nullptr;
    MyPlotMagnifier* m_magnifier = nullptr;

    QList<ArrowItem*> m_arrowItems;
    QList<FieldGlyphItem*> m_glyphItems;

    QVector<FieldData> m_fieldData;

    double maxMagnitude = 0.0;
    double minMagnitude = 0.0;

    double m_defaultRange = 50.0;

    PlotSettings* m_settings = nullptr;
    PlotBase* m_toolBar_plot = nullptr;
    QwtPlotGrid* m_grid = nullptr;
    QToolBar* m_toolBar = nullptr;
    QwtPropertyBrowser* m_simple_browser = nullptr;
    QSplitter* m_splitter = nullptr;
    QComboBox* m_fieldMapTypeCombo = nullptr;

    int m_fieldMapType = Arrow;

    double m_current_factor = 1.0;

    double m_initialXMin = 0.0;
    double m_initialXMax = 0.0;
    double m_initialYMin = 0.0;
    double m_initialYMax = 0.0;

    double m_initialXMin_orig = 0.0;
    double m_initialXMax_orig = 0.0;
    double m_initialYMin_orig = 0.0;
    double m_initialYMax_orig = 0.0;
};

#endif // FIELDVIEWWIDGETS_H
