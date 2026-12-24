#ifndef MTFVIEWWIDGET_H
#define MTFVIEWWIDGET_H
#include <memory>
#include <QWidget>
#include <QVector>
#include <QPointF>
#include <QString>
#include <QColor>
#include <QMap>
#include <QToolBar>
#include <QSplitter>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_panner.h>
#include <qwt_plot_magnifier.h>
#include <qwt_plot_picker.h>
#include <qwt_legend.h>
#include <qwt_legend_label.h>
#include <qwt_picker_machine.h>
#include <qwt_text.h>
#include <qwt_symbol.h>
#include "PlotSetting.h"
#include "QwtPropertyBrowser.h"
#include "SimplePropertyBrowser.h"


#include "PlotBase.h"
namespace odesSolverDataStruct
{
	struct chart;
}

class MTFViewer : public QWidget
{
    Q_OBJECT

public:
    explicit MTFViewer(QWidget* parent = nullptr);
    ~MTFViewer();

    // 数据加载
    bool loadFromFile(const QString& filename);
    bool loadFromString(const QString& data);
    void clearData();

    // 视图控制
    void setXRange(double min, double max);
    void setYRange(double min, double max);
    void setTitle(const QString& title);
    void setLegendPosition(bool leftSide);
    void showLegend(bool show);
    void saveInitialView();
    // 自动缩放
    void autoScaleAxes();

	bool setData(std::shared_ptr<odesSolverDataStruct::chart> pChartData);
signals:
    void dataLoaded(bool success);
    void errorOccurred(const QString& message);

private slots:
    void onPlotClicked(const QPointF& pos);
    void updateLegendSelection(QwtPlotCurve* curve, bool selected);
    bool eventFilter(QObject* object, QEvent* event);
    void onLegendChecked(const QVariant& itemInfo, bool on, int);
    void showContextMenu(const QPoint& pos);

    void updateXScaleAxes();
    void updateYScaleAxes();
    void updateAxesSettings();
public Q_SLOTS:
    void zoomIn();
    void zoomOut();
    void fitView();
    void slotDisplayProperties(int);
private:
    void setupUI();
    void setupInteractions();
    void plotData();
    QColor getColorFromName(const QString& colorName);
    void updateCurveSelection(int curveIndex, bool selected);
    void clearAllSelections();


    QwtPlot* m_plot;
    QString m_currentFile;

    QwtPlotGrid* m_grid;
    //QwtLegend* m_legend;
    QToolBar* m_toolBar;
    QwtPropertyBrowser* m_simple_browser;
    QSplitter* m_splitter;

    // 交互对象
    MyPlotPanner* m_panner;
    MyPlotMagnifier* m_magnifier;
    QwtPlotPicker* m_picker;

    // 默认范围
    double m_defaultXMin = 0.0, m_defaultXMax = 200.0;
    double m_defaultYMin = 0.0, m_defaultYMax = 1.1;

    int m_currentSelectedIndex = -1;
    QVector<QColor> m_defaultColors;

    PlotSettings* m_settings;
    PlotBase* m_toolBar_plot;

    double m_current_factor = 1;
    double m_initialXMin, m_initialXMax;        // 初始X轴范围
    double m_initialYMin, m_initialYMax;        // 初始Y轴范围

    double m_initialXMin_orig, m_initialXMax_orig;        // 初始X轴范围
    double m_initialYMin_orig, m_initialYMax_orig;        // 初始Y轴范围
};

#endif // MTFVIEWWIDGET_H