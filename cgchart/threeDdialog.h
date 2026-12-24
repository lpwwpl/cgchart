#ifndef THREEDDIALOG_H
#define THREEDDIALOG_H

#include "testiesExport.h"
#include <QDialog>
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
#include <memory>

#include "IESLoader.h"

enum eFillStyle { eShape, eColor };

namespace Ui { class ThreeDDialog; }

// ============================================================
// 纯 OpenGL 3D 点云/网格/曲面渲染控件
// ============================================================
class IESPointCloudWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
	Q_OBJECT

private:
	std::shared_ptr<IESLoader> m_iesLoader;

public:
	/** 构造三维 IES 绘图控件，初始化所需成员与默认状态。 */
	explicit IESPointCloudWidget(std::shared_ptr<IESLoader> iesLoader, QWidget *parent = nullptr);
	/** 析构三维 IES 绘图控件，结束其生命周期及相关资源管理。 */
	~IESPointCloudWidget();

	// 与原有接口完全一致
	/** 销毁当前绘图项并清除关联的数据。 */
	void clearPoints();
	/** 按光强半径填充三维 Shape 绘图数据。 */
	void FillShapeData();
	/** 按单位半径及光强颜色填充三维 Color 绘图数据。 */
	void FillColorData();

	/** 切换为线框的 Shape 显示模式并重建 IES 图形。 */
	void updateIESDataMesh_shape();
	/** 切换为实体着色的 Shape 显示模式并重建 IES 图形。 */
	void updateIESDataShading_shape();
	/** 切换为实体着色的 Color 显示模式并重建 IES 图形。 */
	void updateIESDataShading_Color();
	/** 切换为线框的 Color 显示模式并重建 IES 图形。 */
	void updateIESDataMesh_color();

public Q_SLOTS:
	/** 响应 XY 平面 的显示状态变化。 */
	void on_chkOXY_stateChanged(int state);
	/** 响应 XZ 平面 的显示状态变化。 */
	void on_chkOXZ_stateChanged(int state);
	/** 响应 YZ 平面 的显示状态变化。 */
	void on_chkOYZ_stateChanged(int state);
	/** 响应 坐标轴 的显示状态变化。 */
	void on_chkAxis_stateChanged(int state);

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
	void mouseReleaseEvent(QMouseEvent *e)override;
private:
	// 数据
	struct PointData {
        QVector3D pos;
        QVector3D direction;
        float intensity = 0.0f;
        bool valid = false;
    };
    struct RenderVertex {
        float px, py, pz;
        float red, green, blue;
        float nx, ny, nz;
    };
	QVector<PointData> m_pointsData;
	int m_gridRows = 0, m_gridCols = 0; // 行: phi, 列: theta (IESLoader meshgrid/flatten)
	float m_zMin = 0.0f, m_zMax = 1.0f;
    float m_sceneRadius = 1.0f;
    QVector<RenderVertex> m_renderVertices;
    QVector<GLuint> m_triangleIndices;
    QVector<GLuint> m_meshIndices;
    bool m_meshHasLines = false;
    bool m_geometryDirty = true;
	eFillStyle m_fillStyle = eShape;

	// 颜色表
	QVector<QColor> m_colorTable;

	// OpenGL 资源
	QOpenGLShaderProgram m_pointShader;
	QOpenGLShaderProgram m_lineShader;
	QOpenGLVertexArrayObject m_vao;
	QOpenGLBuffer m_vbo;
    QOpenGLVertexArrayObject m_surfaceVao;
    QOpenGLBuffer m_surfaceVbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer m_triangleIbo{QOpenGLBuffer::IndexBuffer};
    QOpenGLBuffer m_meshIbo{QOpenGLBuffer::IndexBuffer};

	// 摄像机
	QMatrix4x4 m_projection, m_view, m_model;
	float m_rotX = 0.0f, m_rotY = 0.0f;
	float m_zoom = 1.0f;
	QPointF m_lastMouse;
	bool m_dragging = false;

	// 显示开关
	bool m_showXY = false, m_showXZ = false, m_showYZ = false, m_showAxis = true;

	// 网格线、轮廓线、坐标轴等（作为成员变量，由绘制函数生成）
	QVector<QVector3D> m_axisLines;   // 坐标轴
	QVector<QVector3D> m_planeGridLines[3]; // 三个平面的极坐标网格线

	// 辅助函数
	/** 按光强数值生成连续的颜色映射表。 */
	void buildColorTable();
	/** 根据数值及当前色标映射返回对应颜色。 */
	QColor getColor(float v) const;

    /** 重建用于绘制的点、曲面或线框数据。 */
    void buildRenderGeometry();       // 计算法线和索引，仅在数据变化时执行
    /** 将顶点属性和索引数据上传至 OpenGL 缓冲区。 */
    bool uploadRenderGeometry();      // 通过独立 VAO/VBO/IBO 缓存 GPU 数据
	/** 生成场景参考坐标轴的线段。 */
	void generateAxis();               // 生成坐标轴
	/** 生成平面参考网格的线段。 */
	void generatePlaneGrids();         // 生成三个极坐标网格平面

	// 绘制函数
	/** 绘制光度或照度数据所对应的点、曲面或线框。 */
	void drawPoints(const QMatrix4x4 &mvp);
	/** 绘制指定线段集合。 */
	void drawLines(const QMatrix4x4 &mvp, const QVector<QVector3D> &lines, const QColor &color, float width = 1.0f);
	/** 绘制坐标轴及辅助参考线。 */
	void drawAxes(const QMatrix4x4 &mvp);
	/** 绘制平面参考网格。 */
	void drawPlaneGrids(const QMatrix4x4 &mvp);
	/** 绘制与当前颜色范围对应的色标与刻度。 */
	void drawColorBar(); // 使用 QPainter 绘制色标
	/** 绘制坐标轴或场景中的文字标注。 */
	void drawLabels();   // 使用 QPainter 绘制文字标签（模拟 vtkFollower）

	// 数据加载与更新
	/** 根据 Shape 或 Color 模式从 IES 数据构建顶点和光强信息。 */
	void updateDataFromIES(bool useShape);
};

// ============================================================
// 对话框类（基本不变）
// ============================================================
class TESTIES_API ThreeDDialog : public QDialog
{
	Q_OBJECT

private:
	std::shared_ptr<IESLoader> m_iesLoader;

public:
	/** 构造三维光度图对话框，初始化所需成员与默认状态。 */
	explicit ThreeDDialog(std::shared_ptr<IESLoader> iesLoader, QWidget *parent = nullptr);
	/** 析构三维光度图对话框，结束其生命周期及相关资源管理。 */
	~ThreeDDialog();
	/** 重新加载 IES 数据并刷新当前光度图。 */
	void updateIES();

public Q_SLOTS:
	/** 切换为实体着色的 Color 显示模式并重建 IES 图形。 */
	void updateIESData(bool);

private:
	Ui::ThreeDDialog *ui;
	IESPointCloudWidget *m_iesWidget;
};

#endif // THREEDDIALOG_H