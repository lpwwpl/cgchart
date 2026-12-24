#ifndef JONESVIEWWIDGET_H
#define JONESVIEWWIDGET_H

#include <QWidget>
#include <QVector>
#include <QColor>
#include <QPolygonF>
#include <qwt_plot.h>
#include <qwt_plot_item.h>
#include <qwt_scale_map.h>

#include "PlotSetting.h"
#include "QwtPropertyBrowser.h"
#include "PlotBase.h"

class QSplitter;
class QCheckBox;

struct JonesVector {
	double x;
	double y;
	double azimuth;     // 弧度
	double ellipticity; // 弧度
};

class JonesPlotItem : public QwtPlotItem
{
public:
	/** 构造偏振椭圆绘图项，初始化所需成员与默认状态。 */
	JonesPlotItem(double x, double y, double azimuth, double ellipticity,
		const QColor& color, double width, double sizeData,
		double ellMin, double ellMax);
	/** 析构偏振椭圆绘图项，结束其生命周期及相关资源管理。 */
	virtual ~JonesPlotItem() {}

	/** 根据坐标映射绘制自定义图元。 */
	virtual void draw(QPainter* painter,
		const QwtScaleMap& xMap, const QwtScaleMap& yMap,
		const QRectF& canvasRect) const override;

	/** 设置偏振椭圆上的方向箭头是否显示。 */
	void setShowArrow(bool show) { m_showArrow = show; }
	/** 设置偏振椭圆绘制时的尺寸。 */
	void setEllipseSize(double sizeData) { m_ellipseSize = sizeData; }
	/** 设置偏振椭圆参数或椭圆率的显示范围。 */
	void setEllRange(double minV, double maxV) { m_ellMin = minV; m_ellMax = maxV; }
	/** 设置零椭圆率时是否以线段绘制。 */
	void setZeroEllipticityAsLine(bool enabled) { m_zeroEllipticityAsLine = enabled; }

public:
	double m_x, m_y;
	double m_azimuth;
	double m_ellipticity;
	QColor m_color;
	double m_width;
	double m_ellipseSize;
	double m_ellMin;
	double m_ellMax;

private:
	bool   m_showArrow = true;
	bool   m_zeroEllipticityAsLine = true;
};

class JonesViewWidget : public QWidget
{
	Q_OBJECT

public:
	/** 构造偏振椭圆视图，初始化所需成员与默认状态。 */
	explicit JonesViewWidget(QWidget* parent = nullptr);
	/** 析构偏振椭圆视图，结束其生命周期及相关资源管理。 */
	~JonesViewWidget();

	/** 读取文件并构建当前控件的绘图数据。 */
	bool loadDataFromFile(const QString& filename);
	/** 销毁当前绘图项并清除关联的数据。 */
	void clearData();
	/** 恢复已保存的初始坐标范围和缩放状态。 */
	void resetView();
	/** 计算有效绘图数据的范围，并使坐标轴适应数据。 */
	void autoScaleAxes();
	/** 保存当前坐标轴范围，作为恢复初始视图的基准。 */
	void saveInitialView();

public Q_SLOTS:
	/** 刷新图元的样式、可见性和几何显示。 */
	void slotUpdateItemStyle(int index);
	/** 放大当前绘图视图。 */
	void zoomIn();
	/** 缩小当前绘图视图。 */
	void zoomOut();
	/** 恢复已保存的初始坐标范围和缩放状态。 */
	void fitView();

	/** 根据当前数据和缩放状态更新 X 轴的自动范围。 */
	void updateXScaleAxes();
	/** 根据当前数据和缩放状态更新 Y 轴的自动范围。 */
	void updateYScaleAxes();
	/** 根据当前绘图坐标范围同步属性面板中的轴设置。 */
	void updateAxesSettings();
	/** 在属性面板确认手动范围后应用坐标轴最大值、最小值和步长。 */
	void applyManualAxisRanges();
	/** 应用坐标轴刻度文字的字体设置。 */
	void applyTickFonts();
	/** 控制图例的显示或隐藏。 */
	void showLegend(bool show);
	/** 设置图例的显示位置。 */
	void setLegendPosition(bool leftSide);
	/** 根据工具栏状态显示或隐藏属性编辑面板。 */
	void slotDisplayProperties(int);

	/** 统一更新全部偏振椭圆的显示尺寸。 */
	void setAllEllipseSize(double sizeData);
	/** 统一设置偏振椭圆箭头的显示状态。 */
	void setAllEllipseShowArrow(bool show);

private:
	/** 创建绘图区、坐标轴、网格及图例。 */
	void setupFieldViewPlot();
	/** 设置绘图窗口的鼠标拾取、平移、缩放等交互。 */
	void setupInteractions();
	/** 根据当前模型数据和配置更新绘图区。 */
	void updatePlot(const QVector<JonesVector>& data);
	/** 销毁当前绘图项并清除关联的数据。 */
	void clearAllJonesItems();
	/** 保持 X、Y 坐标轴的比例，避免图形变形。 */
	void enforceAspectRatio(double aspect = 1.0);

	QwtPlot* m_plot;
	MyPlotPanner* m_panner;
	MyPlotMagnifier* m_magnifier;

	QList<JonesPlotItem*> m_jonesItems;
	QVector<JonesVector> m_jonesData;

	double m_defaultRange = 1.5;
	double m_initialXMin, m_initialXMax;
	double m_initialYMin, m_initialYMax;
	double m_initialXMin_orig, m_initialXMax_orig;
	double m_initialYMin_orig, m_initialYMax_orig;
	double m_current_factor = 1;

	double m_ellipseSize = 0.025;
	bool   m_keepAspect = true;

	PlotSettings* m_settings;
	PlotBase* m_toolBar_plot;
	QwtPlotGrid* m_grid;
	QwtPropertyBrowser* m_simple_browser;
	QCheckBox* m_zeroEllipticityLineCheck;
	QWidget* m_propertyPanel;
	QSplitter* m_splitter;
};

#endif // JONESVIEWWIDGET_H