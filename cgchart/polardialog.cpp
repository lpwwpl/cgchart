#include "polardialog.h"
#include <utility>
#include "ui_polardialog.h"
#include "IESPolarWidget.h"
#include "IESCartesianWidget.h"
#include <QHBoxLayout>
#include "IESLoader.h"
/** 构造光度曲线对话框，初始化所需成员与默认状态。 */
PolarDialog::PolarDialog(std::shared_ptr<IESLoader> iesLoader, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::PolarDialog)
    , m_iesLoader(std::move(iesLoader))
{
    ui->setupUi(this);

    m_cartesianWidget = new IESCartesianWidget(m_iesLoader);
     m_polarWidget = new IESPolarWidget(m_iesLoader);

     QHBoxLayout* hLayout = new QHBoxLayout();
     ui->widgetPolar->setLayout(hLayout);
     hLayout->addWidget(m_polarWidget);


     QHBoxLayout* hLayout_cartesian = new QHBoxLayout();
     ui->widgetCartesian->setLayout(hLayout_cartesian);
     hLayout_cartesian->addWidget(m_cartesianWidget);


     Qt::WindowFlags flags = Qt::Dialog;
     // 添加最大化和最小化按钮
     flags |= Qt::WindowMinMaxButtonsHint;
     // 添加关闭按钮
     flags |= Qt::WindowCloseButtonHint;
     setWindowFlags(flags);


     ui->horizontalSlider->setRange(0, 360);
     //ui->horizontalSlider_2->setRange(0, 360);
     connect(ui->chkFillBlue,SIGNAL(stateChanged(int)), this,SLOT(on_chkFillBlue_stateChanged(int)));
     connect(ui->chkFillRed, SIGNAL(stateChanged(int)), this, SLOT(on_chkFillRed_stateChanged(int)));
     connect(ui->chkViewRed, SIGNAL(stateChanged(int)), this, SLOT(on_chkViewRed_stateChanged(int)));

     connect(ui->chkFillGreen, SIGNAL(stateChanged(int)), this, SLOT(on_chkFillGreen_stateChanged(int)));
     connect(ui->chkFillYellow, SIGNAL(stateChanged(int)), this, SLOT(on_chkFillYellow_stateChanged(int)));
     connect(ui->chkViewYellow, SIGNAL(stateChanged(int)), this, SLOT(on_chkViewYellow_stateChanged(int)));

     ui->chkFillBlue->setChecked(true);
     ui->chkViewRed->setChecked(true);

     ui->chkFillYellow->setEnabled(false);
     ui->chkViewYellow->setChecked(false);
}

/** 析构光度曲线对话框，结束其生命周期及相关资源管理。 */
PolarDialog::~PolarDialog()
{
    if (m_cartesianWidget)delete m_cartesianWidget;
    if (m_polarWidget)delete m_polarWidget;
    delete ui;
}

/** 刷新 IES 直角坐标光度曲线。 */
void PolarDialog::updateCartesianIES()
{
    if (m_iesLoader->light.m_IESType > 4)
    {
        ui->horizontalSlider->blockSignals(true);
        ui->horizontalSlider->setRange(0, 360);
        ui->horizontalSlider->setValue(90);
        ui->horizontalSlider->blockSignals(false);
        m_cartesianWidget->updateIES(90);
    }
    else
    {
        ui->horizontalSlider->blockSignals(true);
        ui->horizontalSlider->setRange(0, 360);
        ui->horizontalSlider->setValue(0);
        ui->horizontalSlider->blockSignals(false);
        m_cartesianWidget->updateIES(0);
    }
}
/** 刷新 IES 极坐标光度曲线。 */
void PolarDialog::updatePolarIES()
{
    if (m_iesLoader->light.m_IESType > 4)
    {
        ui->horizontalSlider->blockSignals(true);
        ui->horizontalSlider->setRange(0, 360);
        ui->horizontalSlider->setValue(90);
        ui->horizontalSlider->blockSignals(false);
        m_polarWidget->updateIES(90);
    }
    else
    {
        ui->horizontalSlider->blockSignals(true);
        ui->horizontalSlider->setRange(0, 360);
        ui->horizontalSlider->setValue(0);
        ui->horizontalSlider->blockSignals(false);
        m_polarWidget->updateIES(0);
    }
}

/** 响应蓝色曲线填充状态变化并更新绘图。 */
void PolarDialog::on_chkFillBlue_stateChanged(int value)
{
    m_polarWidget->on_chkFillBlue_stateChanged(value);
    m_cartesianWidget->on_chkFillBlue_stateChanged(value);
}
/** 响应红色曲线填充状态变化并更新绘图。 */
void PolarDialog::on_chkFillRed_stateChanged(int value)
{
    m_polarWidget->on_chkFillRed_stateChanged(value);
    m_cartesianWidget->on_chkFillRed_stateChanged(value);
}
/** 响应红色曲线可见性变化并更新绘图。 */
void PolarDialog::on_chkViewRed_stateChanged(int value)
{     
    if (value)
    {
        ui->chkFillRed->setEnabled(true);
    }
    else
    {
        ui->chkFillRed->setEnabled(false);
    }
    m_polarWidget->on_chkViewRed_stateChanged(value);
    m_cartesianWidget->on_chkViewRed_stateChanged(value);

    on_chkFillRed_stateChanged(ui->chkFillRed->isChecked());
}

/** 响应绿色曲线填充状态变化并更新绘图。 */
void PolarDialog::on_chkFillGreen_stateChanged(int value)
{
    m_polarWidget->on_chkFillGreen_stateChanged(value);
    m_cartesianWidget->on_chkFillGreen_stateChanged(value);
}
/** 响应黄色曲线填充状态变化并更新绘图。 */
void PolarDialog::on_chkFillYellow_stateChanged(int value)
{
    m_polarWidget->on_chkFillYellow_stateChanged(value);
    m_cartesianWidget->on_chkFillYellow_stateChanged(value);
}
/** 响应黄色曲线可见性变化并更新绘图。 */
void PolarDialog::on_chkViewYellow_stateChanged(int value)
{
    if (value)
    {
        ui->chkFillYellow->setEnabled(true);
    }
    else
    {
        ui->chkFillYellow->setEnabled(false);
    }
    m_polarWidget->on_chkViewYellow_stateChanged(value);
    m_cartesianWidget->on_chkViewYellow_stateChanged(value);

    on_chkFillYellow_stateChanged(ui->chkFillYellow->isChecked());
   
}

/** 响应滑块变化，调整光度曲线相关显示参数。 */
void PolarDialog::on_horizontalSlider_valueChanged(int angle)
{
    m_polarWidget->on_horizontalSlider_valueChanged(angle);
    m_cartesianWidget->on_horizontalSlider_valueChanged(angle);
}

/** 响应滑块变化，调整光度曲线相关显示参数。 */
void PolarDialog::on_horizontalSlider_2_valueChanged(int angle)
{
    m_polarWidget->on_horizontalSlider_2_valueChanged(angle);
    m_cartesianWidget->on_horizontalSlider_valueChanged(angle);
}


/** 响应绘图类型选择变化并刷新显示。 */
void PolarDialog::on_cmbWidget_currentIndexChanged(int value)
{
    switch (value)
    {
    case ePolar:
    {
        ui->stackedWidget->setCurrentWidget(ui->widgetPolar);
        updatePolarIES();
    }
        break;
    case eCartesian:
    {
        ui->stackedWidget->setCurrentWidget(ui->widgetCartesian);
        updateCartesianIES();
    }
        break;
    default:
        break;
    }
}
/** 重新加载 IES 数据并刷新当前光度图。 */
void PolarDialog::updateIES()
{
    on_cmbWidget_currentIndexChanged(ui->cmbWidget->currentIndex());
}