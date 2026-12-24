#include "WidgetFactory.h"
#include "FootprintWidget.h"
#include "AberrationWidget.h"
#include "FieldViewWidget.h"
#include "DistortionWidget.h"
#include "SpotDiagramWidget.h"
#include "MTFViewWidget.h"
#include "ThirdAberrationPlot.h"
#include "DeformationWidget.h"

namespace testies {
	/** 根据像差图数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createAberrationWidget(const std::shared_ptr<AberrationChartData>& data, QWidget* parent) {
		if (!data) return nullptr;
		auto* widget = new AberrationWidget(parent);
		if (!widget->setData(data)) { delete widget; return nullptr; }
		return widget;
	}
	/** 根据视场图数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createFieldWidget(const std::shared_ptr<FieldChartData>& data, QWidget* parent) {
		if (!data) return nullptr;
		auto* widget = new FovChartWidget(parent);
		if (!widget->setData(data)) { delete widget; return nullptr; }
		return widget;
	}
	/** 根据MTF 曲线数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createMTFWidget(const std::shared_ptr<MTFChartData>& data, QWidget* parent) {
		if (!data) return nullptr;
		auto* widget = new MTFViewer(parent);
		widget->setTitle(QString::fromUtf8("MTF曲线分析"));
		if (!widget->setData(data)) { delete widget; return nullptr; }
		return widget;
	}
	/** 根据三阶像差图数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createThirdWidget(const std::shared_ptr<ThirdChartData>& data, QWidget* parent) {
		if (!data) return nullptr;
		auto* widget = new ThirdAberrationPlot(parent);
		if (!widget->setData(data)) { delete widget; return nullptr; }
		return widget;
	}
	/** 根据形变图数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createDeformationWidget(const std::shared_ptr<DeformationChartData>& data, QWidget* parent) {
		if (!data) return nullptr;
		return new MultiDeformationViewer(data, parent);
	}
}
