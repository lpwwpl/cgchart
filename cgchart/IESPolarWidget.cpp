#include "IESPolarWidget.h"
#include "IESLoader.h"
#include <qwt_scale_engine.h>
#include <qwt_scale_div.h>
#include <qwt_painter.h>
#include <qwt_series_data.h>
#include <QDebug>
#include <cmath>
#include <qwt_symbol.h>


/** 构造IES 极坐标光度图，初始化所需成员与默认状态。 */
IESPolarWidget::IESPolarWidget(std::shared_ptr<IESLoader> iesLoader, QWidget* parent)
    : QwtPolarPlot(parent)
    , m_iesLoader(iesLoader)
    , m_curve0_180(nullptr)
    , m_curve90_270(nullptr)
    , m_grid(nullptr)
{
    initPlot();
}

/** 析构IES 极坐标光度图，结束其生命周期及相关资源管理。 */
IESPolarWidget::~IESPolarWidget()
{
    // Qwt会自动管理其对象的生命周期
}

/** 创建绘图区、坐标轴、网格及图例。 */
void IESPolarWidget::initPlot()
{

    // 设置角度轴
    setScale(QwtPolar::Azimuth,
        0,      // 最小值
        360,    // 最大值
        30);    // 主刻度间隔

// 设置径向轴范围，稍后会在updateIES中更新
    setScale(QwtPolar::Radius, 0, 100, 20);

    // 设置极坐标网格
    m_grid = new QwtPolarGrid();
    m_grid->setPen(QPen(Qt::gray, 0, Qt::DotLine));

    // 显示角度网格线
    for (int scaleId = 0; scaleId < QwtPolar::ScaleCount; scaleId++) {
        m_grid->showGrid(scaleId);
    }

    // 设置网格的刻度样式
    m_grid->setAxisPen(QwtPolar::AxisAzimuth, QPen(Qt::black, 2));
    m_grid->setAxisPen(QwtPolar::AxisLeft, QPen(Qt::black, 2));
    m_grid->setAxisPen(QwtPolar::AxisRight, QPen(Qt::black, 2));
    m_grid->setAxisPen(QwtPolar::AxisTop, QPen(Qt::black, 2));
    m_grid->setAxisPen(QwtPolar::AxisBottom, QPen(Qt::black, 2));

    m_grid->attach(this);

    // 创建第一条曲线 (C0° - C180°)，使用自定义的填充曲线类
    m_curve0_180 = new FilledPolarCurve(m_iesLoader, "C0-180°");
    m_pen0_180 = QPen(Qt::blue, 2);
    m_curve0_180->setPen(m_pen0_180);
    m_curve0_180->setStyle(QwtPolarCurve::CurveStyle::Lines);
    m_curve0_180->setSymbol(new QwtSymbol(QwtSymbol::Ellipse,
        QBrush(Qt::blue),
        QPen(Qt::blue, 1),
        QSize(2, 2)));
    m_brush0_180 = QBrush(Qt::NoBrush);
    static_cast<FilledPolarCurve*>(m_curve0_180)->setFillBrush(m_brush0_180);

    // 创建第二条曲线 (C90° - C270°)
    m_curve90_270 = new FilledPolarCurve(m_iesLoader, "C90-C270°");
    m_pen90_270 = QPen(Qt::red, 2);
    m_curve90_270->setPen(m_pen90_270);
    m_curve90_270->setStyle(QwtPolarCurve::CurveStyle::Lines);
    m_curve90_270->setSymbol(new QwtSymbol(QwtSymbol::Ellipse,
        QBrush(Qt::red),
        QPen(Qt::red, 1),
        QSize(2, 2)));
    m_brush90_270 = QBrush(Qt::NoBrush);
    static_cast<FilledPolarCurve*>(m_curve90_270)->setFillBrush(m_brush90_270);

    // 将曲线附加到图上
    m_curve0_180->attach(this);
    m_curve90_270->attach(this);

    // 显示图例
    m_legend = new QwtLegend();
    m_legend->setFrameStyle(QFrame::Box | QFrame::Sunken);
    insertLegend(m_legend, QwtPolarPlot::RightLegend);

    // 设置画布背景
    //setCanvasBackground(QBrush(Qt::white));

    // 设置自动重绘策略
    setAutoReplot(true);
}

/** 重新加载 IES 数据并刷新当前光度图。 */
void IESPolarWidget::updateIES(double angle)
{
    // 更新径向轴范围
    double maxRadius = (*m_iesLoader).light.max_candela * (*m_iesLoader).light.multiplier;
    setScale(QwtPolar::Radius, 0, maxRadius, maxRadius / 5);

    // 根据IES类型生成数据
    if ((*m_iesLoader).light.m_IESType > 4)
    {
        // 类型大于4：只显示C0-C180剖面
        auto profile0_180 = generateC0C180Profile(angle);
        auto profile90_270 = generateC90C270Profile(angle);

        // 创建数据对象
        PolarSeriesData* data0_180 = new PolarSeriesData(profile0_180);
        PolarSeriesData* data90_270 = new PolarSeriesData(profile90_270);


        m_curve0_180->setData(data0_180);
        m_curve90_270->setData(data90_270);
        //m_curve0_180->setVisible(true);
        //m_curve90_270->setVisible(true);


        int oneEightyPhiIndex = angle;
        if (oneEightyPhiIndex >= 180) {
            oneEightyPhiIndex -= 360;
        }
        m_curve0_180->setTitle(QString("B %1 deg").arg(oneEightyPhiIndex));
        m_curve0_180->legendChanged();


        int twoEightyPhiIndex = angle + 90;
        if (twoEightyPhiIndex >= 180) {
            twoEightyPhiIndex -= 360;
        }
        m_curve90_270->setTitle(QString("B %1 deg").arg(twoEightyPhiIndex));
        m_curve90_270->legendChanged();

        static_cast<FilledPolarCurve*>(m_curve0_180)->m_angle = M_PI ;
        static_cast<FilledPolarCurve*>(m_curve90_270)->m_angle = M_PI ;
    }
    else
    {
        // 类型1-4：显示两个剖面
        auto profile0_180 = generateC0C180Profile(angle);
        auto profile90_270 = generateC90C270Profile(angle);

        // 创建数据对象
        PolarSeriesData* data0_180 = new PolarSeriesData(profile0_180);
        PolarSeriesData* data90_270 = new PolarSeriesData(profile90_270);

        m_curve0_180->setData(data0_180);
        m_curve90_270->setData(data90_270);

        //m_curve0_180->setVisible(true);
        //m_curve90_270->setVisible(true);

     
        m_curve0_180->setTitle(QString("C %1 deg").arg(angle));
        m_curve0_180->legendChanged();


        int twoEightyPhiIndex = angle + 90;
        if (twoEightyPhiIndex >= 360) {
            twoEightyPhiIndex -= 360;
        }
        m_curve90_270->setTitle(QString("C %1 deg").arg(twoEightyPhiIndex));
        m_curve90_270->legendChanged();

        static_cast<FilledPolarCurve*>(m_curve0_180)->m_angle = M_PI / 2;
        static_cast<FilledPolarCurve*>(m_curve90_270)->m_angle = M_PI / 2;
    }

    // 更新显示
    replot();
}

/** 生成 C0/C180 光强截面的绘图数据。 */
QVector<QwtPointPolar> IESPolarWidget::generateC0C180Profile(double angle)
{
    QVector<QwtPointPolar> profile;

    std::vector<double> r1;
    std::vector<double> r2;

    int oneEightyPhiIndex = (*m_iesLoader).findPhiIndex(angle);
    if (oneEightyPhiIndex >= 0) {
        r1 = (*m_iesLoader).newValues_all[oneEightyPhiIndex];
    }

    // 添加第一部分数据
    for (int i = 0; i < (*m_iesLoader).newThetas_r1.size(); ++i) {
        double theta = (*m_iesLoader).newThetas_r1[i];
        double radius = r1[i];
        profile.push_back(QwtPointPolar(theta, radius));
    }

    // 如果是类型1-4，添加第二部分数据
    //if ((*m_iesLoader).light.m_IESType <= 4) 
    {
        int twoEightyPhiIndex = angle + 180;
        if (twoEightyPhiIndex >= 360) {
            twoEightyPhiIndex -= 360;
        }
        twoEightyPhiIndex = (*m_iesLoader).findPhiIndex(twoEightyPhiIndex);

        if (twoEightyPhiIndex >= 0) {
            r2 = (*m_iesLoader).newValues_all[twoEightyPhiIndex];
            std::reverse(r2.begin(), r2.end());
            if (r2.size() > 1) {
                r2.erase(r2.begin());
            }
        }

        for (int i = 0; i < (*m_iesLoader).newThetas_r2.size(); ++i) {
            double theta = (*m_iesLoader).newThetas_r2[i];
            double radius = r2[i];
            profile.push_back(QwtPointPolar(theta, radius));
        }
    }

    return profile;
}

/** 生成 C90/C270 光强截面的绘图数据。 */
QVector<QwtPointPolar> IESPolarWidget::generateC90C270Profile(double angle)
{
    QVector<QwtPointPolar> profile;

    //if ((*m_iesLoader).light.m_IESType <= 4) 
    {
        std::vector<double> r3;
        std::vector<double> r4;

        int oneEightyPhiIndex = 90 + angle;
        if (oneEightyPhiIndex >= 360) {
            oneEightyPhiIndex -= 360;
        }
        oneEightyPhiIndex = (*m_iesLoader).findPhiIndex(oneEightyPhiIndex);

        if (oneEightyPhiIndex >= 0) {
            r3 = (*m_iesLoader).newValues_all[oneEightyPhiIndex];
        }

        // 添加第一部分数据
        for (int i = 0; i < (*m_iesLoader).newThetas_r1.size(); ++i) {
            if (!std::isnan(r3[i])) {
                double theta = (*m_iesLoader).newThetas_r1[i];
                double radius = r3[i];
                profile.push_back(QwtPointPolar(theta, radius));
            }
        }

        int twoEightyPhiIndex = angle + 270;
        if (twoEightyPhiIndex >= 360) {
            twoEightyPhiIndex -= 360;
        }
        twoEightyPhiIndex = (*m_iesLoader).findPhiIndex(twoEightyPhiIndex);

        if (twoEightyPhiIndex >= 0) {
            r4 = (*m_iesLoader).newValues_all[twoEightyPhiIndex];
            std::reverse(r4.begin(), r4.end());
            if (r4.size() > 1) {
                r4.erase(r4.begin());
            }
        }

        // 添加第二部分数据
        for (int i = 0; i < (*m_iesLoader).newThetas_r2.size(); ++i) {
            if (!std::isnan(r4[i])) {
                double theta = (*m_iesLoader).newThetas_r2[i];
                double radius = r4[i];
                profile.push_back(QwtPointPolar(theta, radius));
            }
        }
    }

    return profile;
}

/** 响应蓝色曲线填充状态变化并更新绘图。 */
void IESPolarWidget::on_chkFillBlue_stateChanged(int value)
{
    if (value) {
        m_brush0_180 = QBrush(QColor(0, 0, 255, 80));
    }
    else {
        m_brush0_180 = QBrush(Qt::NoBrush);
    }

    if (m_curve0_180) {
        static_cast<FilledPolarCurve*>(m_curve0_180)->setFillBrush(m_brush0_180);
        m_curve0_180->setPen(m_pen0_180);
        replot();
    }
}

/** 响应红色曲线填充状态变化并更新绘图。 */
void IESPolarWidget::on_chkFillRed_stateChanged(int value)
{
    if (value) {
        m_brush90_270 = QBrush(QColor(255, 0, 0, 80));
    }
    else {
        m_brush90_270 = QBrush(Qt::NoBrush);
    }

    if (m_curve90_270) {
        static_cast<FilledPolarCurve*>(m_curve90_270)->setFillBrush(m_brush90_270);
        m_curve90_270->setPen(m_pen90_270);
        replot();
    }
}

/** 响应红色曲线可见性变化并更新绘图。 */
void IESPolarWidget::on_chkViewRed_stateChanged(int value)
{
    if (m_curve90_270) {
        m_curve90_270->setVisible(value);
        replot();
    }
}

/** 响应绿色曲线填充状态变化并更新绘图。 */
void IESPolarWidget::on_chkFillGreen_stateChanged(int value)
{
    if (value) {
        m_brush0_180 = QBrush(QColor(0, 255, 0, 80));
        m_pen0_180 = QPen(Qt::green, 2);
    }
    else {
        m_brush0_180 = QBrush(Qt::NoBrush);
        m_pen0_180 = QPen(Qt::blue, 2);
    }

    if (m_curve0_180) {
        static_cast<FilledPolarCurve*>(m_curve0_180)->setFillBrush(m_brush0_180);
        m_curve0_180->setPen(m_pen0_180);
        replot();
    }
}

/** 响应黄色曲线填充状态变化并更新绘图。 */
void IESPolarWidget::on_chkFillYellow_stateChanged(int value)
{
    if (value) {
        m_brush90_270 = QBrush(QColor(190, 190, 71, 80));
        m_pen90_270 = QPen(QColor(190, 190, 71), 2);
    }
    else {
        m_brush90_270 = QBrush(Qt::NoBrush);
        m_pen90_270 = QPen(Qt::red, 2);
    }

    if (m_curve90_270) {
        static_cast<FilledPolarCurve*>(m_curve90_270)->setFillBrush(m_brush90_270);
        m_curve90_270->setPen(m_pen90_270);
        replot();
    }
}

/** 响应黄色曲线可见性变化并更新绘图。 */
void IESPolarWidget::on_chkViewYellow_stateChanged(int value)
{
    if (m_curve90_270) {
        m_curve90_270->setVisible(value);
        replot();
    }
}

/** 响应滑块变化，调整光度曲线相关显示参数。 */
void IESPolarWidget::on_horizontalSlider_valueChanged(int value)
{
    updateIES(value);
}

/** 响应滑块变化，调整光度曲线相关显示参数。 */
void IESPolarWidget::on_horizontalSlider_2_valueChanged(int value)
{
    // 如果需要单独控制第二个剖面，可以在这里实现
    // 当前实现中，两个剖面是同时更新的
}