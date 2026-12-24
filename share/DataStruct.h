#ifndef TESTIES_DATA_STRUCT_H_
#define TESTIES_DATA_STRUCT_H_

#include <string>
#include <vector>
#include <memory>
#include <limits>
#include <utility>
#include <math.h>

namespace odesSolverDataStruct
{
    using Double = double;

    enum lineStyleList { solid, dotted, dashed, dashdot, onlydot, customDash };
    enum chartLineTypeList { polyLine, bezier };
    enum graphSymbolsList {
        NoSymbol = 0, Dot, Cross, Plus, Circle, FilledCircle, Rect, FilledRect,
        Triangle, FilledTriangle, Diamond, FilledDiamond, Star, FilledStar
    };
    enum KeyPosition {
        KeyOutsideTopRight = 0, KeyOutsideTopLeft, KeyOutsideLeftTop,
        KeyOutsideLeftBottom, KeyOutsideRightBottom, KeyOutsideRightTop,
        KeyOutsideBottomLeft, KeyOutsideBottomRight, KeyInsideTopRight,
        KeyInsideTopLeft, KeyInsideBottomLeft, KeyInsideBottomRight
    };
    enum KeyLayout { KeyLayoutOneColumn, KeyLayoutOneRow, KeyLayoutMultiColumn };
    enum ChartAxisDrawMode { AxisComplete = 0, AxisLineTicks = 2, AxisTickLabels = 7, AxisNone = 9 };
    enum ColorBarAxisDirection { k_Right, k_Top };

    struct RGBColor {
        /** 构造RGB 颜色对象，初始化所需成员与默认状态。 */
        RGBColor() = default;
        /** 构造RGB 颜色对象，初始化所需成员与默认状态。 */
        RGBColor(Double r, Double g, Double b, std::string n = std::string(), Double a = 0.0)
            : name(std::move(n)), red(r), green(g), blue(b), alpha(a) {}
        std::string name;
        Double red = 0.0, green = 0.0, blue = 0.0, alpha = 0.0;
    };

    struct point2D {
        Double v[2] = {0.0, 0.0};
        /** 构造二维坐标点，初始化所需成员与默认状态。 */
        point2D() = default;
        /** 构造二维坐标点，初始化所需成员与默认状态。 */
        point2D(Double x, Double y) { v[0] = x; v[1] = y; }
        /** 返回二维点的 X 坐标。 */
        Double x() const { return v[0]; }
        /** 返回二维点的 Y 坐标。 */
        Double y() const { return v[1]; }
        /** 返回二维点的 X 坐标。 */
        Double& x() { return v[0]; }
        /** 返回二维点的 Y 坐标。 */
        Double& y() { return v[1]; }
        /** 按下标读取二维点坐标。 */
        Double operator()(int i) const { return v[i]; }
        /** 按下标访问可修改的二维点坐标。 */
        Double& operator()(int i) { return v[i]; }
    };

    // Reused directly from the supplied DataStruct design.
    struct chartPoint { Double X = 0.0; Double Y = 0.0; };

    struct chartLine {
        std::string chartName;
        std::vector<std::shared_ptr<chartPoint>> pointList;
        int viewFieldIndex = 0;
        int waveIndex = 0;
        Double waveLength = 0.0;
        lineStyleList lineStyle = solid;
        chartLineTypeList lineType = polyLine;
        RGBColor color;
        Double lineWidth = std::numeric_limits<Double>::quiet_NaN();
        std::string lineLabel;
        int dashWidth = 2, dashSpacing = 5;
        bool isDraw = true, isShowPointLabel = false;
        std::vector<std::string> pointLabelNameList, pointLabelColorList, pointFillColorList;
    };

    struct chartInfoTableColumn {
        std::string text, font = "Microsoft Yahei";
        int fontHeight = 10, aspect = 1, offsetTop = 3, offsetLeft = 5;
    };
    struct chartInfoTable {
        int height = 150, lineWidth = 1, offsetLeft = 0, offsetRight = 0, offsetTop = 5, offsetBottom = 0;
        std::vector<chartInfoTableColumn> columns;
    };

    struct chart {
        std::string chartName, axisXName, axisYName;
        bool invertAxisX = false, invertAxisY = false;
        std::vector<std::shared_ptr<chartLine>> chartLineList;
        int ticksAxisX = 10, ticksAxisY = 10;
        bool toolbarAlwaysOn = true;
        int row = 1, column = 1;
        KeyPosition keyPosition = KeyInsideTopRight;
        KeyLayout keyLayout = KeyLayoutOneColumn;
        bool showKey = true;
        std::shared_ptr<chartInfoTable> pChartInfoTable;
        std::string plotLableFontName = "Microsoft Yahei";
        RGBColor backgroundColor = RGBColor(1,1,1);
        bool plotKeepAspect = false;
        double plotAspect = 1.0;
        bool axisXAtZero=false, axisYAtZero=false, axisXSymmetryAtZero=false, axisYSymmetryAtZero=false;
        bool axisXShowGrid=true, axisYShowGrid=true, logAxisX=false, logAxisY=false;
        bool axisXShowMinMaxOnly=false, axisYShowMinMaxOnly=false;
        int axisXDrawMode1=AxisComplete, axisYDrawMode1=AxisComplete;
        int axisXDrawMode2=AxisLineTicks, axisYDrawMode2=AxisLineTicks;
        double scaleX=1.0, scaleY=1.0;
    };

    struct dotData {
        Double X=0.0, Y=0.0; RGBColor color; int waveIndex=0; Double waveLength=0.0; int viewFieldIndex=0;
    };
    struct waveDotCase {
        std::vector<point2D> pointList;
        chartLineTypeList lineType = bezier;
        std::vector<graphSymbolsList> pointTypeList;
        graphSymbolsList graphSymbolsType = Dot;
        bool drawLine = false; RGBColor color; int waveIndex=0; Double waveLength=0.0; int viewFieldIndex=0;
    };
    struct fieldDotCase {
        int fieldIndex=0; std::vector<std::shared_ptr<waveDotCase>> waveDotList; double dotSize=3.0;
        std::string chartName, axisXName, axisYName; point2D originPoint; Double radiusX=0.0, radiusY=0.0;
    };
    struct dotChart {
        std::string chartName, axisXName, axisYName;
        std::vector<std::shared_ptr<dotData>> dotList;
        std::vector<std::shared_ptr<fieldDotCase>> fieldDotList;
    };

	/**
	 * @brief	三阶像差数据结构
	 */
	struct paraAberrThird
	{
		Double SA = NAN;///<球差
		Double TCO = NAN;///<子午慧差
		Double TAS = NAN;///<子午像散
		Double SAS = NAN;///<弧矢像散
		Double PTB = NAN;///<匹兹伐场曲
		Double DST = NAN;///<畸变
		Double AX = NAN;///<倍率色差（垂轴色差）
		Double LAT = NAN;///<轴向色差
		Double PTZ = NAN;///<匹兹伐场曲(不垂轴)
		bool isAS = false;
		Double aSA = NAN;
		Double aTCO = NAN;
		Double aTAS = NAN;
		Double aSAS = NAN;
		Double aDST = NAN;
	};

	struct aberrThirdChart
	{
		std::vector<std::shared_ptr <paraAberrThird>> pAberrThirdChart;///<多个表面的三阶像差数据
		int ticksAxisX = 10;///<x轴刻度数
		int ticksAxisY = 10;///<y轴刻度数
		bool toolbarAlwaysOn = true; /// 始终显示工具条
		int row = 1;	/// 多图表布局所在行
		int column = 1; /// 多图表布局所在列
		KeyPosition keyPosition = KeyPosition::KeyInsideTopRight;	// 图例位置
		KeyLayout keyLayout = KeyLayout::KeyLayoutOneColumn;		// 图例布局
		std::shared_ptr<chartInfoTable> pChartInfoTable; // 信息栏
		std::string plotLableFontName = "Microsoft Yahei";
		RGBColor backgroundColor = RGBColor(1, 1, 1);
	};
	struct waveMatrixCase
	{
		int waveIndex;///<波长id
		Double waveLength;///<波长
		int viewFieldIndex;///<视场
		RGBColor color;///<颜色
		std::vector<point2D> pointList;///<采样光线相对入瞳坐标
		//std::vector<std::vector<std::shared_ptr<raySequentialSegment>>> rayList;
		int chiefRayIndex;
		std::vector<Double> zList;///<点集对应的z值
		std::vector<Double> xList;///<x轴坐标
		std::vector<Double> yList;///<y轴坐标
		//std::vector<point3D> point3DList;///<采样光线出瞳面坐标
		//matrixXD pMatrixXD;///<z轴矩阵数据
		//matrixXD pMatrixXD_X;///<X轴矩阵数据
		//matrixXD pMatrixXD_Y;///<Y轴矩阵数据
		Double r2; //勒让德
		Double rmse; // 勒让德拟合残差值
		std::string title;
		std::string leftText;
		std::string midText;
		std::string rightText;
		Double diffTrans;///<通过光线的衍射效率均值
		std::string XAxisLabel = "x aperture";
		std::string YAxisLabel = "y aperture";
		Double zMin = LONG_MAX;
		Double zMax = LONG_MIN;
	};



	enum fieldMapDrawType
	{
		scalarGraph = 0,///<标量图（圆形）
		vectorGraph,///<矢量图（箭头）
		astigmatismGraph,///<像散图（线）
		comaGraph///<彗差图（锥角）
	};
	struct fieldMapChart
	{
		std::string chartName;///<标题
		std::string xLabel;///<y坐标文本
		std::string yLabel;///<x坐标文本
		std::vector<point2D> startPoint;///<起始坐标点
		std::vector<point2D> endPoint;///<结束坐标点
		std::vector<point2D> point;///<坐标点
		std::vector<Double> xDist;///<x偏移
		std::vector<Double> yDist;///<y偏移
		std::vector<Double> radiaus;///<画圆的半径
		std::vector<Double> angles;///<绘制彗差图的三角形角度
		Double step;///<坐标点间隔
		fieldMapDrawType drawType = fieldMapDrawType::vectorGraph;///<视场绘图类型
		KeyPosition keyPosition = KeyPosition::KeyInsideTopRight;	// 图例位置
		KeyLayout keyLayout = KeyLayout::KeyLayoutOneColumn;		// 图例布局
		std::shared_ptr<chartInfoTable> pChartInfoTable; // 信息栏
		std::string plotLableFontName = "Microsoft Yahei";
		RGBColor backgroundColor = RGBColor(1, 1, 1);
		Double yMin;
		Double yMax;
		Double xMin;
		Double xMax;
		std::shared_ptr<waveMatrixCase> pMatrixCase; // 勒让德拟合数据存储
	};



}

#endif
