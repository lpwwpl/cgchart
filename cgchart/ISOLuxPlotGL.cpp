#include "isoluxdialog.h"
#include <utility>
#include "ui_isoluxdialog.h"
#include "IESIsoWidget.h"

#include "IESLoader.h"
#include <QOpenGLWidget>
// 包含必要的VTK头文件
#include <vtkRenderer.h>
#include <vtkPoints.h>
#include <vtkFloatArray.h>
#include <vtkPolyData.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkColorTransferFunction.h>
#include <vtkRenderWindow.h>
#include <vtkObjectFactory.h>
#include <vtkPointData.h>
#include <vtkScalarBarActor.h>
#include <vtkTextProperty.h>
#include <vtkMapper2D.h>
#include <vtkStructuredGrid.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkLookupTable.h>
#include <vtkCubeAxesActor.h>
#include <vtkStructuredGridGeometryFilter.h>
#include <vtkCamera.h>
#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkPolyDataNormals.h>
#include <vtkContourFilter.h>
#include <vtkProperty.h>
#include <vtkDelaunay2D.h>
#include <vtkExtractEdges.h>

#include <vtkSurfaceReconstructionFilter.h>
#include <vtkGaussianSplatter.h>
#include <vtkElevationFilter.h>
//#include <vtkVertexGlyphFilter.h>
#include <vtkSmoothPolyDataFilter.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkExtractSurface.h>
#include <vtkLine.h>
/** 构造等照度绘图控件，初始化所需成员与默认状态。 */
ISOLuxPlot::ISOLuxPlot(std::shared_ptr<IESLoader> iesLoader)/*:vtx(nullptr),itx(nullptr)*/
{ 
    m_iesLoader = std::move(iesLoader);
    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    m_points = vtkSmartPointer<vtkPoints>::New();
    m_intensities = vtkSmartPointer<vtkFloatArray>::New();
    m_polyData = vtkSmartPointer<vtkPolyData>::New();
    m_glyphFilter = vtkSmartPointer<vtkVertexGlyphFilter>::New();
    surfaceFilter = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
    lines = vtkSmartPointer<vtkCellArray>::New();
    // 初始化边界
    for (int i = 0; i < 6; ++i) {
        bounds[i] = 0.0;
    }

    //createColorLookupTable();
    createCoordinateGrid();
    createScalarBar(m_lut);

    // 创建映射器
    m_mapper = vtkSmartPointer<vtkPolyDataMapper>::New(); 
    m_mapper->SetScalarRange(m_intensities->GetRange());
    m_mapper->SetLookupTable(createColorLookupTable());
    m_mapper->SetScalarModeToUsePointData();
    // 创建演员
    m_actor = vtkSmartPointer<vtkActor>::New();
    m_actor->GetProperty()->SetColor(0, 0, 0); // 天蓝色线框
    m_actor->SetMapper(m_mapper);
    m_renderer->AddActor(m_actor);

    //gridSpacing = 0.1;
    //calculationWidth = 20;
    m_size = 25;
    

    contourFilter = vtkSmartPointer<vtkContourFilter>::New();
    contourFilter->SetInputData(m_polyData);
    //contourFilter->GenerateValues(m_levelSize, zmin, zmax);
    contourMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    contourMapper->SetInputConnection(contourFilter->GetOutputPort());
    contourActor = vtkSmartPointer<vtkActor>::New();
    contourActor->SetMapper(contourMapper);
    contourActor->GetProperty()->SetColor(0, 0, 0); // 黑色轮廓线
    contourActor->GetProperty()->SetLineWidth(10);
    contourActor->GetProperty()->SetPointSize(2);
    contourActor->GetProperty()->EdgeVisibilityOn();  // 边缘可见
    m_renderer->AddActor(contourActor);

    delaunay = vtkSmartPointer<vtkDelaunay2D>::New();
    delaunay->SetInputData(m_polyData);
    //delaunay->SetTolerance(0.001);
    //delaunay->SetAlpha(0.001);
    delaunay->Update();
    //extractEdges = vtkSmartPointer<vtkExtractEdges>::New();
    //extractEdges->SetInputConnection(delaunay->GetOutputPort());
    //extractEdges->Update();
    //wireframeMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    //wireframeMapper->SetInputConnection(extractEdges->GetOutputPort());
    //wireframeMapper->SetScalarRange(zmin, zmax);
    //wireframeMapper->SetLookupTable(m_lut);
    //wireframeMapper->ScalarVisibilityOn();
    //wireframeActor = vtkSmartPointer<vtkActor>::New();
    //wireframeActor->SetMapper(wireframeMapper);
    //wireframeActor->GetProperty()->SetLineWidth(1);
    //wireframeActor->GetProperty()->SetColor(0,0,0); // 蓝色线网

    surfaceMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    surfaceMapper->SetInputConnection(delaunay->GetOutputPort());
    surfaceMapper->SetScalarRange(zmin, zmax);
    surfaceMapper->SetLookupTable(m_lut);
    surfaceActor = vtkSmartPointer<vtkActor>::New();
    surfaceActor->SetMapper(surfaceMapper);
    surfaceActor->GetProperty()->SetOpacity(1); // 非常透明的表面

    //m_renderer->AddActor(wireframeActor);
    m_renderer->AddActor(surfaceActor); // 可选：添加透明表面


    m_mapper->SetInputData(m_polyData);


    m_scalarBarActor->SetTitle("Intensity");  // 设置标题
    m_scalarBarActor->SetMaximumNumberOfColors(256); // 设置颜色数量
    m_renderer->AddActor2D(m_scalarBarActor);
    this->renderWindow()->AddRenderer(m_renderer);
}


//void ISOLuxPlot::preGlWidgetChange() {
//    //release image texture
//}
//void ISOLuxPlot::onGlWidgetChanged() {
//    //create image texture
//
//}
//void ISOLuxPlot::generateMeshIndices() {
//    // 简单的网格生成算法 (仅用于演示)
//    // 实际应用中应该使用更复杂的算法如Poisson重建或Delaunay三角化
//    const int theta = 1810;
//    const int phi = 361;
//    const int numPoints = theta * phi;
//
//    // 创建规则网格
//    QVector<QVector3D> gridVertices;
//    QVector<float> gridValues;
//
//   
//}
//void ISOLuxPlot::OnImguiFrameShow()
//{

    //ImGui::Begin("HELLO IMGUI", 0, 0);
    //ImPlot3DSurfaceFlags flags = ImPlot3DSurfaceFlags_NoMarkers;


    //long N = m_iesLoader->coords.size();
    //float* xs = new float[N];
    //float* ys = new float[N];
    //float* zs = new float[N];
    //static float t = 0.0f;
    ////t += ImGui::GetIO().DeltaTime;
    //double range_min = INFINITY;
    //double range_max = -INFINITY;
    //if(!vtx)
    //    vtx = new ImPlot3DPoint();
    //if (!itx)
    //    itx = new unsigned int[N];
    //for (long i = 0; i < m_iesLoader->coords.size(); i++) {

    //    QVector3D p = m_iesLoader->coords[i];
    //    xs[i] = p.x();
    //    ys[i] = p.y();
    //    zs[i] = p.z();
    //    vtx->x = p.x();
    //    vtx->y = p.y();
    //    vtx->z = p.z();
    //    itx[i] = p.length();
    //    if (zs[i] < range_min)range_min = zs[i];
    //    if (zs[i] > range_max)range_max = zs[i];
    //}

    //if (ImPlot3D::BeginPlot("Surface Plots", ImVec2(-1, 400), ImPlot3DFlags_NoClip)) {
    //    ImPlot3D::SetupAxesLimits(-1, 1, -1, 1, -1.5, 1.5);

    //    // Set fill style
    //    ImPlot3D::PushStyleVar(ImPlot3DStyleVar_FillAlpha, 0.8f);
    //    // Set line style
    //    ImPlot3D::SetNextLineStyle(ImPlot3D::GetColormapColor(1));

    //    // Set marker style
    //    ImPlot3D::SetNextMarkerStyle(ImPlot3DMarker_Square, IMPLOT3D_AUTO, ImPlot3D::GetColormapColor(2));

    //    // Plot the surface
    //    //if (custom_range)
    //    ImPlot3D::PlotMesh("Wave Surface", vtx,itx,N,N);
    //        //ImPlot3D::PlotSurface("Wave Surface", xs, ys, zs, 361, 181, (double)range_min, (double)range_max, flags);
    //    //else
    //    //    ImPlot3D::PlotSurface("Wave Surface", xs, ys, zs, N, N, 0.0, 0.0, flags);

    //    // End the plot
    //    ImPlot3D::PopStyleVar();
    //    ImPlot3D::EndPlot();
    //}
    //delete []vtx;
    //delete[]itx;
    //itx = nullptr;
    //vtx = nullptr;
    //delete []xs;
    //delete []ys;
    //delete []zs;
    //ImGui::End();
//}
/** 构造等照度图对话框，初始化所需成员与默认状态。 */
ISOLuxDialog::ISOLuxDialog(std::shared_ptr<IESLoader> iesLoader, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ISOLuxDialog)
    , m_iesLoader(std::move(iesLoader))
{
    ui->setupUi(this);

    m_isoWidget = new IESIsoWidget(m_iesLoader);
    QHBoxLayout* hLayout = new QHBoxLayout();
    ui->iso2d->setLayout(hLayout);
    hLayout->addWidget(m_isoWidget);

    m_3dplot = new ISOLuxPlot(m_iesLoader);
    QHBoxLayout* hLayout3d = new QHBoxLayout();
    ui->iso3d->setLayout(hLayout3d);
    hLayout3d->addWidget(m_3dplot);

    ui->spinLevels->setValue(5);
    ui->spinDistance->setValue(5);
    ui->spinHalfMapWidth->setValue(10);
    ui->rbUnit0->setChecked(true);
    ui->spinNbOfPoints->setValue(61);
    ui->rb2D->setChecked(true);


    ui->spinLevels->setFocusPolicy(Qt::NoFocus);
    ui->spinNbOfPoints->setFocusPolicy(Qt::NoFocus);
    Qt::WindowFlags flags = Qt::Dialog;
    // 添加最大化和最小化按钮
    flags |= Qt::WindowMinMaxButtonsHint;
    // 添加关闭按钮
    flags |= Qt::WindowCloseButtonHint;
    setWindowFlags(flags);
    m_m2feet = 3.2808399;
}

/** 响应绘图半宽变化并重新计算图形。 */
void ISOLuxDialog::on_spinHalfMapWidth_valueChanged(int)
{
    updateIES();
}
/** 响应等照度级数变化并重新计算图形。 */
void ISOLuxDialog::on_spinLevels_valueChanged(int)
{
    updateIES();
}
/** 响应光源距离变化并重新计算图形。 */
void ISOLuxDialog::on_spinDistance_valueChanged(int)
{
    updateIES();
}
/** 响应采样点数变化并重新计算图形。 */
void ISOLuxDialog::on_spinNbOfPoints_valueChanged(int)
{
    updateIES();
}
/** 响应 网格 的显示状态变化。 */
void ISOLuxDialog::on_chkGrid_stateChanged(int value)
{
    m_iesLoader->m_bUseGrid = value;
    updateIES();
}
/** 响应切平面选择变化并刷新显示。 */
void ISOLuxDialog::on_cmbPlane_currentIndexChanged(int plane)
{
    bool is2D = ui->rb2D->isChecked();
    double distance = ui->spinDistance->value();
    double halfMap = ui->spinHalfMapWidth->value();

    m_iesLoader->m_levelSize = ui->spinLevels->value();
    m_iesLoader->m_numOfPoints = ui->spinNbOfPoints->value();

    switch (plane)
    {
    case ePlaneX:
    {
        m_iesLoader->m_levelSize = ui->spinLevels->value();
        m_iesLoader->m_numOfPoints = ui->spinNbOfPoints->value();
        if (is2D)
        {
            m_isoWidget->updateIESYZ(distance,halfMap);
        }
        else
        {
            m_3dplot->updateIESYZ(distance,halfMap);
        }
        //if()
    }
        break;
    case ePlaneY:
    {
        if (is2D)
        {
            m_isoWidget->updateIESXZ(distance, halfMap);
        }
        else
        {
            m_3dplot->updateIESXZ(distance, halfMap);
        }
    }
        break;
    case ePlaneZ:
    {
        if (is2D)
        {
            m_isoWidget->updateIESXY(distance, halfMap);
        }
        else
        {
            m_3dplot->updateIESXY(distance, halfMap);
        }
    }
        break;
    case ePlaneX_:
    {
        if (is2D)
        {
            m_isoWidget->updateIESYZ_(distance, halfMap);
        }
        else
        {
            m_3dplot->updateIESYZ_(distance, halfMap);
        }
    }
        break;
    case ePlaneY_:
    {
        if (is2D)
        {
            m_isoWidget->updateIESXZ_(distance, halfMap);
        }
        else
        {
            m_3dplot->updateIESXZ_(distance, halfMap);
        }
    }
        break;
    case ePlaneZ_:
    {
        if (is2D)
        {
            m_isoWidget->updateIESXY_(distance, halfMap);
        }
        else
        {
            m_3dplot->updateIESXY_(distance, halfMap);
        }
    }
        break;
    default:
        break;
    }
    return;
}
/** 响应单位选项 0切换并更新相关设置。 */
void ISOLuxDialog::on_rbUnit0_toggled()
{
    bool isToggled = ui->rbUnit0->isChecked();
    if (isToggled)
    {

    }
}
/** 响应单位选项 1切换并更新相关设置。 */
void ISOLuxDialog::on_rbUnit1_toggled()
{
    bool isToggled = ui->rbUnit1->isChecked();
    double distance = ui->spinDistance->value();

    double halfmap = ui->spinHalfMapWidth->value();
    if (isToggled)
    {
        int feet_distance = floor(distance * m_m2feet);
        int feet_halfmap = ceil(halfmap * m_m2feet);

        ui->spinDistance->blockSignals(true);
        ui->spinHalfMapWidth->blockSignals(true);

        ui->spinDistance->setValue(feet_distance);
        ui->spinHalfMapWidth->setValue(feet_halfmap);

        ui->spinDistance->blockSignals(false);
        ui->spinHalfMapWidth->blockSignals(false);

        updateIES();

        ui->lbDistance->setText("ft");
        ui->lbHalfmap->setText("ft");
    }
    else
    {
        int feet_distance = ceil(distance / m_m2feet);
        int feet_halfmap = floor(halfmap / m_m2feet);

        ui->spinDistance->blockSignals(true);
        ui->spinHalfMapWidth->blockSignals(true);

        ui->spinDistance->setValue(feet_distance);
        ui->spinHalfMapWidth->setValue(feet_halfmap);

        ui->spinDistance->blockSignals(false);
        ui->spinHalfMapWidth->blockSignals(false);

        updateIES();

        ui->lbDistance->setText("m");
        ui->lbHalfmap->setText("m");
    }
}
/** 响应二维显示模式切换并更新相关设置。 */
void ISOLuxDialog::on_rb2D_toggled()
{ 
    ui->isoLuxwidget->setCurrentWidget(ui->iso2d);
}
/** 响应三维显示模式切换并更新相关设置。 */
void ISOLuxDialog::on_rb3D_toggled()
{
    ui->isoLuxwidget->setCurrentWidget(ui->iso3d);
    updateIES();
    m_3dplot->setViewToIsometric45();
}
/** 析构等照度图对话框，结束其生命周期及相关资源管理。 */
ISOLuxDialog::~ISOLuxDialog()
{
    if (m_isoWidget)delete m_isoWidget;
    if (m_3dplot)delete m_3dplot;
    delete ui;
}

/** 重新加载 IES 数据并刷新当前光度图。 */
void ISOLuxDialog::updateIES()
{
    on_cmbPlane_currentIndexChanged(ui->cmbPlane->currentIndex());
}

/** 更新 XY 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESXY(double distance, double halfmap)
{
    if (m_iesLoader->light.candela.size() < 1)
        return;
    clearPoints();

    m_scalarBarActor->SetNumberOfLabels(m_iesLoader->m_levelSize);   // 设置标签数量
    m_intensities->SetName("Intensity");
    // 计算最大光强值用于归一化
    double maxIntensity = m_iesLoader->light.max_candela;
    m_iesLoader->maxIlluminance = 0;
    m_iesLoader->minIlluminance = 1e9;
    m_iesLoader->calculationWidth = halfmap * 2;
    m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
    double halfWidth = m_iesLoader->calculationWidth / 2.0;
    int gridSize = m_iesLoader->calculationWidth / m_iesLoader->gridSpacing;

    vtkSmartPointer<vtkCellArray> cells = vtkSmartPointer<vtkCellArray>::New();
    m_iesLoader->fixtureX = 0;
    m_iesLoader->fixtureY = 0;
    m_iesLoader->fixtureZ = distance;

    double radio = m_iesLoader->calculationWidth / m_size;
    zmax = -INFINITY;
    zmin = INFINITY;
    for (int i = 0; i < gridSize; ++i) {
        std::vector<double> oneLine;
        double x = -halfWidth + i * m_iesLoader->gridSpacing;
        for (int j = 0; j < gridSize; ++j) {
            double y = -halfWidth + j * m_iesLoader->gridSpacing;
            float intensity = m_iesLoader->calculateIlluminanceAtPoint(x, y, 0);
            if (intensity > zmax)zmax = intensity;
            if (intensity < zmin)zmin = intensity;
            //m_intensities->InsertNextValue(intensity);
        }
    }
    std::vector<IlluminancePoint> temp_points;
    double z_radio = zmax / m_size;
    if (z_radio == 0)z_radio = 1;
    for (int i = 0; i < gridSize; ++i) {
        std::vector<double> oneLine;
        double x = -halfWidth + i * m_iesLoader->gridSpacing;
        double x_scale = x / radio;
        for (int j = 0; j < gridSize; ++j) {
            double y = -halfWidth + j * m_iesLoader->gridSpacing;
            double y_scale = y / radio;
            float intensity = m_iesLoader->calculateIlluminanceAtPoint(x, y, 0);
            temp_points.push_back(IlluminancePoint(x_scale, y_scale, intensity / z_radio, intensity));
            //m_points->InsertNextPoint(x_scale, y_scale, intensity / z_radio);
        }
    }
    if (m_iesLoader->light.m_IESType <= 4)
    {
        for (auto& p : temp_points)
        {
            p.y = -p.y;
        }
    }
    for (auto in : temp_points)
    {
        m_points->InsertNextPoint(in.x, in.y, in.z);
        m_intensities->InsertNextValue(in.illuminance);
    }
    // 添加水平线
    for (int i = 0; i < gridSize; ++i) {
        for (int j = 0; j < gridSize - 1; ++j) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = i * gridSize + (j + 1);

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 添加垂直线
    for (int j = 0; j < gridSize; ++j) {
        for (int i = 0; i < gridSize - 1; ++i) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = (i + 1) * gridSize + j;

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 创建多边形数据
    m_polyData->SetPoints(m_points);
    //m_polyData->SetPolys(cells);
    m_polyData->GetPointData()->SetScalars(m_intensities);
    m_polyData->SetLines(lines);

    // 使用顶点滤波器显示点
    //m_glyphFilter->SetInputData(m_polyData);
    //m_glyphFilter->Update();

    if (cubeAxesActor && m_polyData)
    {
        m_polyData->GetBounds(bounds);
        cubeAxesActor->SetBounds(bounds);
        cubeAxesActor->SetZAxisRange(zmin, zmax);
        cubeAxesActor->SetXAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetYAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetGridLineLocation(vtkCubeAxesActor::VTK_GRID_LINES_FURTHEST);
        vtkCamera* camera = m_renderer->GetActiveCamera();
        m_lut->SetRange(zmin, zmax);
        m_scalarBarActor->SetLookupTable(m_lut);
        cubeAxesActor->SetCamera(camera);
    }
    ///////////////////////////
    surfaceMapper->SetScalarRange(zmin, zmax);
    surfaceMapper->SetLookupTable(m_lut);
    surfaceMapper->Update();

    updateCubeAxesBounds();
    contourFilter->GenerateValues(m_iesLoader->m_levelSize, zmin, zmax);
    //contourFilter->SetValue(0, 0.5); // 设置等高值
    contourFilter->Update();

    this->renderWindow()->Render();
}
/** 更新 YZ 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESYZ(double distance, double halfmap)
{
    if (m_iesLoader->light.candela.size() < 1)
        return;

    clearPoints();

    m_scalarBarActor->SetNumberOfLabels(m_iesLoader->m_levelSize);   // 设置标签数量

    m_intensities->SetName("Intensity");
    // 计算最大光强值用于归一化
    double maxIntensity = m_iesLoader->light.max_candela;
    m_iesLoader->maxIlluminance = 0;
    m_iesLoader->minIlluminance = 1e9;
    m_iesLoader->calculationWidth = halfmap * 2;
    m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
    double halfWidth = m_iesLoader->calculationWidth / 2.0;
    int gridSize = m_iesLoader->calculationWidth / m_iesLoader->gridSpacing;

    vtkSmartPointer<vtkCellArray> cells = vtkSmartPointer<vtkCellArray>::New();

    m_iesLoader->fixtureX = distance;
    m_iesLoader->fixtureY = 0;
    m_iesLoader->fixtureZ = 0;
    double radio = m_iesLoader->calculationWidth/ m_size;
    zmax = -INFINITY;
    zmin = INFINITY;
    for (int i = 0; i < gridSize; ++i) {
        std::vector<double> oneLine;
        double y = -halfWidth + i * m_iesLoader->gridSpacing;
        for (int j = 0; j < gridSize; ++j) {
            double z = -halfWidth + j * m_iesLoader->gridSpacing;
            float intensity = m_iesLoader->calculateIlluminanceAtPoint(0, y, z);
            if (intensity > zmax)zmax = intensity;
            if (intensity < zmin)zmin = intensity;
            //m_intensities->InsertNextValue(intensity);
        }
    }
    std::vector<IlluminancePoint> temp_points;
    double z_radio = zmax / m_size;
    if (z_radio == 0)z_radio = 1;
    for (int i = 0; i < gridSize; ++i) {
        std::vector<double> oneLine;
        double y = -halfWidth + i * m_iesLoader->gridSpacing;
        double y_scale = y / radio;
        for (int j = 0; j < gridSize; ++j) {
            double z = -halfWidth + j * m_iesLoader->gridSpacing;
            double z_scale = z / radio;
            float intensity = m_iesLoader->calculateIlluminanceAtPoint(0, y, z);
            temp_points.push_back(IlluminancePoint(y_scale, z_scale, intensity / z_radio, intensity));
            //m_points->InsertNextPoint(y_scale, z_scale,intensity / z_radio);
        }
    }
    if (m_iesLoader->light.m_IESType <= 4)
    {
        for (auto& p : temp_points)
        {
            p.y = -p.y;
        }
    }
    for (auto in : temp_points)
    {
        m_points->InsertNextPoint(in.x, in.y, in.z);
        m_intensities->InsertNextValue(in.illuminance);
    }

    // 添加水平线
    for (int i = 0; i < gridSize; ++i) {
        for (int j = 0; j < gridSize - 1; ++j) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = i * gridSize + (j + 1);

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 添加垂直线
    for (int j = 0; j < gridSize; ++j) {
        for (int i = 0; i < gridSize - 1; ++i) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = (i + 1) * gridSize + j;

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 创建多边形数据
    m_polyData->SetPoints(m_points);
    //m_polyData->SetPolys(cells);
    m_polyData->GetPointData()->SetScalars(m_intensities);
    m_polyData->SetLines(lines);
    // 使用顶点滤波器显示点
    //m_glyphFilter->SetInputData(m_polyData);
    //m_glyphFilter->Update();

    // 更新立方体坐标轴边界
    updateCubeAxesBounds();
    if (cubeAxesActor && m_polyData)
    {
        m_polyData->GetBounds(bounds);
        cubeAxesActor->SetBounds(bounds);
        cubeAxesActor->SetXAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetYAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetZAxisRange(zmin, zmax);
        //m_lut->SetRange(zmin, zmax);
        m_lut->SetRange(zmin, zmax);
        m_lut->SetTableRange(zmin, zmax);
        m_lut->Build();
        m_scalarBarActor->SetLookupTable(m_lut);

        vtkCamera* camera = m_renderer->GetActiveCamera();
        cubeAxesActor->SetCamera(camera);
    }

    surfaceMapper->SetScalarRange(zmin, zmax);
    surfaceMapper->SetLookupTable(m_lut);
    surfaceMapper->Update();

    contourFilter->GenerateValues(m_iesLoader->m_levelSize, zmin, zmax);
    contourFilter->Update();
    this->renderWindow()->Render();
}

/** 更新 XY 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESXY_(double distance, double halfmap)
{
    if (m_iesLoader->light.candela.size() < 1)
        return;
    clearPoints();

    m_scalarBarActor->SetNumberOfLabels(m_iesLoader->m_levelSize);   // 设置标签数量
    m_intensities->SetName("Intensity");
    // 计算最大光强值用于归一化
    double maxIntensity = m_iesLoader->light.max_candela;
    m_iesLoader->maxIlluminance = 0;
    m_iesLoader->minIlluminance = 1e9;
    m_iesLoader->calculationWidth = halfmap * 2;
    m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
    double halfWidth = m_iesLoader->calculationWidth / 2.0;
    int gridSize = m_iesLoader->calculationWidth / m_iesLoader->gridSpacing;

    vtkSmartPointer<vtkCellArray> cells = vtkSmartPointer<vtkCellArray>::New();
    m_iesLoader->fixtureX = 0;
    m_iesLoader->fixtureY = 0;
    m_iesLoader->fixtureZ = distance;

    double radio = m_iesLoader->calculationWidth / m_size;
    zmax = -INFINITY;
    zmin = INFINITY;
    for (int i = 0; i < gridSize; ++i) {
        std::vector<double> oneLine;
        double x = -halfWidth + i * m_iesLoader->gridSpacing;
        for (int j = 0; j < gridSize; ++j) {
            double y = -halfWidth + j * m_iesLoader->gridSpacing;
            float intensity = m_iesLoader->calculateIlluminanceAtPoint_(x, y, 0);
            if (intensity > zmax)zmax = intensity;
            if (intensity < zmin)zmin = intensity;
            //m_intensities->InsertNextValue(intensity);
        }
    }
    std::vector<IlluminancePoint> temp_points;
    double z_radio = zmax / m_size;
    if (z_radio == 0)z_radio = 1;
    for (int i = 0; i < gridSize; ++i) {
        std::vector<double> oneLine;
        double x = -halfWidth + i * m_iesLoader->gridSpacing;
        double x_scale = x / radio;
        for (int j = 0; j < gridSize; ++j) {
            double y = -halfWidth + j * m_iesLoader->gridSpacing;
            double y_scale = y / radio;
            float intensity = m_iesLoader->calculateIlluminanceAtPoint_(x, y, 0);
            temp_points.push_back(IlluminancePoint(x_scale, y_scale, intensity / z_radio, intensity));
            //m_points->InsertNextPoint(x_scale, y_scale, intensity / z_radio);
        }
    }
    if (m_iesLoader->light.m_IESType > 4)
    {
        for (auto& p : temp_points)
        {
            p.y = -p.y;
        }
    }
    for (auto in : temp_points)
    {
        m_points->InsertNextPoint(in.x, in.y, in.z);
        m_intensities->InsertNextValue(in.illuminance);
    }
    // 添加水平线
    for (int i = 0; i < gridSize; ++i) {
        for (int j = 0; j < gridSize - 1; ++j) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = i * gridSize + (j + 1);

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 添加垂直线
    for (int j = 0; j < gridSize; ++j) {
        for (int i = 0; i < gridSize - 1; ++i) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = (i + 1) * gridSize + j;

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 创建多边形数据
    m_polyData->SetPoints(m_points);
    //m_polyData->SetPolys(cells);
    m_polyData->GetPointData()->SetScalars(m_intensities);
    m_polyData->SetLines(lines);

    // 使用顶点滤波器显示点
    //m_glyphFilter->SetInputData(m_polyData);
    //m_glyphFilter->Update();

    if (cubeAxesActor && m_polyData)
    {
        m_polyData->GetBounds(bounds);
        cubeAxesActor->SetBounds(bounds);
        cubeAxesActor->SetZAxisRange(zmin, zmax);
        cubeAxesActor->SetXAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetYAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetGridLineLocation(vtkCubeAxesActor::VTK_GRID_LINES_FURTHEST);
        vtkCamera* camera = m_renderer->GetActiveCamera();
        m_lut->SetRange(zmin, zmax);
        m_scalarBarActor->SetLookupTable(m_lut);
        cubeAxesActor->SetCamera(camera);
    }
    ///////////////////////////
    surfaceMapper->SetScalarRange(zmin, zmax);
    surfaceMapper->SetLookupTable(m_lut);
    surfaceMapper->Update();

    updateCubeAxesBounds();
    contourFilter->GenerateValues(m_iesLoader->m_levelSize, zmin, zmax);
    contourFilter->Update();

    this->renderWindow()->Render();
}
/** 更新 YZ 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESYZ_(double distance, double halfmap)
{
    if (m_iesLoader->light.candela.size() < 1)
        return;

    clearPoints();

    m_scalarBarActor->SetNumberOfLabels(m_iesLoader->m_levelSize);   // 设置标签数量

    m_intensities->SetName("Intensity");
    // 计算最大光强值用于归一化
    double maxIntensity = m_iesLoader->light.max_candela;
    m_iesLoader->maxIlluminance = 0;
    m_iesLoader->minIlluminance = 1e9;
    m_iesLoader->calculationWidth = halfmap * 2;
    m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
    double halfWidth = m_iesLoader->calculationWidth / 2.0;
    int gridSize = m_iesLoader->calculationWidth / m_iesLoader->gridSpacing;

    vtkSmartPointer<vtkCellArray> cells = vtkSmartPointer<vtkCellArray>::New();

    m_iesLoader->fixtureX = distance;
    m_iesLoader->fixtureY = 0;
    m_iesLoader->fixtureZ = 0;
    double radio = m_iesLoader->calculationWidth / m_size;
    zmax = -INFINITY;
    zmin = INFINITY;
    for (int i = 0; i < gridSize; ++i) {
        std::vector<double> oneLine;
        double y = -halfWidth + i * m_iesLoader->gridSpacing;
        for (int j = 0; j < gridSize; ++j) {
            double z = -halfWidth + j * m_iesLoader->gridSpacing;
            float intensity = m_iesLoader->calculateIlluminanceAtPoint_(0, y, z);
            if (intensity > zmax)zmax = intensity;
            if (intensity < zmin)zmin = intensity;
            //m_intensities->InsertNextValue(intensity);
        }
    }
    std::vector<IlluminancePoint> temp_points;
    double z_radio = zmax / m_size;
    if (z_radio == 0)z_radio = 1;
    for (int i = 0; i < gridSize; ++i) {
        std::vector<double> oneLine;
        double y = -halfWidth + i * m_iesLoader->gridSpacing;
        double y_scale = y / radio;
        for (int j = 0; j < gridSize; ++j) {
            double z = -halfWidth + j * m_iesLoader->gridSpacing;
            double z_scale = z / radio;
            float intensity = m_iesLoader->calculateIlluminanceAtPoint_(0, y, z);
            temp_points.push_back(IlluminancePoint(y_scale, z_scale, intensity / z_radio, intensity));
            //m_points->InsertNextPoint(y_scale, z_scale, intensity / z_radio);
        }
    }
    if (m_iesLoader->light.m_IESType > 4)
    {
        for (auto& p : temp_points)
        {
            p.y = -p.y;
        }
    }
    for (auto in : temp_points)
    {
        m_points->InsertNextPoint(in.x, in.y, in.z);
        m_intensities->InsertNextValue(in.illuminance);
    }

    // 添加水平线
    for (int i = 0; i < gridSize; ++i) {
        for (int j = 0; j < gridSize - 1; ++j) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = i * gridSize + (j + 1);

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 添加垂直线
    for (int j = 0; j < gridSize; ++j) {
        for (int i = 0; i < gridSize - 1; ++i) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = (i + 1) * gridSize + j;

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 创建多边形数据
    m_polyData->SetPoints(m_points);
    //m_polyData->SetPolys(cells);
    m_polyData->GetPointData()->SetScalars(m_intensities);
    m_polyData->SetLines(lines);
    // 使用顶点滤波器显示点
    //m_glyphFilter->SetInputData(m_polyData);
    //m_glyphFilter->Update();

    // 更新立方体坐标轴边界
    updateCubeAxesBounds();
    if (cubeAxesActor && m_polyData)
    {
        m_polyData->GetBounds(bounds);
        cubeAxesActor->SetBounds(bounds);
        cubeAxesActor->SetXAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetYAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetZAxisRange(zmin, zmax);
        //m_lut->SetRange(zmin, zmax);
        m_lut->SetRange(zmin, zmax);
        m_lut->SetTableRange(zmin, zmax);
        m_lut->Build();
        m_scalarBarActor->SetLookupTable(m_lut);

        vtkCamera* camera = m_renderer->GetActiveCamera();
        cubeAxesActor->SetCamera(camera);
    }

    surfaceMapper->SetScalarRange(zmin, zmax);
    surfaceMapper->SetLookupTable(m_lut);
    surfaceMapper->Update();

    contourFilter->GenerateValues(m_iesLoader->m_levelSize, zmin, zmax);
    contourFilter->Update();
    this->renderWindow()->Render();
}
/** 更新 XZ 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESXZ_(double distance, double halfmap)
{
    if (m_iesLoader->light.candela.size() < 1)
        return;
    clearPoints();

    m_scalarBarActor->SetNumberOfLabels(m_iesLoader->m_levelSize);   // 设置标签数量
    m_intensities->SetName("Intensity");
    // 计算最大光强值用于归一化
    double maxIntensity = m_iesLoader->light.max_candela;
    m_iesLoader->maxIlluminance = 0;
    m_iesLoader->minIlluminance = 1e9;
    m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
    m_iesLoader->calculationWidth = halfmap * 2;
    double halfWidth = m_iesLoader->calculationWidth / 2.0;
    int gridSize = m_iesLoader->calculationWidth / m_iesLoader->gridSpacing;

    vtkSmartPointer<vtkCellArray> cells = vtkSmartPointer<vtkCellArray>::New();
    m_iesLoader->fixtureX = 0;
    m_iesLoader->fixtureY = distance;
    m_iesLoader->fixtureZ = 0;

    double radio = m_iesLoader->calculationWidth / m_size;
    zmax = -INFINITY;
    zmin = INFINITY;
    std::vector<IlluminancePoint> temp;

    for (int i = 0; i < gridSize; ++i) {
        const double x = -halfWidth + i * m_iesLoader->gridSpacing;
        for (int j = 0; j < gridSize; ++j) {
            const double z = -halfWidth + j * m_iesLoader->gridSpacing;
            const float intensity = m_iesLoader->calculateIlluminanceAtPoint_(x, 0,z);
            if (intensity > zmax)zmax = intensity;
            if (intensity < zmin)zmin = intensity;
            //m_intensities->InsertNextValue(intensity);
        }
    }
    std::vector<IlluminancePoint> temp_points;
    double z_radio = zmax / m_size;
    if (z_radio == 0)z_radio = 1;
    for (int i = 0; i < gridSize; ++i) {
        const double x = -halfWidth + i * m_iesLoader->gridSpacing;
        const double x_scale = x / radio;
        //#pragma omp for
        for (int j = 0; j < gridSize; ++j) {
            const double z = -halfWidth + j * m_iesLoader->gridSpacing;
            const double z_scale = z / radio;
            const float intensity = m_iesLoader->calculateIlluminanceAtPoint_(x, 0, z);
            temp_points.push_back(IlluminancePoint(x_scale, z_scale, intensity / z_radio, intensity));
            //m_points->InsertNextPoint(x_scale, z_scale, intensity / z_radio);
        }
    }
    if (m_iesLoader->light.m_IESType > 4)
    {
        for (auto& p : temp_points)
        {
            p.y = -p.y;
        }
    }
    for (auto in : temp_points)
    {
        m_points->InsertNextPoint(in.x, in.y, in.z);
        m_intensities->InsertNextValue(in.illuminance);
    }

    //std::reverse(m_points.begin(), m_points.end());
    // 添加水平线
    for (int i = 0; i < gridSize; ++i) {
        for (int j = 0; j < gridSize - 1; ++j) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = i * gridSize + (j + 1);

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 添加垂直线
    for (int j = 0; j < gridSize; ++j) {
        for (int i = 0; i < gridSize - 1; ++i) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = (i + 1) * gridSize + j;

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }
    // 创建多边形数据
    m_polyData->SetPoints(m_points);
    //m_polyData->SetPolys(cells);
    m_polyData->GetPointData()->SetScalars(m_intensities);
    m_polyData->SetLines(lines);

    if (cubeAxesActor && m_polyData)
    {
        m_polyData->GetBounds(bounds);
        cubeAxesActor->SetBounds(bounds);
        cubeAxesActor->SetZAxisRange(zmin, zmax);
        cubeAxesActor->SetXAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetYAxisRange(-halfmap, halfmap);
        m_lut->SetRange(zmin, zmax);
        m_lut->SetTableRange(zmin, zmax);
        m_lut->Build();
        m_scalarBarActor->SetLookupTable(m_lut);
        vtkCamera* camera = m_renderer->GetActiveCamera();
        cubeAxesActor->SetCamera(camera);
    }

    surfaceMapper->SetScalarRange(zmin, zmax);
    surfaceMapper->SetLookupTable(m_lut);
    surfaceMapper->Update();

    updateCubeAxesBounds();
    contourFilter->GenerateValues(m_iesLoader->m_levelSize, zmin, zmax);
    contourFilter->Update();

    this->renderWindow()->Render();
}
// 创建颜色查找表
/** 按光强数值生成连续的颜色映射表。 */
vtkSmartPointer<vtkLookupTable> ISOLuxPlot::createColorLookupTable() 
{
    m_lut = vtkSmartPointer<vtkLookupTable>::New();
    //m_lut->SetHueRange(0.0, 0.7); // 从红色到蓝色
    //m_lut->SetSaturationRange(1.0, 1.0);
    //m_lut->SetValueRange(1.0, 1.0);
    //m_lut->SetAlphaRange(1.0, 1.0);
    for (int i = 0; i < 256; i++) {
        double t = i / 255.0;
        double r, g, b;

        if (t < 0.25) {
            // 蓝色到青色
            double local_t = t / 0.25;
            r = 0.0;
            g = 0.5 * local_t;
            b = 1.0 - 0.5 * local_t;
        }
        else if (t < 0.5) {
            // 青色到绿色
            double local_t = (t - 0.25) / 0.25;
            r = 0.0;
            g = 0.5 + 0.5 * local_t;
            b = 0.5 - 0.5 * local_t;
        }
        else if (t < 0.75) {
            // 绿色到黄色
            double local_t = (t - 0.5) / 0.25;
            r = 1.0 * local_t;
            g = 1.0;
            b = 0.0;
        }
        else {
            // 黄色到橙色
            double local_t = (t - 0.75) / 0.25;
            r = 1.0;
            g = 1.0 - 0.5 * local_t;
            b = 0.0;
        }

        m_lut->SetTableValue(i, r, g, b, 1.0);
    }
    m_lut->SetNumberOfTableValues(256);
    m_lut->Build();
    return m_lut;
}
/** 销毁当前绘图项并清除关联的数据。 */
void ISOLuxPlot::clearPoints()
{
    m_polyData->Reset();
    lines->Reset();
    m_points->Reset();
    m_intensities->Reset();
}
// 创建标量条
/** 绘制与当前颜色范围对应的色标与刻度。 */
vtkSmartPointer<vtkScalarBarActor> ISOLuxPlot::createScalarBar(vtkLookupTable* lut) {
    m_scalarBarActor = vtkSmartPointer<vtkScalarBarActor>::New();
    m_scalarBarActor->SetLookupTable(lut);
    m_scalarBarActor->SetTitle("Light Intensity");
    m_scalarBarActor->SetNumberOfLabels(5);
    m_scalarBarActor->GetTitleTextProperty()->SetColor(1, 1, 1);
    m_scalarBarActor->GetLabelTextProperty()->SetColor(1, 1, 1);
    m_scalarBarActor->SetWidth(0.1);
    m_scalarBarActor->SetHeight(0.7);
    m_scalarBarActor->SetPosition(0.85, 0.15);
    return m_scalarBarActor;
}
// 创建坐标轴网格
/** 生成平面参考网格的线段。 */
vtkSmartPointer<vtkActor> ISOLuxPlot::createCoordinateGrid() 
{
    cubeAxesActor = vtkSmartPointer<vtkCubeAxesActor>::New();
    //cubeAxesActor->SetCamera(m_renderer->GetActiveCamera());
    // 设置坐标轴标题
    //cubeAxesActor->SetXTitle("X Axis (m)");
    //cubeAxesActor->SetYTitle("Y Axis (m)");
    //cubeAxesActor->SetZTitle("Z Axis (m)");

    // 设置坐标轴标签格式
    //cubeAxesActor->SetXLabelFormat("%6.1f");
    //cubeAxesActor->SetYLabelFormat("%6.1f");
    //cubeAxesActor->SetZLabelFormat("%6.1f");
    //cubeAxesActor->GetXAxesLinesProperty()->SetColor(1, 1, 1); // 白色轴线
    //cubeAxesActor->GetYAxesLinesProperty()->SetColor(1, 1, 1);
    //cubeAxesActor->GetZAxesLinesProperty()->SetColor(1, 1, 1);

    //cubeAxesActor->GetTitleTextProperty(0)->SetColor(1, 1, 1);
    //cubeAxesActor->GetTitleTextProperty(1)->SetColor(1, 1, 1);
    //cubeAxesActor->GetTitleTextProperty(2)->SetColor(1, 1, 1);

    //cubeAxesActor->GetLabelTextProperty(0)->SetColor(1, 1, 1);
    //cubeAxesActor->GetLabelTextProperty(1)->SetColor(1, 1, 1);
    //cubeAxesActor->GetLabelTextProperty(2)->SetColor(1, 1, 1);
    //cubeAxesActor->SetFlyModeToOuterEdges(); // 坐标轴始终在边界上

    //cubeAxesActor->SetScreenSize(6);
    cubeAxesActor->DrawXGridlinesOn();
    cubeAxesActor->DrawYGridlinesOn();
    cubeAxesActor->DrawZGridlinesOn();

    cubeAxesActor->XAxisMinorTickVisibilityOff();
    cubeAxesActor->YAxisMinorTickVisibilityOff();
    cubeAxesActor->ZAxisMinorTickVisibilityOn();
    //cubeAxesActor->YAxes[i]->SetMinorTicksVisible(1);

    cubeAxesActor->SetFlyModeToFurthestTriad();
    cubeAxesActor->SetGridLineLocation(vtkCubeAxesActor::VTK_GRID_LINES_FURTHEST);

    // 创建方向标记（可选，用于显示方向）
    ////axes = vtkSmartPointer<vtkAxesActor>::New();
    ////axes->SetTotalLength(1.0, 1.0, 1.0);
    ////axes->SetShaftTypeToCylinder();
    ////axes->SetCylinderRadius(0.01);
    ////interactor = vtkSmartPointer<vtkRenderWindowInteractor>::New();
    ////axesWidget = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
    ////axesWidget->SetOrientationMarker(axes);
    ////axesWidget->SetInteractor(interactor);
    ////axesWidget->SetViewport(0.0, 0.0, 0.2, 0.2);
    ////axesWidget->SetEnabled(1);
    ////axesWidget->InteractiveOn(); // 允许交互

    //m_renderer->AddActor(cubeAxesActor);
    //m_renderer->ResetCamera();
    //m_renderer->ResetCameraClippingRange();
    m_renderer->AddActor(cubeAxesActor);

    return cubeAxesActor;
}
/** 显示或隐藏场景坐标轴。 */
void ISOLuxPlot::setAxisVisibility(bool visible) {
    if (cubeAxesActor) 
    {
        if (visible) 
        {
            cubeAxesActor->XAxisVisibilityOn();
            cubeAxesActor->YAxisVisibilityOn();
            cubeAxesActor->ZAxisVisibilityOn();
        }
        else 
        {
            cubeAxesActor->XAxisVisibilityOff();
            cubeAxesActor->YAxisVisibilityOff();
            cubeAxesActor->ZAxisVisibilityOff();
        }
        this->renderWindow()->Render();
    }
}
/** 根据场景数据范围更新三维坐标轴边界。 */
void ISOLuxPlot::updateCubeAxesBounds() {

    if (m_iesLoader->m_bUseGrid)
    {
        cubeAxesActor->DrawXGridlinesOn();
        cubeAxesActor->DrawYGridlinesOn();
        cubeAxesActor->DrawZGridlinesOn();
    }
    else
    {
        cubeAxesActor->DrawXGridlinesOff();
        cubeAxesActor->DrawYGridlinesOff();
        cubeAxesActor->DrawZGridlinesOff();
    }
}


/** 将三维视图恢复为预设等轴测观察方向。 */
void ISOLuxPlot::setViewToIsometric45() {
    // 45°等轴测视图
    vtkCamera* camera = m_renderer->GetActiveCamera();

    // 计算45°等轴测位置
    double distance = 100; // 相机距离
    double angle = 45.0 * vtkMath::Pi() / 180.0; // 45度转换为弧度

    // 45°等轴测位置 (1,1,1)方向
    double x = distance * sin(angle) * cos(angle);
    double y = distance * sin(angle) * sin(angle);
    double z = distance * cos(angle);

    camera->SetPosition(x, y, z);
    camera->SetFocalPoint(0, 0, 10);
    camera->SetViewUp(0, 0, 1);  // Z轴向上

    // 调整CubeAxesActor
    if (cubeAxesActor) {
        cubeAxesActor->SetCamera(camera);
    }

    //currentViewMode = ISOMETRIC_VIEW;
    this->renderWindow()->Render();
}

/** 显示或隐藏场景参考网格。 */
void ISOLuxPlot::setGridVisibility(bool visible) 
{
    if (cubeAxesActor) 
    {
        if (visible) {
            cubeAxesActor->DrawXGridlinesOn();
            cubeAxesActor->DrawYGridlinesOn();
            cubeAxesActor->DrawZGridlinesOn();
        }
        else {
            cubeAxesActor->DrawXGridlinesOff();
            cubeAxesActor->DrawYGridlinesOff();
            cubeAxesActor->DrawZGridlinesOff();
        }
        this->renderWindow()->Render();
    }
}

/** 更新 XZ 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESXZ(double distance, double halfmap)
{
    if (m_iesLoader->light.candela.size() < 1)
        return;
    clearPoints();

    m_scalarBarActor->SetNumberOfLabels(m_iesLoader->m_levelSize);   // 设置标签数量
    m_intensities->SetName("Intensity");
    // 计算最大光强值用于归一化
    double maxIntensity = m_iesLoader->light.max_candela;
    m_iesLoader->maxIlluminance = 0;
    m_iesLoader->minIlluminance = 1e9;
    m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
    m_iesLoader->calculationWidth = halfmap * 2;
    double halfWidth = m_iesLoader->calculationWidth / 2.0;
    int gridSize = m_iesLoader->calculationWidth / m_iesLoader->gridSpacing;

    vtkSmartPointer<vtkCellArray> cells = vtkSmartPointer<vtkCellArray>::New();
    m_iesLoader->fixtureX = 0;
    m_iesLoader->fixtureY = distance;
    m_iesLoader->fixtureZ = 0;

    double radio = m_iesLoader->calculationWidth/ m_size;
    zmax = -INFINITY;
    zmin = INFINITY;
    //std::vector<double> temp_intensity;
    for (int i = 0; i < gridSize; ++i) {
        const double x = -halfWidth + i * m_iesLoader->gridSpacing;
        for (int j = 0; j < gridSize; ++j) {
            const double z = -halfWidth + j * m_iesLoader->gridSpacing;
            const float intensity = m_iesLoader->calculateIlluminanceAtPoint(x, 0, z);
            if (intensity > zmax)zmax = intensity;
            if (intensity < zmin)zmin = intensity;
        }
    }
    std::vector<IlluminancePoint> temp_points;
    double z_radio = zmax / m_size;
    if (z_radio == 0)z_radio = 1;
    for (int i = 0; i < gridSize; ++i) {
        const double x = -halfWidth + i * m_iesLoader->gridSpacing;
        const double x_scale = x / radio;
        //#pragma omp for
        for (int j = 0; j < gridSize; ++j) {
            const double z = -halfWidth + j * m_iesLoader->gridSpacing;
            const double z_scale = z / radio;
            const float intensity = m_iesLoader->calculateIlluminanceAtPoint(x, 0, z);
            temp_points.push_back(IlluminancePoint(x_scale, z_scale, intensity / z_radio,intensity));           
        }
    }
    if (m_iesLoader->light.m_IESType <= 4)
    {
        for (auto& p : temp_points)
        {
            p.y = -p.y;
        }
    }
    for (auto in : temp_points)
    {
        m_points->InsertNextPoint(in.x, in.y, in.z);
        m_intensities->InsertNextValue(in.illuminance);
    }

    // 添加水平线
    for (int i = 0; i < gridSize; ++i) {
        for (int j = 0; j < gridSize - 1; ++j) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = i * gridSize + (j + 1);

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }

    // 添加垂直线
    for (int j = 0; j < gridSize; ++j) {
        for (int i = 0; i < gridSize - 1; ++i) {
            vtkIdType pt1 = i * gridSize + j;
            vtkIdType pt2 = (i + 1) * gridSize + j;

            vtkSmartPointer<vtkLine> line = vtkSmartPointer<vtkLine>::New();
            line->GetPointIds()->SetId(0, pt1);
            line->GetPointIds()->SetId(1, pt2);
            lines->InsertNextCell(line);
        }
    }
    // 创建网格三角形
    //for (int i = 0; i < gridSize - 1; ++i) {
    //    for (int j = 0; j < gridSize - 1; ++j) {
    //        vtkIdType quad[4];
    //        quad[0] = i * gridSize + j;
    //        quad[1] = i * gridSize + (j + 1);
    //        quad[2] = (i + 1) * gridSize + (j + 1);
    //        quad[3] = (i + 1) * gridSize + j;

    //        // 第一个三角形
    //        vtkSmartPointer<vtkIdList> triangle1 = vtkSmartPointer<vtkIdList>::New();
    //        triangle1->InsertNextId(quad[0]);
    //        triangle1->InsertNextId(quad[1]);
    //        triangle1->InsertNextId(quad[2]);
    //        cells->InsertNextCell(triangle1);

    //        // 第二个三角形
    //        vtkSmartPointer<vtkIdList> triangle2 = vtkSmartPointer<vtkIdList>::New();
    //        triangle2->InsertNextId(quad[0]);
    //        triangle2->InsertNextId(quad[2]);
    //        triangle2->InsertNextId(quad[3]);
    //        cells->InsertNextCell(triangle2);
    //    }
    //}
    // 创建多边形数据
    m_polyData->SetPoints(m_points);
    //m_polyData->SetPolys(cells);
    m_polyData->GetPointData()->SetScalars(m_intensities);
    m_polyData->SetLines(lines);
    // 使用顶点滤波器显示点
    //m_glyphFilter->SetInputData(m_polyData);
    //m_glyphFilter->Update();

    if (cubeAxesActor && m_polyData)
    {
        m_polyData->GetBounds(bounds);
        cubeAxesActor->SetBounds(bounds);
        cubeAxesActor->SetZAxisRange(zmin, zmax);
        cubeAxesActor->SetXAxisRange(-halfmap, halfmap);
        cubeAxesActor->SetYAxisRange(-halfmap, halfmap);
        m_lut->SetRange(zmin, zmax);
        m_lut->SetTableRange(zmin, zmax);
        m_lut->Build();
        m_scalarBarActor->SetLookupTable(m_lut);
        vtkCamera* camera = m_renderer->GetActiveCamera();
        cubeAxesActor->SetCamera(camera);
    }

    surfaceMapper->SetScalarRange(zmin, zmax);
    surfaceMapper->SetLookupTable(m_lut);
    surfaceMapper->Update();

    updateCubeAxesBounds();

    contourFilter->GenerateValues(m_iesLoader->m_levelSize, zmin, zmax);
    contourFilter->Update();

    this->renderWindow()->Render();
}

