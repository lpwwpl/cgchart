#pragma once
#include "testiesExport.h"
#include "DataStruct.h"
#include <QWidget>

namespace testies {
	/** 根据痕迹图数据创建相应绘图控件，初始化失败时返回空指针。 */
	/** 根据像差图数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createAberrationWidget(const std::shared_ptr<AberrationChartData>& data, QWidget* parent);
	/** 根据视场图数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createFieldWidget(const std::shared_ptr<FieldChartData>& data, QWidget* parent);
	/** 根据畸变图数据创建相应绘图控件，初始化失败时返回空指针。 */
	/** 根据点列图数据创建相应绘图控件，初始化失败时返回空指针。 */
	/** 根据MTF 曲线数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createMTFWidget(const std::shared_ptr<MTFChartData>& data, QWidget* parent);
	/** 根据三阶像差图数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createThirdWidget(const std::shared_ptr<ThirdChartData>& data, QWidget* parent);
	/** 根据形变图数据创建相应绘图控件，初始化失败时返回空指针。 */
	QWidget* createDeformationWidget(const std::shared_ptr<DeformationChartData>& data, QWidget* parent);
}
