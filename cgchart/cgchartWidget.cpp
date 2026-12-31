#include "cgchartWidget.h"
#include <QVBoxLayout>
#include <QToolBar>
#include <QAction>

#include "cgChartData.h"
#include "FootprintWidget.h"
#include "AberrationWidget.h"
#include "FieldViewWidget.h"
#include "DistortionWidget.h"
#include "SpotDiagramWidget.h"
#include "MTFViewWidget.h"
#include "ThirdAberrationPlot.h"
#include "DeformationWidget.h"
#include "FieldViewWidgets.h"
/** 构造分析图容器，初始化所需成员与默认状态。 */
CCGChartWidget::CCGChartWidget(QWidget* parent): QWidget(parent, Qt::Window)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setLayout(new QVBoxLayout);
    layout()->setContentsMargins(0,0,0,0);
}


QWidget* CCGChartWidget::setBarChartThirdTrans(std::shared_ptr<cgChartData::aberrThirdChart> pChartData, std::vector<int> indexList, QWidget* parent)
{
	if (!pChartData)
		return nullptr;
	auto* pRayChart = new ThirdAberrationPlot(parent);
	if (!pRayChart->setData(pChartData)) { delete pRayChart; return nullptr; }

	const auto b = connect(pRayChart, SIGNAL(sigRefreshPlot()), this, SLOT(onRefreshPlot()));
	const auto c = connect(pRayChart, SIGNAL(sigConfigPlot()), this, SLOT(onConfigPlot()));

	return pRayChart;
}

//fov
QWidget* CCGChartWidget::setChartFieldMap(
    std::shared_ptr<cgChartData::fieldMapChart> pChartData,
    QWidget* parent)
{
    if (!pChartData)
        return nullptr;

    auto* pRayChart = new FieldViewWidgets(parent);
    if (!pRayChart->setData(pChartData)) {
        delete pRayChart;
        return nullptr;
    }

    return pRayChart;
}

//spotdiagram
QWidget* CCGChartWidget::setDotChart(std::shared_ptr<cgChartData::dotChart>& pChartDotData, QWidget* parent)
{
	if (!pChartDotData)
		return nullptr;
	auto* pRayChart = new SpotDiagramPlotter(parent);
	if (!pRayChart->setData(pChartDotData)) { delete pRayChart; return nullptr; }

	const auto b = connect(pRayChart, SIGNAL(sigRefreshPlot()), this, SLOT(onRefreshPlot()));
	const auto c = connect(pRayChart, SIGNAL(sigConfigPlot()), this, SLOT(onConfigPlot()));

	return pRayChart;
}


//mtf
QWidget* CCGChartWidget::setMTFChartLine(std::shared_ptr<cgChartData::chart> pChartData, QWidget* parent)
{
	if (!pChartData)
		return nullptr;
	auto* pRayChart = new MTFViewer(parent);
	if (!pRayChart->setData(pChartData)) { delete pRayChart; return nullptr; }

	const auto b = connect(pRayChart, SIGNAL(sigRefreshPlot()), this, SLOT(onRefreshPlot()));
	const auto c = connect(pRayChart, SIGNAL(sigConfigPlot()), this, SLOT(onConfigPlot()));

	return pRayChart;
}

//distortion
QWidget* CCGChartWidget::setDistortionChartLine(std::shared_ptr<cgChartData::chart>& pChartData, QWidget* parent)
{
	if (!pChartData)
		return nullptr;
	auto* pRayChart = new DistortionGridWidget(parent);
	if (!pRayChart->setData(pChartData)) { delete pRayChart; return nullptr; }

	const auto b = connect(pRayChart, SIGNAL(sigRefreshPlot()), this, SLOT(onRefreshPlot()));
	const auto c = connect(pRayChart, SIGNAL(sigConfigPlot()), this, SLOT(onConfigPlot()));

	return pRayChart;
}
//aberration
QWidget* CCGChartWidget::setAberrationChartLine(std::shared_ptr<cgChartData::chart>& pChartData, QWidget* parent)
{
	if (!pChartData)
		return nullptr;
	auto* pRayChart = new AberrationWidget(parent);
	if (!pRayChart->setData(pChartData)) { delete pRayChart; return nullptr; }

	const auto b = connect(pRayChart, SIGNAL(sigRefreshPlot()), this, SLOT(onRefreshPlot()));
	const auto c = connect(pRayChart, SIGNAL(sigConfigPlot()), this, SLOT(onConfigPlot()));

	return pRayChart;
}

//footprint
QWidget* CCGChartWidget::setFootPrintChartLine(std::shared_ptr<cgChartData::chart>& pChartData, QWidget* parent)
{
	if (!pChartData)
		return nullptr;
	auto* pRayChart = new FootprintWidget(parent);
	if (!pRayChart->setData(pChartData)) { delete pRayChart; return nullptr; }

	const auto b = connect(pRayChart, SIGNAL(sigRefreshPlot()), this, SLOT(onRefreshPlot()));
	const auto c = connect(pRayChart, SIGNAL(sigConfigPlot()), this, SLOT(onConfigPlot()));

	return pRayChart;
}

//deformation
QWidget* CCGChartWidget::setDeformationChart(std::shared_ptr<cgChartData::chart>& pChartData, QWidget* parent)
{
	if (!pChartData)
		return nullptr;
	auto* pRayChart = new MultiDeformationViewer(parent);
	if (!pRayChart->setData(pChartData)) { delete pRayChart; return nullptr; }

	const auto b = connect(pRayChart, SIGNAL(sigRefreshPlot()), this, SLOT(onRefreshPlot()));
	const auto c = connect(pRayChart, SIGNAL(sigConfigPlot()), this, SLOT(onConfigPlot()));

	return pRayChart;
}
/** 发出绘图刷新请求。 */
void CCGChartWidget::onRefreshPlot() { emit sigRefreshPlot(); }
/** 通知外部绘图配置已修改。 */
void CCGChartWidget::onConfigPlot() { emit sigConfigPlot(); }
