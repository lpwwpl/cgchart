#pragma once
#include <memory>
#include <QWidget>
#include "DataStruct.h"
#include "cgchartExport.h"
namespace odesSolverDataStruct
{
	struct aberrThirdChart;
	struct fieldMapChart;
	struct dotChart;
	struct chart;
}

class CGCHART_API  CChartWidget : public QWidget {
	Q_OBJECT
public:
	/** 构造分析图容器，初始化所需成员与默认状态。 */
	explicit CChartWidget(QWidget* parent = nullptr);

	//third 
	QWidget* CChartWidget::setBarChartThirdTrans(std::shared_ptr<odesSolverDataStruct::aberrThirdChart> pChartData, std::vector<int> indexList, QWidget* parent = nullptr);
	//fov
	QWidget* setChartFieldMap(std::shared_ptr<odesSolverDataStruct::fieldMapChart> pChartFieldMapData, QWidget* parent = nullptr);

	//spotdiagram
	QWidget* setDotChart(std::shared_ptr<odesSolverDataStruct::dotChart>& pChartDotData, QWidget* parent = nullptr);


	//mtf
	QWidget* setMTFChartLine(std::shared_ptr<odesSolverDataStruct::chart> pChartData, QWidget* parent = nullptr); //rayChart*  是需要替换的组件， 
	//distortion
	QWidget* setDistortionChartLine(std::shared_ptr<odesSolverDataStruct::chart>& data, QWidget* parent = nullptr);
	//aberration
	QWidget* setAberrationChartLine(std::shared_ptr<odesSolverDataStruct::chart>& data, QWidget* parent = nullptr);
	//footprint
	QWidget* setFootPrintChartLine(std::shared_ptr<odesSolverDataStruct::chart>& data, QWidget* parent = nullptr);
	//deformation
	QWidget* setDeformationChart( std::shared_ptr<odesSolverDataStruct::chart>& data, QWidget* parent = nullptr);

Q_SIGNALS:
	/** 发出绘图刷新请求。 */
	void sigRefreshPlot();
	/** 通知外部绘图配置已修改。 */
	void sigConfigPlot();
public Q_SLOTS:
	/** 发出绘图刷新请求。 */
	void onRefreshPlot();
	/** 通知外部绘图配置已修改。 */
	void onConfigPlot();
};
