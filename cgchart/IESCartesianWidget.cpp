#include "IESCartesianWidget.h"
#include "IESLoader.h"
#include <qwt_symbol.h>
#include <qwt_plot_layout.h>
#include <qwt_scale_draw.h>
#include <qwt_plot_renderer.h>
#include <QDebug>
#include <cmath>
#include <algorithm>

/** 构造IES 直角坐标光度图，初始化所需成员与默认状态。 */
IESCartesianWidget::IESCartesianWidget(std::shared_ptr<IESLoader> iesLoader, QWidget* parent)
    : QwtPlot(parent)
    , m_iesLoader(iesLoader)
    , m_curve0_180(nullptr)
    , m_curve90_270(nullptr)
    , m_grid(nullptr)
    , m_zoomer(nullptr)
    , m_panner(nullptr)
    , m_magnifier(nullptr)
{
    initPlot();
}

/** 析构IES 直角坐标光度图，结束其生命周期及相关资源管理。 */
IESCartesianWidget::~IESCartesianWidget()
{
    // Qwt会自动管理附加对象的生命周期
}

/** 创建绘图区、坐标轴、网格及图例。 */
void IESCartesianWidget::initPlot()
{
    // 设置画布背景
    setCanvasBackground(Qt::white);

    // 设置坐标轴标题
    setAxisTitle(QwtPlot::xBottom, "角度 (度)");
    setAxisTitle(QwtPlot::yLeft, "光强 (坎德拉)");

    // 设置坐标轴范围
    setAxisScale(QwtPlot::xBottom, -180, 180);
    setAxisScale(QwtPlot::yLeft, 0, 100);

    // 启用自动缩放
    setAxisAutoScale(QwtPlot::xBottom, true);
    setAxisAutoScale(QwtPlot::yLeft, true);

    // 设置网格
    m_grid = new QwtPlotGrid();
    m_grid->setPen(QPen(Qt::gray, 0, Qt::DotLine));
    m_grid->attach(this);

    // 创建第一条曲线 (C0° - C180°)
    m_curve0_180 = new FilledCurve();
    m_pen0_180 = QPen(Qt::blue, 2);
    m_curve0_180->setPen(m_pen0_180);
    m_curve0_180->setStyle(QwtPlotCurve::Lines);
    m_curve0_180->setSymbol(new QwtSymbol(QwtSymbol::Ellipse,
        QBrush(Qt::blue),
        QPen(Qt::blue, 1),
        QSize(2, 2)));
    m_brush0_180 = QBrush(Qt::NoBrush);
    m_curve0_180->setFillBrush(m_brush0_180);
    m_curve0_180->attach(this);

    // 创建第二条曲线 (C90° - C270°)
    m_curve90_270 = new FilledCurve();
    m_pen90_270 = QPen(Qt::red, 2);
    m_curve90_270->setPen(m_pen90_270);
    m_curve90_270->setStyle(QwtPlotCurve::Lines);
    m_curve90_270->setSymbol(new QwtSymbol(QwtSymbol::Ellipse,
        QBrush(Qt::red),
        QPen(Qt::red, 1),
        QSize(2, 2)));
    m_brush90_270 = QBrush(Qt::NoBrush);
    m_curve90_270->setFillBrush(m_brush90_270);
    m_curve90_270->attach(this);

    // 显示图例
    QwtLegend* legend = new QwtLegend();
    legend->setFrameStyle(QFrame::Box | QFrame::Sunken);
    insertLegend(legend, QwtPlot::RightLegend);

    // 设置绘图区域布局
    //plotLayout()->setAlignCanvasToScales(true);

    // 添加缩放功能
    //m_zoomer = new QwtPlotZoomer(canvas());
    //m_zoomer->setRubberBandPen(QPen(Qt::darkBlue, 2, Qt::DotLine));
    //m_zoomer->setTrackerPen(QPen(Qt::darkBlue));
    //m_zoomer->setMousePattern(QwtEventPattern::MouseSelect2,
    //    Qt::RightButton, Qt::ControlModifier);
    //m_zoomer->setMousePattern(QwtEventPattern::MouseSelect3,
    //    Qt::RightButton);

    // 添加平移功能
    //m_panner = new QwtPlotPanner(canvas());

    // 添加鼠标滚轮缩放功能
    //m_magnifier = new QwtPlotMagnifier(canvas());

    // 设置自动重绘
    setAutoReplot(true);
}

/** 重新加载 IES 数据并刷新当前光度图。 */
void IESCartesianWidget::updateIES(double angle)
{
    // 更新曲线数据
    if ((*m_iesLoader).light.m_IESType > 4)
    {
        // 类型大于4：只显示C0-C180剖面
        auto profile0_180 = generateC0C180Profile(angle);
        auto profile90_270 = generateC90C270Profile(angle);
        // 准备数据
        QVector<QPointF> points0_180;
        QVector<QPointF> points90_270;

        points0_180.reserve(profile0_180.size());
        for (const auto& point : profile0_180) {
            points0_180.append(point);
        }
        for (const auto& point : profile90_270) {
            points90_270.append(point);
        }
        m_curve0_180->setSamples(points0_180);
        m_curve90_270->setSamples(points90_270);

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

    }
    else
    {
        // 类型1-4：显示两个剖面
        auto profile0_180 = generateC0C180Profile(angle);
        auto profile90_270 = generateC90C270Profile(angle);

        // 准备数据
        QVector<QPointF> points0_180;
        QVector<QPointF> points90_270;

        points0_180.reserve(profile0_180.size());
        points90_270.reserve(profile90_270.size());

        for (const auto& point : profile0_180) {
            points0_180.append(point);
        }
        for (const auto& point : profile90_270) {
            points90_270.append(point);
        }
        
        m_curve0_180->setSamples(points0_180);
        m_curve90_270->setSamples(points90_270);

        m_curve0_180->setTitle(QString("C %1 deg").arg(angle));
        m_curve0_180->legendChanged();


        int twoEightyPhiIndex = angle + 90;
        if (twoEightyPhiIndex >= 360) {
            twoEightyPhiIndex -= 360;
        }
        m_curve90_270->setTitle(QString("C %1 deg").arg(twoEightyPhiIndex));
        m_curve90_270->legendChanged();

        //m_curve0_180->setSamples(points0_180);
        //QString cname = QString("C%1").arg(angle);
        //m_curve0_180->setTitle(cname);

        //m_curve90_270->setSamples(points90_270);
        //double graph90_270_angle = 90 + angle;
        //if (graph90_270_angle > 360) graph90_270_angle -= 360;
        //cname = QString("C%1").arg(graph90_270_angle);
        //m_curve90_270->setTitle(cname);
        //m_curve90_270->setVisible(true);
    }

    // 自动调整坐标轴范围
    replot();
}

/** 生成 C0/C180 光强截面的绘图数据。 */
std::vector<QPointF> IESCartesianWidget::generateC0C180Profile(double angle)
{
    std::vector<QPointF> profile;

    std::vector<double> r1;
    std::vector<double> r2;

    int oneEightyPhiIndex = (*m_iesLoader).findPhiIndex(angle);
    if (oneEightyPhiIndex >= 0) {
        r1 = (*m_iesLoader).newValues_all[oneEightyPhiIndex];
    }

    std::vector<QPointF> profile1;
    profile1.reserve((*m_iesLoader).newThetas_r1.size());

    for (size_t i = 0; i < (*m_iesLoader).newThetas_r1.size() && i < r1.size(); ++i) {
        profile1.push_back(QPointF((*m_iesLoader).newThetas_r1[i], /*r1[i]*/std::round(r1[i] * 10000.0) / 10000.0));
    }
    profile.insert(profile.end(), profile1.begin(), profile1.end());

    //if ((*m_iesLoader).light.m_IESType <= 4)
    {
        int twoEightyPhiIndex = static_cast<int>(angle + 180);
        if (twoEightyPhiIndex >= 360) twoEightyPhiIndex -= 360;
        twoEightyPhiIndex = (*m_iesLoader).findPhiIndex(twoEightyPhiIndex);

        if (twoEightyPhiIndex >= 0) {
            r2 = (*m_iesLoader).newValues_all[twoEightyPhiIndex];
            std::reverse(r2.begin(), r2.end());
            // 去掉第一个点
            if (r2.size() > 1) {
                r2.erase(r2.begin());
            }
        }

        std::vector<QPointF> profile2;
        profile2.reserve((*m_iesLoader).newThetas_r2.size());
        for (size_t i = 0; i < (*m_iesLoader).newThetas_r2.size() && i < r2.size(); ++i) {
            profile2.push_back(QPointF((*m_iesLoader).newThetas_r2[i] - 360, /*r2[i]*/std::round(r2[i] * 10000.0) / 10000.0));
        }
        profile.insert(profile.end(), profile2.begin(), profile2.end());
    }

    return profile;
}

/** 生成 C90/C270 光强截面的绘图数据。 */
std::vector<QPointF> IESCartesianWidget::generateC90C270Profile(double angle)
{
    std::vector<QPointF> profile;

    std::vector<double> r3;
    std::vector<double> r4;

    //if ((*m_iesLoader).light.m_IESType <= 4)
    {
        int oneEightyPhiIndex = static_cast<int>(90 + angle);
        if (oneEightyPhiIndex >= 360) oneEightyPhiIndex -= 360;
        oneEightyPhiIndex = (*m_iesLoader).findPhiIndex(oneEightyPhiIndex);
        if (oneEightyPhiIndex >= 0) {
            r3 = (*m_iesLoader).newValues_all[oneEightyPhiIndex];
        }

        std::vector<QPointF> profile1;
        profile1.reserve((*m_iesLoader).newThetas_r1.size());
        for (size_t i = 0; i < (*m_iesLoader).newThetas_r1.size() && i < r3.size(); ++i) {
            if (!std::isnan(r3[i])) {
                profile1.push_back(QPointF((*m_iesLoader).newThetas_r1[i], /*r3[i]*/std::round(r3[i] * 10000.0) / 10000.0));
            }
        }

        profile.insert(profile.end(), profile1.begin(), profile1.end());

        int twoEightyPhiIndex = static_cast<int>(angle + 270);
        if (twoEightyPhiIndex >= 360) twoEightyPhiIndex -= 360;
        twoEightyPhiIndex = (*m_iesLoader).findPhiIndex(twoEightyPhiIndex);

        if (twoEightyPhiIndex >= 0) {
            r4 = (*m_iesLoader).newValues_all[twoEightyPhiIndex];
            std::reverse(r4.begin(), r4.end());
            // 去掉第一个点
            if (r4.size() > 1) {
                r4.erase(r4.begin());
            }
        }

        std::vector<QPointF> profile2;
        profile2.reserve((*m_iesLoader).newThetas_r2.size());
        for (size_t i = 0; i < (*m_iesLoader).newThetas_r2.size() && i < r4.size(); ++i) {
            if (!std::isnan(r4[i])) {
                profile2.push_back(QPointF((*m_iesLoader).newThetas_r2[i] - 360,/* r4[i]*/std::round(r4[i] * 10000.0) / 10000.0));
            }
        }

        profile.insert(profile.end(), profile2.begin(), profile2.end());
    }
    return profile;
}

/** 响应蓝色曲线填充状态变化并更新绘图。 */
void IESCartesianWidget::on_chkFillBlue_stateChanged(int value)
{
    if (value) {
        m_brush0_180 = QBrush(QColor(0, 0, 255, 80));
    }
    else {
        m_brush0_180 = QBrush(Qt::NoBrush);
    }

    if (m_curve0_180) {
        m_curve0_180->setFillBrush(m_brush0_180);
        m_curve0_180->setPen(m_pen0_180);
        replot();
    }
}

/** 响应红色曲线填充状态变化并更新绘图。 */
void IESCartesianWidget::on_chkFillRed_stateChanged(int value)
{
    if (value) {
        m_brush90_270 = QBrush(QColor(255, 0, 0, 80));
    }
    else {
        m_brush90_270 = QBrush(Qt::NoBrush);
    }

    if (m_curve90_270) {
        m_curve90_270->setFillBrush(m_brush90_270);
        m_curve90_270->setPen(m_pen90_270);
        replot();
    }
}

/** 响应红色曲线可见性变化并更新绘图。 */
void IESCartesianWidget::on_chkViewRed_stateChanged(int value)
{
    if (m_curve90_270) {
        m_curve90_270->setVisible(value);
        replot();
    }
}

/** 响应绿色曲线填充状态变化并更新绘图。 */
void IESCartesianWidget::on_chkFillGreen_stateChanged(int value)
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
        m_curve0_180->setFillBrush(m_brush0_180);
        m_curve0_180->setPen(m_pen0_180);
        replot();
    }
}

/** 响应黄色曲线填充状态变化并更新绘图。 */
void IESCartesianWidget::on_chkFillYellow_stateChanged(int value)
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
        m_curve90_270->setFillBrush(m_brush90_270);
        m_curve90_270->setPen(m_pen90_270);
        replot();
    }
}

/** 响应黄色曲线可见性变化并更新绘图。 */
void IESCartesianWidget::on_chkViewYellow_stateChanged(int value)
{
    if (m_curve90_270) {
        m_curve90_270->setVisible(value);
        replot();
    }
}

/** 响应滑块变化，调整光度曲线相关显示参数。 */
void IESCartesianWidget::on_horizontalSlider_valueChanged(int value)
{
    updateIES(value);
}

/** 响应滑块变化，调整光度曲线相关显示参数。 */
void IESCartesianWidget::on_horizontalSlider_2_valueChanged(int value)
{
    // 如果需要单独控制第二个剖面，可以在这里实现
    Q_UNUSED(value);
}