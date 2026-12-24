#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTranslator>
#include <QDoubleValidator>
#include <QLineEdit>
#include <memory>

#include "ui_mainwindow.h"
#include "tiny_ies.hpp"
#include "DataStruct.h"

class ISOLuxDialog;
class PolarDialog;
class ThreeDDialog;
class NewFileDialog;
class CChartWidget;
class IESLoader;

enum EFileState
{
    eFile_clean=0,
    eFile_dirty,
};
QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

#include "common.h"
class MainWindow : public QMainWindow
{
    Q_OBJECT
Q_SIGNALS:
    /** 发出绘图刷新请求。 */
    /** 通知外部绘图配置已修改。 */
public:
    /** 构造IES 编辑主窗口，初始化所需成员与默认状态。 */
    MainWindow(QWidget* parent = nullptr);
    /** 析构IES 编辑主窗口，结束其生命周期及相关资源管理。 */
    ~MainWindow();

    /** 预留左侧停靠窗口的创建接口。 */
    template <class T>
    void createLeftDock(const QString& label)
    {
        //ct::createDock<T>(this, label, ui->cloudview, ui->cloudtree, ui->console,
        //    Qt::LeftDockWidgetArea, ui->PropertiesDock);
    }

    template <class T>
    /** 预留右侧停靠窗口的创建接口。 */
    void createRightDock(const QString& label)
    {
        //ct::createDock<T>(this, label, ui->cloudview, ui->cloudtree, ui->console,
        //    Qt::RightDockWidgetArea);
    }

    template <class T>
    /** 预留通用对话框的创建接口。 */
    void createDialog(const QString& label)
    {
        //ct::createDialog<T>(this, label, ui->cloudview, ui->cloudtree, ui->console);
    }

    /** 将当前 IES 的角度和光强数组填充到编辑表格。 */
    void populateTableFromIESData();
    /** 为 IES 数据表格的行列标题配置角度编辑器。 */
    void setupHeaderEditing();
    /** 获取垂直角序列。 */
    std::vector<double> getVerticalAngles() const;
    /** 获取水平角序列。 */
    std::vector<double> getHorizontalAngles() const;
    /** 取得当前 IES 表格中的光强矩阵。 */
    std::vector<std::vector<double>> getIntensityData() const;

    /** 根据水平角、垂直角和光强数组重新填充表格。 */
    void setTableData(const std::vector<double>& horizontalAngles,
        const std::vector<double>& verticalAngles,
        const std::vector<std::vector<double>>& intensityData);
    /** 按照水平角新列顺序重排表格数据。 */
    void rearrangeTableDataAfterHorizontalSort(const std::vector<int>& newColumnOrder);
    /** 按水平角排序并同步调整光强矩阵列。 */
    void sortHorizontalAngles();
    /** 按垂直角排序并同步调整光强矩阵行。 */
    void sortVerticalAngles();
    /** 按照垂直角新行顺序重排表格数据。 */
    void rearrangeTableDataAfterVerticalSort(const std::vector<int>& newRowOrder);
    /** 将编辑中的 IES 数据另存为指定文件。 */
    void SaveAsFile();
    /** 将编辑中的 IES 数据保存到当前文件。 */
    void SaveFile();

    
    /** 为新建 IES 光源记录初始化头部参数。 */
    void NewHeader(tiny_ies<double>::light& light);

    /** 将当前光源参数和角度数据填充至主界面。 */
    void fillUI(/*EIESType,EIES_VType*/);
    /** 根据编辑界面内容更新 IES 光源结构体。 */
    void fillLight(tiny_ies<double>::light& light);
public Q_SLOTS:
    /** 响应菜单操作：显示等照度图。 */
    void on_actionIsoLuxCurves_triggered();
    /** 响应菜单操作：显示光度曲线。 */
    void on_actionPolarCurves_triggered();
    /** 响应菜单操作：显示三维 IES 光度图。 */
    void on_action3DCurves_triggered();
    /** 响应菜单操作：新建 IES 光源。 */
    void on_actionNew_triggered();
    /** 响应菜单操作：打开 IES 文件。 */
    void on_actionOpen_triggered();
    /** 响应菜单操作：保存当前文件。 */
    void on_actionSave_triggered();
    /** 响应菜单操作：切换浅色主题。 */
    void on_actionLight_triggered();
    /** 响应菜单操作：切换深色主题。 */
    void on_actionDark_triggered();
    /** 响应菜单操作：另存为文件。 */
    void on_actionSave_As_triggered();
    /** 响应菜单操作：退出主窗口。 */
    void on_actionExit_triggered();
    /** 响应菜单操作：加载形变图。 */
    void on_actiondeformation_triggered();

    /** 响应菜单操作：加载三阶像差图。 */
    void on_actionthirdaberr_triggered();

    /** 在表格中增加一行角度与光强数据。 */
    void addRow();
    /** 删除当前选中的数据行。 */
    void deleteRow();
    /** 在表格中增加一列角度与光强数据。 */
    void addColumn();
    /** 删除当前选中的数据列。 */
    void deleteColumn();
    /** 响应表格数值编辑并更新对应 IES 数据。 */
    void slotDoubleValueChanged();
    /** 处理水平角表头编辑。 */
    void slot_heditor();
    /** 处理垂直角表头编辑。 */
    void slot_veditor();
    /** 启用或禁用角度数据的自动排序。 */
    void enableAutoSort(bool enable);
    /** 根据自动排序配置对角度表格进行排序。 */
    void sortTable(bool);
    /** 创建并显示绘图区的右键操作菜单。 */
    void showContextMenu(const QPoint& pos);

    /** 创建C/0 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeC_0(QString, EIES_VType);
    /** 创建C/0/90 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeC_0_90(QString, EIES_VType);
    /** 创建C/0/180 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeC_0_180(QString, EIES_VType);
    /** 创建C/90/270 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeC_90_270(QString, EIES_VType);
    /** 创建C/0/360 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeC_0_360(QString, EIES_VType);
    /** 创建B/m90/p90 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeB_m90_p90(QString, EIES_VType);
    /** 创建B/0/90 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeB_0_90(QString, EIES_VType);
    /** 创建A/m90/p90 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeA_m90_p90(QString, EIES_VType);
    /** 创建A/0/90 型角度配置的 IES 光源并初始化表格。 */
    void slotCreateTypeA_0_90(QString, EIES_VType);
    /** 根据垂直角类型更新输入校验条件。 */
    void updateVValidator();
    /** 根据水平角类型更新输入校验条件。 */
    void updateHValidator();
    /** 选择数据文件并创建点列图分析窗口。 */
    void showSpot();
    /** 选择数据文件并创建痕迹图分析窗口。 */
    void showTrace();
    /** 选择数据文件并创建像差分析窗口。 */
    void showAberration();
    /** 选择 MTF 数据文件并创建调制传递函数分析窗口。 */
    void showMTF();
    /** 选择数据文件并创建视场图分析窗口。 */
    void showFov();
    /** 选择数据文件并创建畸变图分析窗口。 */
    void showDistort();

    /** 响应米制单位切换并更新长度相关界面。 */
    void onrbMetersToggled(bool);
    /** 响应英尺单位切换并更新长度相关界面。 */
    void onrbFeetToggled(bool);

protected:
    /** 在主窗口移动时同步相关窗口的位置。 */
    void moveEvent(QMoveEvent* event);
    /** 过滤对象事件并处理该控件的交互逻辑。 */
    bool eventFilter(QObject* obj, QEvent* event) override;
private:
    /** 读取痕迹图数据，并转换为 chartWidget 使用的通用曲线数据。 */
    bool loadFootprintFromFile(
        const QString& filename,
        std::shared_ptr<odesSolverDataStruct::chart>& out);

    /** 读取像差图数据，并转换为 chartWidget 使用的通用曲线数据。 */
    bool loadAberrationFromFile(
        const QString& filename,
        std::shared_ptr<odesSolverDataStruct::chart>& out);

    /** 读取视场图数据，并转换为 chartWidget 使用的视场数据。 */
    bool loadFieldFromFile(
        const QString& filename,
        std::shared_ptr<odesSolverDataStruct::fieldMapChart>& out);

    /** 读取畸变图数据，并转换为 chartWidget 使用的通用曲线数据。 */
    bool loadDistortionFromFile(
        const QString& filename,
        std::shared_ptr<odesSolverDataStruct::chart>& out);

    /** 读取点列图数据，并转换为 chartWidget 使用的点列数据。 */
    bool loadSpotFromFile(
        const QString& filename,
        std::shared_ptr<odesSolverDataStruct::dotChart>& out);

    /** 读取 MTF 数据，并转换为 chartWidget 使用的通用曲线数据。 */
    bool loadMTFFromFile(
        const QString& filename,
        std::shared_ptr<odesSolverDataStruct::chart>& out);

    /** 读取三阶像差数据，并转换为 chartWidget 使用的三阶像差数据。 */
    bool loadThirdAberrationFromFile(
        const QString& filename,
        std::shared_ptr<odesSolverDataStruct::aberrThirdChart>& out);

    /** 读取形变数据，并转换为 chartWidget 使用的通用曲线数据。 */
    bool loadDeformationFromFile(
        const QString& filename,
        std::shared_ptr<odesSolverDataStruct::chart>& out);
    Ui::MainWindow* ui;
    CChartWidget* m_chartFactory;
    std::shared_ptr<IESLoader> m_iesLoader;
    QTranslator* translator;
	 
    QVector<QString> rowClipboard;
    QVector<QString> columnClipboard;
    QString horizontalHeaderClipboard;
    QString verticalHeaderClipboard;

    ISOLuxDialog* m_isoDialog;
    PolarDialog* m_polarDialog;
    ThreeDDialog* m_3dDialog;
    NewFileDialog* m_newFileDialog;


    QLineEdit* m_heditor;
    QLineEdit* m_veditor;
    int logicalIndex;


    QAction* autoSortAction;
    QAction* sortAction;
    bool autoSortEnabled;
    QString m_editor_old_value;
    bool m_editor_focusOut;

    EFileState m_fileState;
    QString m_filepath;
    QString m_filename;
    QDoubleValidator* hvalidator;
    QDoubleValidator* vvalidator;
};
#endif // MAINWINDOW_H
