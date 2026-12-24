#ifndef POLARDIALOG_H
#define POLARDIALOG_H

#include "testiesExport.h"
#include <QDialog>
#include <memory>

class IESPolarWidget;
class IESLoader;
class IESCartesianWidget;

enum ECurveWidget
{
    ePolar = 0,
    eCartesian
};
namespace Ui {
class PolarDialog;
}

class TESTIES_API PolarDialog : public QDialog
{
    Q_OBJECT

public:
    /** 构造光度曲线对话框，初始化所需成员与默认状态。 */
    explicit PolarDialog(std::shared_ptr<IESLoader> iesLoader, QWidget *parent = nullptr);
    /** 析构光度曲线对话框，结束其生命周期及相关资源管理。 */
    ~PolarDialog();
    /** 刷新 IES 极坐标光度曲线。 */
    void updatePolarIES();
    /** 刷新 IES 直角坐标光度曲线。 */
    void updateCartesianIES();
    /** 重新加载 IES 数据并刷新当前光度图。 */
    void updateIES();

public Q_SLOTS:
    /** 响应蓝色曲线填充状态变化并更新绘图。 */
    void on_chkFillBlue_stateChanged(int value);
    /** 响应红色曲线填充状态变化并更新绘图。 */
    void on_chkFillRed_stateChanged(int);
    /** 响应红色曲线可见性变化并更新绘图。 */
    void on_chkViewRed_stateChanged(int);

    /** 响应绿色曲线填充状态变化并更新绘图。 */
    void on_chkFillGreen_stateChanged(int);
    /** 响应黄色曲线填充状态变化并更新绘图。 */
    void on_chkFillYellow_stateChanged(int);
    /** 响应黄色曲线可见性变化并更新绘图。 */
    void on_chkViewYellow_stateChanged(int);

    /** 响应滑块变化，调整光度曲线相关显示参数。 */
    void on_horizontalSlider_valueChanged(int);
    /** 响应滑块变化，调整光度曲线相关显示参数。 */
    void on_horizontalSlider_2_valueChanged(int);

    /** 响应绘图类型选择变化并刷新显示。 */
    void on_cmbWidget_currentIndexChanged(int);

private:
    Ui::PolarDialog*ui;
    std::shared_ptr<IESLoader> m_iesLoader;
    IESCartesianWidget* m_cartesianWidget;
    IESPolarWidget* m_polarWidget;
};

#endif // ISOLUXDIALOG_H
