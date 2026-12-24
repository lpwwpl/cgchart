#ifndef IESLOADER_H
#define IESLOADER_H

#include "testiesExport.h"
#include <QString>
#include <QVector>
#include <QVector3D>
#include <QOpenGLTexture>
#include "tiny_ies.hpp"

// 照度计算点
struct IlluminancePoint {
    double x, y, z;
    double illuminance; // 照度(lux)
    /** 构造照度采样点，初始化所需成员与默认状态。 */
    IlluminancePoint() {}
    /** 构造照度采样点，初始化所需成员与默认状态。 */
    IlluminancePoint(double x_,double y_,double z_,double ill_):x(x_),y(y_),z(z_),illuminance(ill_) {}
};

class IESLoader
{
public:
    /** 构造IES 数据加载器，初始化所需成员与默认状态。 */
    TESTIES_API IESLoader();
    /** 析构IES 数据加载器，结束其生命周期及相关资源管理。 */
    TESTIES_API ~IESLoader();

    // 加载IES文件
    /** 从指定文件读取 IES 数据并解析至光源模型。 */
    bool loadFromFile(const QString& filename);

    // 获取光强分布数据
    /** 返回当前已加载的 IES 光源数据。 */
    const QVector<float>& getIESData() const { return iesData; }
    /** 获取垂直角序列。 */
    const QVector<float>& getVerticalAngles() const { return verticalAngles; }
    /** 获取水平角序列。 */
    const QVector<float>& getHorizontalAngles() const { return horizontalAngles; }

    // 创建OpenGL纹理
    /** 生成用于光强采样的 OpenGL 纹理。 */
    QOpenGLTexture* createTexture();
    /** 清除已加载的数据并重置缓存。 */
    TESTIES_API void clear();
    /** 根据加载的 IES 光度数据准备绘图数组。 */
    TESTIES_API void fillData();
    /** 扩展并补全不同对称类型下的光度采样数据。 */
    void fillData_extend();
    /** 加载指定路径的 IES 光度文件。 */
    TESTIES_API void loadIES(QString filename);
    /** 对 C 型光度数据进行插值并生成展开后的方向与光强向量。 */
    void getCIntensityVectorized(int numThetas = 181, int numPhis = 361);
    /** 查找目标方位角在采样角序列中的位置。 */
    int findPhiIndex(double targetPhi);
    /** 查找目标极角在采样角序列中的位置。 */
    int findThetaIndex(double targetTheta);
    /** 在指定区间生成等间距数值序列。 */
    std::vector<double> linspace(double start, double end, int num);
    /** 计算采样角对应的三维方向坐标。 */
    void get_coords();
    /** 将球面角度和半径转换成三维直角坐标。 */
    QVector3D polar_to_cartesian(double theta,double phi,double distance =1);
    /** 根据角度索引或角度位置获取光强值。 */
    double getCandelaValue(double vertical, double horizontal) ;
    /** 查找最接近目标值的采样索引。 */
    int findClosestIndex(const std::vector<double>& array, double value);

    /** 根据光强分布进行积分，计算总光通量。 */
    TESTIES_API double computeTotalFlux();
    // 计算函数
    /** 计算 XZ 平面上的照度采样矩阵。 */
    void calculateXZPlaneIlluminance();
    /** 计算 YZ 平面上的照度采样矩阵。 */
    void calculateYZPlaneIlluminance();
    /** 计算 XY 平面上的照度采样矩阵。 */
    void calculateXYPlaneIlluminance();
    /** 计算 XZ 平面上的照度采样矩阵。 */
    void calculateXZ_PlaneIlluminance();
    /** 计算 YZ 平面上的照度采样矩阵。 */
    void calculateYZ_PlaneIlluminance();
    /** 计算 XY 平面上的照度采样矩阵。 */
    void calculateXY_PlaneIlluminance();
    /** 计算指定空间点的照度。 */
    double calculateIlluminanceAtPoint(double x, double y, double z);
    /** 按该重载的方向及坐标条件计算指定点照度。 */
    double calculateIlluminanceAtPoint_(double x, double y, double z);
    //double interpolateCandela(double vertical, double horizontal);
    //double getCandelaValue(double vertical, double horizontal) const;
private:
    // 解析IES文件
    /** 解析 IES 文件并提取光源及光度参数。 */
    bool parseIESFile(const QString& filename);

public:
    // IES数据
    QVector<float> iesData;
    QVector<float> verticalAngles;
    QVector<float> horizontalAngles;

    tiny_ies<double>::light light;

    double m_thetas_size;
    double m_phis_size ;

    //181*361
    std::vector<std::vector<double>> newValues_all;
    std::vector<double> newThetas_all;
    std::vector<double> newPhis_all;

    //37*17
    std::vector<std::vector<double>> newValues;
    std::vector<double> newThetas;
    std::vector<double> newPhis;

    std::vector<double> newThetas_r1;
    std::vector<double> newPhis_r1;
    std::vector<double> r1;

    std::vector<double> newThetas_r2;
    std::vector<double> newPhis_r2;
    std::vector<double> r2;

    //std::vector<double> newThetas_r3;
    //std::vector<double> newPhis_r3;
    std::vector<double> r3;

    //std::vector<double> newThetas_r4;
    //std::vector<double> newPhis_r4;
    std::vector<double> r4;
    std::vector<double> tflat;
    std::vector<double> pflat;
    std::vector< QVector3D> coords;
    std::vector<double> intensity;



    double calculationWidth;
    double gridSpacing;
    double maxIlluminance;
    double minIlluminance;

    std::vector<double> illuminanceLevels;
    //std::vector<IsoluxCurve> isoluxCurves;
    std::vector<IlluminancePoint> illuminanceGrid;
    std::vector<std::vector<double>> illuminanceGriddata;

    double fixtureX;
    double fixtureY;
    double fixtureZ;
    int m_levelSize;
    bool m_bUseGrid;
    int m_numOfPoints;
};

#endif // IESLOADER_H