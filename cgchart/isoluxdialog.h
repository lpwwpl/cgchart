#ifndef ISOLUXDIALOG_H
#define ISOLUXDIALOG_H

#include "cgchartExport.h"
#include <QDialog>
#include <memory>
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <QVector3D>
#include <QVector>
#include <QPointF>
#include <QColor>
#include <QPainter>

#include "IESIsoWidget.h"
#include "IESLoader.h"
#include "cgchartExport.h"
enum EPlaneType
{
	ePlaneX = 0,
	ePlaneY,
	ePlaneZ,
	ePlaneX_,
	ePlaneY_,
	ePlaneZ_
};

namespace Ui {
	class ISOLuxDialog;
}

// ============================================================
// 纯 OpenGL 3D 绘图类（替代 VTK 渲染）
// ============================================================
class ISOLuxPlot : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
	Q_OBJECT
public:
	/** 构造等照度绘图控件，初始化所需成员与默认状态。 */
	explicit ISOLuxPlot(std::shared_ptr<IESLoader> iesLoader, QWidget *parent = nullptr);
	/** 析构等照度绘图控件，结束其生命周期及相关资源管理。 */
	~ISOLuxPlot();

	// 与原有接口完全一致
	/** 显示或隐藏场景坐标轴。 */
	void setAxisVisibility(bool visible);
	/** 显示或隐藏场景参考网格。 */
	void setGridVisibility(bool visible);
	/** 销毁当前绘图项并清除关联的数据。 */
	void clearPoints();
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
	/** 将三维视图恢复为预设等轴测观察方向。 */
	void setViewToIsometric45();

protected:
	/** 创建 OpenGL 上下文所需的着色器、缓存及绘制状态。 */
	void initializeGL() override;
	/** 窗口尺寸发生改变时更新视口和投影。 */
	void resizeGL(int w, int h) override;
	/** 根据当前渲染状态绘制场景及辅助图形。 */
	void paintGL() override;

	/** 处理鼠标按下，记录交互起点或拾取位置。 */
	void mousePressEvent(QMouseEvent *event) override;
	/** 处理鼠标移动，更新拖动、平移或拾取状态。 */
	void mouseMoveEvent(QMouseEvent *event) override;
	/** 响应鼠标滚轮，调整当前视图的缩放。 */
	void wheelEvent(QWheelEvent *event) override;
	/** 处理鼠标释放，结束拖动或点击操作。 */
	void mouseReleaseEvent(QMouseEvent *event)override;
private:
	struct PointData {
		QVector3D pos;
		float intensity;
	};
	QVector<PointData> m_pointData;
	int m_gridSize = 0;
	float m_zMin = 0.0f, m_zMax = 1.0f;
	float m_halfMap = 1.0f;
	int m_levelCount = 5;

	QVector<QColor> m_colorTable;
	QOpenGLShaderProgram m_pointShader;
	QOpenGLShaderProgram m_lineShader;
	QOpenGLVertexArrayObject m_vao;
	QOpenGLBuffer m_vbo;

	QMatrix4x4 m_projection;
	QMatrix4x4 m_view;
	QMatrix4x4 m_model;
	float m_rotX = 0.0f, m_rotY = 0.0f;
	float m_zoom = 1.0f;
	QPointF m_lastMousePos;
	bool m_isDragging = false;
	std::shared_ptr<IESLoader> m_iesLoader;

	QVector<QVector3D> m_gridLines;
	QVector<QVector3D> m_contourLines;
	bool m_axisVisible = true;
	bool m_gridVisible = true;

	/** 按光强数值生成连续的颜色映射表。 */
	void buildColorTable();
	/** 根据数值及当前色标映射返回对应颜色。 */
	QColor getColor(float value) const;
	/** 按当前光度数据和绘图参数生成场景数据。 */
	void generateData(const QVector<QVector3D>& positions, const QVector<float>& intensities);
	/** 生成平面参考网格的线段。 */
	void buildGridLines();
	/** 根据照度栅格数据生成等照度线。 */
	void buildContourLines();

	/** 绘制光度或照度数据所对应的点、曲面或线框。 */
	void drawPoints(const QMatrix4x4& mvp);
	/** 绘制平面参考网格。 */
	void drawGridLines(const QMatrix4x4& mvp);
	/** 绘制计算得到的等照度线。 */
	void drawContourLines(const QMatrix4x4& mvp);
	/** 绘制坐标轴及辅助参考线。 */
	void drawAxes(const QMatrix4x4& mvp);
	/** 绘制与当前颜色范围对应的色标与刻度。 */
	void drawColorBar();
};

// ============================================================
// 对话框类（保持不变）
// ============================================================
class CGCHART_API ISOLuxDialog : public QDialog
{
	Q_OBJECT

public:
	/** 构造等照度图对话框，初始化所需成员与默认状态。 */
	explicit ISOLuxDialog(std::shared_ptr<IESLoader> iesLoader, QWidget *parent = nullptr);
	/** 析构等照度图对话框，结束其生命周期及相关资源管理。 */
	~ISOLuxDialog();
	/** 重新加载 IES 数据并刷新当前光度图。 */
	void updateIES();

public Q_SLOTS:
	/** 响应二维显示模式切换并更新相关设置。 */
	void on_rb2D_toggled();
	/** 响应三维显示模式切换并更新相关设置。 */
	void on_rb3D_toggled();
	/** 响应绘图半宽变化并重新计算图形。 */
	void on_spinHalfMapWidth_valueChanged(int);
	/** 响应光源距离变化并重新计算图形。 */
	void on_spinDistance_valueChanged(int);
	/** 响应切平面选择变化并刷新显示。 */
	void on_cmbPlane_currentIndexChanged(int);
	/** 响应等照度级数变化并重新计算图形。 */
	void on_spinLevels_valueChanged(int);
	/** 响应 网格 的显示状态变化。 */
	void on_chkGrid_stateChanged(int);
	/** 响应单位选项 0切换并更新相关设置。 */
	void on_rbUnit0_toggled();
	/** 响应单位选项 1切换并更新相关设置。 */
	void on_rbUnit1_toggled();
	/** 响应采样点数变化并重新计算图形。 */
	void on_spinNbOfPoints_valueChanged(int);

private:
	Ui::ISOLuxDialog *ui;
	std::shared_ptr<IESLoader> m_iesLoader;
	double m_m2feet;
	IESIsoWidget* m_isoWidget;
	ISOLuxPlot* m_3dplot;   // 现在指向纯 OpenGL 控件
};

#endif // ISOLUXDIALOG_H