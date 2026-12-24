#ifndef ISOLUXDIALOG_H
#define ISOLUXDIALOG_H

#include <QDialog>
#include <memory>
#include "vtkMath.h"
#include "QVTKOpenGLNativeWidget.h"
#include <omp.h>
#include "IESIsoWidget.h"
#include "IESLoader.h"

class IESIsoWidget;
class vtkRenderer;
class vtkPoints;
class vtkFloatArray;
class vtkPolyData;
class vtkVertexGlyphFilter;
class vtkPolyDataMapper;
class vtkActor;
class vtkColorTransferFunction;
class vtkScalarBarActor;
class vtkMapper2D;
class vtkStructuredGrid;
class vtkDataSetSurfaceFilter;
class vtkLookupTable;
class vtkCubeAxesActor;
class vtkOrientationMarkerWidget;
class vtkAxesActor;
class vtkRenderWindowInteractor;
class vtkPolyDataNormals;
class vtkContourFilter;
class vtkExtractEdges;
class vtkDelaunay2D;
class vtkSurfaceReconstructionFilter;
class vtkGaussianSplatter;
class vtkElevationFilter;
class vtkSmoothPolyDataFilter;
class vtkVertexGlyphFilter;
//using namespace Qwt3D;
class vtkExtractSurface;
class vtkCellArray;
enum EPlaneType
{
    ePlaneX=0,
    ePlaneY,
    ePlaneZ,
    ePlaneX_,
    ePlaneY_,
    ePlaneZ_
};
namespace Ui {
class ISOLuxDialog;
}

//class ISOLuxPlot : public QImGuiInterface, public QImguiSingleton<ISOLuxPlot>
//{
//public:
//    explicit ISOLuxPlot(std::shared_ptr<IESLoader> iesLoader);
//    void OnImguiFrameShow()  override;
//    void preGlWidgetChange() override;
//    void onGlWidgetChanged() override;
//    void generateMeshIndices();
//
//
//    ImPlot3DPoint* vtx;
//    unsigned int* itx;
//};

class ISOLuxPlot : public QVTKOpenGLNativeWidget
{
public:
    /** 构造等照度绘图控件，初始化所需成员与默认状态。 */
    explicit ISOLuxPlot(std::shared_ptr<IESLoader> iesLoader);


    //double fixtureX;
    //double fixtureY;
    //double fixtureZ;
    //double calculationWidth;
    //double workplaneHeight;
    //double gridSpacing;
    //int m_levelSize;
    //bool m_bUseGrid;
    //double maxIlluminance;
    //double minIlluminance;
    //int m_numOfPoints;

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
    //double calculateIlluminanceAtPoint(double x, double y, double z);
    // ///////-z
    //double calculateIlluminanceAtPoint_(double x, double y, double z);
    /** 根据场景数据范围更新三维坐标轴边界。 */
    void updateCubeAxesBounds();

    /** 按光强数值生成连续的颜色映射表。 */
    vtkSmartPointer<vtkLookupTable> createColorLookupTable();
    /** 绘制与当前颜色范围对应的色标与刻度。 */
    vtkSmartPointer<vtkScalarBarActor> createScalarBar(vtkLookupTable* lut);
    /** 生成平面参考网格的线段。 */
    vtkSmartPointer<vtkActor> createCoordinateGrid();

    std::shared_ptr<IESLoader> m_iesLoader;
    vtkSmartPointer<vtkLookupTable> m_lut;
    vtkSmartPointer<vtkRenderer> m_renderer;          // 场景渲染器
    vtkSmartPointer<vtkPoints> m_points;              // 点云坐标
    vtkSmartPointer<vtkFloatArray> m_intensities;     // 强度值
    vtkSmartPointer<vtkPolyData> m_polyData;          // 点云数据
    vtkSmartPointer<vtkVertexGlyphFilter> m_glyphFilter; // 将点显示为顶点
    vtkSmartPointer<vtkDataSetSurfaceFilter> surfaceFilter;
    vtkSmartPointer<vtkPolyDataMapper> m_mapper;      // 数据映射器
    vtkSmartPointer<vtkActor> m_actor;                // 场景中的演员
    vtkSmartPointer<vtkColorTransferFunction> m_colorTransferFunction; // 颜色映射函数
    vtkSmartPointer<vtkScalarBarActor> m_scalarBarActor;  // 色标演员
    vtkSmartPointer<vtkStructuredGrid> structuredGrid;
    vtkSmartPointer<vtkCubeAxesActor> cubeAxesActor;
    vtkSmartPointer<vtkAxesActor> axes;
    vtkSmartPointer<vtkOrientationMarkerWidget> axesWidget;
    vtkSmartPointer<vtkRenderWindowInteractor> interactor;
    vtkSmartPointer<vtkContourFilter> contourFilter;
    vtkSmartPointer<vtkActor> contourActor;
    vtkSmartPointer<vtkPolyDataMapper> contourMapper;
    vtkSmartPointer<vtkCellArray> lines;


    vtkSmartPointer<vtkDelaunay2D> delaunay;
    vtkSmartPointer<vtkExtractEdges> extractEdges;
    vtkSmartPointer<vtkPolyDataMapper> wireframeMapper;
    vtkSmartPointer<vtkActor> wireframeActor;


    vtkSmartPointer<vtkPolyDataMapper> surfaceMapper;
    vtkSmartPointer<vtkActor> surfaceActor;
    //vtkSmartPointer<vtkPolyDataNormals> normalGenerator;
    double zmin;
    double zmax;

    double m_size = 25;
    // 坐标轴边界
    double bounds[6];
};

class ISOLuxDialog : public QDialog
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
    Ui::ISOLuxDialog*ui;

    double m_m2feet;
    IESIsoWidget* m_isoWidget;
    ISOLuxPlot* m_3dplot;
};

#endif // ISOLUXDIALOG_H
