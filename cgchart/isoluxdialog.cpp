#include "isoluxdialog.h"
#include <utility>
#include "ui_isoluxdialog.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>
#include <algorithm>

// ============================================================
// ISOLuxPlot 实现（纯 OpenGL）
// ============================================================

/** 构造等照度绘图控件，初始化所需成员与默认状态。 */
ISOLuxPlot::ISOLuxPlot(std::shared_ptr<IESLoader> iesLoader, QWidget *parent)
	: QOpenGLWidget(parent)
    , m_iesLoader(std::move(iesLoader))
{
	setFocusPolicy(Qt::StrongFocus);
	buildColorTable();
	m_model.setToIdentity();
}

/** 析构等照度绘图控件，结束其生命周期及相关资源管理。 */
ISOLuxPlot::~ISOLuxPlot()
{
	if (context() && context()->isValid()) {
		makeCurrent();
		m_vao.destroy();
		m_vbo.destroy();
	}
}

/** 创建 OpenGL 上下文所需的着色器、缓存及绘制状态。 */
void ISOLuxPlot::initializeGL()
{
	initializeOpenGLFunctions();

	// 点着色器
	m_pointShader.addShaderFromSourceCode(QOpenGLShader::Vertex,
		"#version 330 core\n"
		"layout (location = 0) in vec3 aPos;\n"
		"layout (location = 1) in vec3 aColor;\n"
		"uniform mat4 mvp;\n"
		"out vec3 fragColor;\n"
		"void main() {\n"
		"    gl_Position = mvp * vec4(aPos, 1.0);\n"
		"    fragColor = aColor;\n"
		"}\n"
	);
	m_pointShader.addShaderFromSourceCode(QOpenGLShader::Fragment,
		"#version 330 core\n"
		"in vec3 fragColor;\n"
		"out vec4 outColor;\n"
		"void main() {\n"
		"    outColor = vec4(fragColor, 1.0);\n"
		"}\n"
	);
	m_pointShader.link();

	// 线着色器
	m_lineShader.addShaderFromSourceCode(QOpenGLShader::Vertex,
		"#version 330 core\n"
		"layout (location = 0) in vec3 aPos;\n"
		"uniform mat4 mvp;\n"
		"void main() {\n"
		"    gl_Position = mvp * vec4(aPos, 1.0);\n"
		"}\n"
	);
	m_lineShader.addShaderFromSourceCode(QOpenGLShader::Fragment,
		"#version 330 core\n"
		"uniform vec3 lineColor;\n"
		"out vec4 outColor;\n"
		"void main() {\n"
		"    outColor = vec4(lineColor, 1.0);\n"
		"}\n"
	);
	m_lineShader.link();

	m_vao.create();
	m_vbo.create();

	glEnable(GL_DEPTH_TEST);
	glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

	setViewToIsometric45();
}

/** 窗口尺寸发生改变时更新视口和投影。 */
void ISOLuxPlot::resizeGL(int w, int h)
{
    if (h <= 0) h = 1;
    QVector3D center(0, 0, 0);
    float sceneRadius = 5.0f;
    if (!m_pointData.isEmpty()) {
        QVector3D bmin = m_pointData[0].pos;
        QVector3D bmax = m_pointData[0].pos;
        for (const auto &p : m_pointData) {
            bmin.setX(std::min(bmin.x(), p.pos.x()));
            bmin.setY(std::min(bmin.y(), p.pos.y()));
            bmin.setZ(std::min(bmin.z(), p.pos.z()));
            bmax.setX(std::max(bmax.x(), p.pos.x()));
            bmax.setY(std::max(bmax.y(), p.pos.y()));
            bmax.setZ(std::max(bmax.z(), p.pos.z()));
        }
        center = (bmin + bmax) * 0.5f;
        sceneRadius = 1.0f;
        for (const auto &p : m_pointData)
            sceneRadius = std::max(sceneRadius, (p.pos - center).length());
    }

    const float aspect = static_cast<float>(w) / static_cast<float>(h);
    const float nearPlane = std::max(0.01f, sceneRadius * 0.01f);
    const float farPlane = std::max(100.0f, sceneRadius * 10.0f);
    m_projection.setToIdentity();
    const float fov = 45.0f / m_zoom;
    m_projection.perspective(fov, aspect, nearPlane, farPlane);
}

/** 根据当前渲染状态绘制场景及辅助图形。 */
void ISOLuxPlot::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (m_pointData.isEmpty()) {
        QPainter painter(this);
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "No data loaded");
        return;
    }

    const QMatrix4x4 mvp = m_projection * m_view * m_model;
    drawPoints(mvp); // filled, illuminance-colored surface

    // Cube-axis grid, contours and axes are annotations and should remain visible over the surface.
    glDisable(GL_DEPTH_TEST);
    if (m_gridVisible) drawGridLines(mvp);
    drawContourLines(mvp);
    if (m_axisVisible) drawAxes(mvp);
    glEnable(GL_DEPTH_TEST);
    drawColorBar();
}

// ---------- 颜色表 ----------
/** 按光强数值生成连续的颜色映射表。 */
void ISOLuxPlot::buildColorTable()
{
	m_colorTable.resize(256);
	for (int i = 0; i < 256; ++i) {
		double t = i / 255.0;
		double r, g, b;
		if (t < 0.25) {
			double lt = t / 0.25;
			r = 0.0; g = 0.5 * lt; b = 1.0 - 0.5 * lt;
		}
		else if (t < 0.5) {
			double lt = (t - 0.25) / 0.25;
			r = 0.0; g = 0.5 + 0.5 * lt; b = 0.5 - 0.5 * lt;
		}
		else if (t < 0.75) {
			double lt = (t - 0.5) / 0.25;
			r = 1.0 * lt; g = 1.0; b = 0.0;
		}
		else {
			double lt = (t - 0.75) / 0.25;
			r = 1.0; g = 1.0 - 0.5 * lt; b = 0.0;
		}
		m_colorTable[i] = QColor::fromRgbF(r, g, b);
	}
}

/** 根据数值及当前色标映射返回对应颜色。 */
QColor ISOLuxPlot::getColor(float value) const
{
	if (m_zMax == m_zMin) return m_colorTable[0];
	float t = (value - m_zMin) / (m_zMax - m_zMin);
	t = qBound(0.0f, t, 1.0f);
	int idx = static_cast<int>(t * 255);
	return m_colorTable[idx];
}

// ---------- 数据生成 ----------
/** 按当前光度数据和绘图参数生成场景数据。 */
void ISOLuxPlot::generateData(const QVector<QVector3D>& positions, const QVector<float>& intensities)
{
    m_pointData.clear();
    if (positions.isEmpty() || intensities.isEmpty()) {
        update();
        return;
    }

    m_zMin = *std::min_element(intensities.begin(), intensities.end());
    m_zMax = *std::max_element(intensities.begin(), intensities.end());
    if (m_zMax == m_zMin) m_zMax = m_zMin + 1.0f;
    m_levelCount = std::max(2, m_iesLoader->m_levelSize);

    const int count = std::min(positions.size(), intensities.size());
    m_pointData.resize(count);
    for (int i = 0; i < count; ++i) {
        m_pointData[i].pos = positions[i];
        m_pointData[i].intensity = intensities[i];
    }

    m_gridSize = static_cast<int>(std::sqrt(static_cast<double>(count)));
    if (m_gridSize * m_gridSize != count) m_gridSize = 0;
    buildGridLines();
    buildContourLines();
    setViewToIsometric45();
}

/** 生成平面参考网格的线段。 */
void ISOLuxPlot::buildGridLines()
{
	//m_gridLines.clear();
	//if (m_pointData.isEmpty()) return;

	//QVector3D bmin = m_pointData[0].pos;
	//QVector3D bmax = m_pointData[0].pos;
	//for (const auto &p : m_pointData) {
	//    bmin.setX(std::min(bmin.x(), p.pos.x()));
	//    bmin.setY(std::min(bmin.y(), p.pos.y()));
	//    bmin.setZ(std::min(bmin.z(), p.pos.z()));
	//    bmax.setX(std::max(bmax.x(), p.pos.x()));
	//    bmax.setY(std::max(bmax.y(), p.pos.y()));
	//    bmax.setZ(std::max(bmax.z(), p.pos.z()));
	//}
	//if (qFuzzyCompare(bmin.x(), bmax.x())) bmax.setX(bmin.x() + 1.0f);
	//if (qFuzzyCompare(bmin.y(), bmax.y())) bmax.setY(bmin.y() + 1.0f);
	//if (qFuzzyCompare(bmin.z(), bmax.z())) bmax.setZ(bmin.z() + 1.0f);

	//auto line = [&](const QVector3D &a, const QVector3D &b) {
	//    m_gridLines << a << b;
	//};

	//// Bounding-box edges.
	//const float x0=bmin.x(), x1=bmax.x(), y0=bmin.y(), y1=bmax.y(), z0=bmin.z(), z1=bmax.z();
	//line(QVector3D(x0,y0,z0), QVector3D(x1,y0,z0)); line(QVector3D(x0,y1,z0), QVector3D(x1,y1,z0));
	//line(QVector3D(x0,y0,z1), QVector3D(x1,y0,z1)); line(QVector3D(x0,y1,z1), QVector3D(x1,y1,z1));
	//line(QVector3D(x0,y0,z0), QVector3D(x0,y1,z0)); line(QVector3D(x1,y0,z0), QVector3D(x1,y1,z0));
	//line(QVector3D(x0,y0,z1), QVector3D(x0,y1,z1)); line(QVector3D(x1,y0,z1), QVector3D(x1,y1,z1));
	//line(QVector3D(x0,y0,z0), QVector3D(x0,y0,z1)); line(QVector3D(x1,y0,z0), QVector3D(x1,y0,z1));
	//line(QVector3D(x0,y1,z0), QVector3D(x0,y1,z1)); line(QVector3D(x1,y1,z0), QVector3D(x1,y1,z1));

	//// Approximate vtkCubeAxesActor grid lines on three box faces.
	//const int div = 5;
	//for (int i = 1; i < div; ++i) {
	//    const float t = i / static_cast<float>(div);
	//    const float x = x0 + (x1-x0)*t;
	//    const float y = y0 + (y1-y0)*t;
	//    const float z = z0 + (z1-z0)*t;
	//    // XY bottom face
	//    line(QVector3D(x,y0,z0), QVector3D(x,y1,z0));
	//    line(QVector3D(x0,y,z0), QVector3D(x1,y,z0));
	//    // XZ back face
	//    line(QVector3D(x,y1,z0), QVector3D(x,y1,z1));
	//    line(QVector3D(x0,y1,z), QVector3D(x1,y1,z));
	//    // YZ side face
	//    line(QVector3D(x1,y,z0), QVector3D(x1,y,z1));
	//    line(QVector3D(x1,y0,z), QVector3D(x1,y1,z));
	//}
	m_gridLines.clear();
	if (m_pointData.isEmpty()) return;

	float xMin = 1e9f, xMax = -1e9f;
	float yMin = 1e9f, yMax = -1e9f;

	for (const auto& p : m_pointData) {
		xMin = std::min(xMin, p.pos.x());
		xMax = std::max(xMax, p.pos.x());
		yMin = std::min(yMin, p.pos.y());
		yMax = std::max(yMax, p.pos.y());
	}

	auto niceStep = [](double v) {
		if (v <= 0.0) return 1.0;
		double e = std::floor(std::log10(v));
		double b = std::pow(10.0, e);
		double f = v / b;
		double n = f <= 1.0 ? 1.0 : f <= 2.0 ? 2.0 : f <= 5.0 ? 5.0 : 10.0;
		return n * b;
	};

	const int targetTicks = 6;

	// XY 使用同一个尺度，并保持正方形。
	double xyAbs = std::max({
		std::fabs((double)xMin), std::fabs((double)xMax),
		std::fabs((double)yMin), std::fabs((double)yMax)
		});

	double xyStep = niceStep((xyAbs * 2.0) / targetTicks);
	int xyHalfTicks = std::max(1, (int)std::ceil(xyAbs / xyStep));

	double axisMin = -xyHalfTicks * xyStep;
	double axisMax = xyHalfTicks * xyStep;
	double axisLength = axisMax - axisMin;

	// Z 的真实 range 和刻度独立计算。
	double zRealMin = std::min(0.0, (double)m_zMin);
	double zRealMax = m_zMax;

	double zStep = niceStep((zRealMax - zRealMin) / targetTicks);

	zRealMin = std::floor(zRealMin / zStep) * zStep;
	zRealMax = std::ceil(zRealMax / zStep) * zStep;

	if (zRealMax <= zRealMin)
		zRealMax = zRealMin + zStep;

	// Z 的显示高度与 XY 轴长度相同。
	double zDisplayMin = 0.0;
	double zDisplayMax = axisLength;
	double zScale = (zDisplayMax - zDisplayMin) / (zRealMax - zRealMin);

	auto mapZ = [&](double z) {
		return (float)(zDisplayMin + (z - zRealMin) * zScale);
	};

	// intensity 是真实照度，pos.z 改成显示坐标。
	for (auto& p : m_pointData)
		p.pos.setZ(mapZ(p.intensity));

	float x0 = (float)axisMin;
	float x1 = (float)axisMax;
	float y0 = (float)axisMin;
	float y1 = (float)axisMax;
	float z0 = (float)zDisplayMin;
	float z1 = (float)zDisplayMax;

	auto line = [&](float ax, float ay, float az,
		float bx, float by, float bz) {
			m_gridLines << QVector3D(ax, ay, az) << QVector3D(bx, by, bz);
	};

	// XY: z = 0
	for (double x = axisMin; x <= axisMax + xyStep * 0.01; x += xyStep)
		line((float)x, y0, z0, (float)x, y1, z0);

	for (double y = axisMin; y <= axisMax + xyStep * 0.01; y += xyStep)
		line(x0, (float)y, z0, x1, (float)y, z0);

	// XZ: y = yMin
	for (double x = axisMin; x <= axisMax + xyStep * 0.01; x += xyStep)
		line((float)x, y0, z0, (float)x, y0, z1);

	for (double z = zRealMin; z <= zRealMax + zStep * 0.01; z += zStep) {
		float dz = mapZ(z);
		line(x0, y0, dz, x1, y0, dz);
	}

	// YZ: x = xMin
	for (double y = axisMin; y <= axisMax + xyStep * 0.01; y += xyStep)
		line(x0, (float)y, z0, x0, (float)y, z1);

	for (double z = zRealMin; z <= zRealMax + zStep * 0.01; z += zStep) {
		float dz = mapZ(z);
		line(x0, y0, dz, x0, y1, dz);
	}
}

/** 根据照度栅格数据生成等照度线。 */
void ISOLuxPlot::buildContourLines()
{
	m_contourLines.clear();

	if (m_gridSize < 2 || m_pointData.isEmpty())
		return;

	// ------------------------------------------------------------
	// 1. 生成等值线级别
	//
	// 不直接取 min/max。
	// min/max 本身通常只会穿过极值点，容易生成退化小线段。
	// m_levelCount 表示实际希望看到的等值线数量。
	// ------------------------------------------------------------
	QVector<float> levels;

	if (m_levelCount > 1) {
		levels.reserve(m_levelCount);

		for (int i = 0; i < m_levelCount; ++i) {
			const float t =
				static_cast<float>(i + 1) /
				static_cast<float>(m_levelCount + 1);

			levels.append(m_zMin + t * (m_zMax - m_zMin));
		}
	}
	else {
		levels.append(0.5f * (m_zMin + m_zMax));
	}

	constexpr float EPS = 1.0e-7f;

	// ------------------------------------------------------------
	// 添加一条 GL_LINES 线段。
	// 过滤掉退化线段。
	// ------------------------------------------------------------
	auto addSegment = [&](const QVector3D& p0,
		const QVector3D& p1)
	{
		if ((p1 - p0).lengthSquared() <= EPS * EPS)
			return;

		m_contourLines.append(p0);
		m_contourLines.append(p1);
	};

	// ------------------------------------------------------------
	// 2. 对每一个 level 做标准 Marching Squares
	//
	// 单元顶点顺序：
	//
	//        0 -------- 1
	//        |          |
	//        |          |
	//        3 -------- 2
	//
	// 边：
	//   0 : 0 -> 1
	//   1 : 1 -> 2
	//   2 : 2 -> 3
	//   3 : 3 -> 0
	// ------------------------------------------------------------
	for (float level : levels) {

		for (int row = 0; row < m_gridSize - 1; ++row) {

			for (int col = 0; col < m_gridSize - 1; ++col) {

				const int idx[4] = {
					row * m_gridSize + col,
					row * m_gridSize + (col + 1),
					(row + 1) * m_gridSize + (col + 1),
					(row + 1) * m_gridSize + col
				};

				const float val[4] = {
					m_pointData[idx[0]].intensity,
					m_pointData[idx[1]].intensity,
					m_pointData[idx[2]].intensity,
					m_pointData[idx[3]].intensity
				};

				// 与 contours.cpp 的判断习惯保持一致：
				// 严格大于 level 才认为在等值线的一侧。
				const bool above[4] = {
					val[0] > level,
					val[1] > level,
					val[2] > level,
					val[3] > level
				};

				const int code =
					(above[0] ? 8 : 0) |
					(above[1] ? 4 : 0) |
					(above[2] ? 2 : 0) |
					(above[3] ? 1 : 0);

				// 整个 cell 都在同一侧，没有等值线。
				if (code == 0 || code == 15)
					continue;

				QVector3D edgePoint[4];
				bool crossed[4] = {
					false, false, false, false
				};

				// ------------------------------------------------
				// 计算一条边与等值线的交点。
				// 使用 intensity 做线性插值，但 position 整体插值，
				// 所以 x/y/z 都能与当前 surface 保持一致。
				// ------------------------------------------------
				auto interpolateEdge =
					[&](int edge, int a, int b)
				{
					if (above[a] == above[b])
						return;

					const float dv = val[b] - val[a];

					float t = 0.5f;

					if (std::fabs(dv) > EPS)
						t = (level - val[a]) / dv;

					t = qBound(0.0f, t, 1.0f);

					edgePoint[edge] =
						m_pointData[idx[a]].pos * (1.0f - t) +
						m_pointData[idx[b]].pos * t;

					crossed[edge] = true;
				};

				interpolateEdge(0, 0, 1); // top
				interpolateEdge(1, 1, 2); // right
				interpolateEdge(2, 2, 3); // bottom
				interpolateEdge(3, 3, 0); // left

				int crossCount = 0;
				for (int e = 0; e < 4; ++e) {
					if (crossed[e])
						++crossCount;
				}

				// ------------------------------------------------
				// 普通情况：
				// cell 中只有两个交点，直接连接。
				// ------------------------------------------------
				if (crossCount == 2) {

					int e0 = -1;
					int e1 = -1;

					for (int e = 0; e < 4; ++e) {
						if (!crossed[e])
							continue;

						if (e0 < 0)
							e0 = e;
						else {
							e1 = e;
							break;
						}
					}

					if (e0 >= 0 && e1 >= 0)
						addSegment(edgePoint[e0],
							edgePoint[e1]);

					continue;
				}

				// ------------------------------------------------
				// 3. 鞍点 / ambiguous case
				//
				// code == 5 或 code == 10 时四条边都会产生交点。
				//
				// 旧代码：
				//     0--1
				//     2--3
				//
				// 永远按一种方式连接，因此在 saddle 区域会出现
				// 错连、X 型、轮廓断裂等现象。
				//
				// contours.cpp 的核心做法：
				// 取 cell 中心值决定 topology。
				// ------------------------------------------------
				if (crossCount == 4 &&
					(code == 5 || code == 10)) {

					const float center =
						0.25f *
						(val[0] + val[1] +
							val[2] + val[3]);

					const bool centerAbove =
						center > level;

					/*
					 * edge:
					 *
					 *             0
					 *        +----------+
					 *        |          |
					 *      3 |          | 1
					 *        |          |
					 *        +----------+
					 *             2
					 *
					 *
					 * 两种连接方法：
					 *
					 * A:
					 *      0 - 1
					 *      2 - 3
					 *
					 * B:
					 *      0 - 3
					 *      1 - 2
					 */

					if (code == 10) {

						// 0、2 顶点在 high side
						if (centerAbove) {
							// 中心也在 high side：
							// high 区域连通，包围两个 low corner。
							addSegment(edgePoint[0],
								edgePoint[1]);

							addSegment(edgePoint[2],
								edgePoint[3]);
						}
						else {
							// high 区域不连通。
							addSegment(edgePoint[0],
								edgePoint[3]);

							addSegment(edgePoint[1],
								edgePoint[2]);
						}
					}
					else { // code == 5

						// 1、3 顶点在 high side
						if (centerAbove) {
							addSegment(edgePoint[0],
								edgePoint[3]);

							addSegment(edgePoint[1],
								edgePoint[2]);
						}
						else {
							addSegment(edgePoint[0],
								edgePoint[1]);

							addSegment(edgePoint[2],
								edgePoint[3]);
						}
					}

					continue;
				}

				// 理论上标准 Marching Squares 不应该进入这里。
				// 留一个容错处理，防止浮点边界数据导致异常。
				if (crossCount > 1) {

					int previous = -1;

					for (int e = 0; e < 4; ++e) {

						if (!crossed[e])
							continue;

						if (previous < 0) {
							previous = e;
						}
						else {
							addSegment(edgePoint[previous],
								edgePoint[e]);
							previous = -1;
						}
					}
				}
			}
		}
	}
}

// ---------- 绘制函数 ----------
/** 绘制光度或照度数据所对应的点、曲面或线框。 */
void ISOLuxPlot::drawPoints(const QMatrix4x4& mvp)
{
    if (m_pointData.isEmpty()) return;
    struct Vertex { QVector3D pos; QVector3D color; };
    QVector<Vertex> vertices;
    GLenum primitive = GL_POINTS;

    auto appendVertex = [&](int idx, float shade = 1.0f) {
        const QColor c = getColor(m_pointData[idx].intensity);
        QVector3D rgb(c.redF(), c.greenF(), c.blueF());
        rgb *= shade;
        rgb.setX(qBound(0.0f, rgb.x(), 1.0f));
        rgb.setY(qBound(0.0f, rgb.y(), 1.0f));
        rgb.setZ(qBound(0.0f, rgb.z(), 1.0f));
        vertices.push_back({ m_pointData[idx].pos, rgb });
    };

    if (m_gridSize > 1 && m_gridSize * m_gridSize == m_pointData.size()) {
        // Render the actual illuminance surface (not only GL_POINTS).
        primitive = GL_TRIANGLES;
        vertices.reserve((m_gridSize - 1) * (m_gridSize - 1) * 6);
        const QVector3D lightDir = QVector3D(0.35f, -0.45f, 1.0f).normalized();
        auto triangle = [&](int a, int b, int c) {
            const QVector3D pa = m_pointData[a].pos;
            const QVector3D pb = m_pointData[b].pos;
            const QVector3D pc = m_pointData[c].pos;
            QVector3D n = QVector3D::crossProduct(pb-pa, pc-pa);
            if (!qFuzzyIsNull(n.lengthSquared())) n.normalize();
            const float lambert = std::abs(QVector3D::dotProduct(n, lightDir));
            const float shade = 0.62f + 0.38f * lambert;
            appendVertex(a, shade); appendVertex(b, shade); appendVertex(c, shade);
        };
        for (int i = 0; i < m_gridSize - 1; ++i) {
            for (int j = 0; j < m_gridSize - 1; ++j) {
                const int i00 = i*m_gridSize+j;
                const int i01 = i00+1;
                const int i10 = (i+1)*m_gridSize+j;
                const int i11 = i10+1;
                triangle(i00, i01, i11);
                triangle(i00, i11, i10);
            }
        }
    }
    else {
        vertices.reserve(m_pointData.size());
        for (int i = 0; i < m_pointData.size(); ++i) appendVertex(i);
    }

    m_pointShader.bind();
    m_pointShader.setUniformValue("mvp", mvp);
    m_vao.bind();
    m_vbo.bind();
    m_vbo.allocate(vertices.constData(), vertices.size() * static_cast<int>(sizeof(Vertex)));
    m_pointShader.enableAttributeArray(0);
    m_pointShader.setAttributeBuffer(0, GL_FLOAT, 0, 3, sizeof(Vertex));
    m_pointShader.enableAttributeArray(1);
    m_pointShader.setAttributeBuffer(1, GL_FLOAT, offsetof(Vertex, color), 3, sizeof(Vertex));
    if (primitive == GL_POINTS) glPointSize(3.0f);
    glDrawArrays(primitive, 0, vertices.size());
    m_vbo.release();
    m_vao.release();
    m_pointShader.release();
}

/** 绘制平面参考网格。 */
void ISOLuxPlot::drawGridLines(const QMatrix4x4& mvp)
{
    if (m_gridLines.isEmpty()) return;
    m_lineShader.bind();
    m_lineShader.setUniformValue("mvp", mvp);
    m_lineShader.setUniformValue("lineColor", QVector3D(0.58f, 0.58f, 0.62f));
    m_vao.bind();
    m_vbo.bind();
    m_vbo.allocate(m_gridLines.constData(), m_gridLines.size() * static_cast<int>(sizeof(QVector3D)));
    m_lineShader.enableAttributeArray(0);
    m_lineShader.setAttributeBuffer(0, GL_FLOAT, 0, 3, sizeof(QVector3D));
    glLineWidth(1.0f);
    glDrawArrays(GL_LINES, 0, m_gridLines.size());
    m_vbo.release();
    m_vao.release();
    m_lineShader.release();
}

/** 绘制计算得到的等照度线。 */
void ISOLuxPlot::drawContourLines(const QMatrix4x4& mvp)
{
	if (m_contourLines.isEmpty()) return;

	m_lineShader.bind();
	m_lineShader.setUniformValue("mvp", mvp);
	m_lineShader.setUniformValue("lineColor", QVector3D(0.0f, 0.0f, 0.0f));

	m_vao.bind();
	m_vbo.bind();
	m_vbo.allocate(m_contourLines.data(), m_contourLines.size() * sizeof(QVector3D));

	m_lineShader.enableAttributeArray(0);
	m_lineShader.setAttributeBuffer(0, GL_FLOAT, 0, 3, sizeof(QVector3D));

	glLineWidth(2.0f);
	glDrawArrays(GL_LINES, 0, m_contourLines.size());

	m_vbo.release();
	m_vao.release();
	m_lineShader.release();
}

/** 绘制坐标轴及辅助参考线。 */
void ISOLuxPlot::drawAxes(const QMatrix4x4& mvp)
{
	//if (m_pointData.isEmpty()) return;
	//QVector3D bmin = m_pointData[0].pos;
	//QVector3D bmax = m_pointData[0].pos;
	//for (const auto &p : m_pointData) {
	//    bmin.setX(std::min(bmin.x(), p.pos.x()));
	//    bmin.setY(std::min(bmin.y(), p.pos.y()));
	//    bmin.setZ(std::min(bmin.z(), p.pos.z()));
	//    bmax.setX(std::max(bmax.x(), p.pos.x()));
	//    bmax.setY(std::max(bmax.y(), p.pos.y()));
	//    bmax.setZ(std::max(bmax.z(), p.pos.z()));
	//}
	//const float span = std::max({bmax.x()-bmin.x(), bmax.y()-bmin.y(), bmax.z()-bmin.z(), 1.0f});
	//const float tickLen = span * 0.025f;
	//const QVector3D o(bmin.x(), bmin.y(), bmin.z());
	//const QVector3D xEnd(bmax.x(), bmin.y(), bmin.z());
	//const QVector3D yEnd(bmin.x(), bmax.y(), bmin.z());
	//const QVector3D zEnd(bmin.x(), bmin.y(), bmax.z());

	//QVector<QVector3D> xLines, yLines, zLines;
	//xLines << o << xEnd;
	//yLines << o << yEnd;
	//zLines << o << zEnd;
	//const int ticks = 5;
	//for (int i = 0; i <= ticks; ++i) {
	//    const float t = i / static_cast<float>(ticks);
	//    const float x = bmin.x() + (bmax.x()-bmin.x())*t;
	//    const float y = bmin.y() + (bmax.y()-bmin.y())*t;
	//    const float z = bmin.z() + (bmax.z()-bmin.z())*t;
	//    xLines << QVector3D(x,bmin.y(),bmin.z()) << QVector3D(x,bmin.y()+tickLen,bmin.z());
	//    yLines << QVector3D(bmin.x(),y,bmin.z()) << QVector3D(bmin.x()+tickLen,y,bmin.z());
	//    zLines << QVector3D(bmin.x(),bmin.y(),z) << QVector3D(bmin.x()+tickLen,bmin.y(),z);
	//}
	//auto draw = [&](const QVector<QVector3D> &lines, const QVector3D &color) {
	//    m_lineShader.bind();
	//    m_lineShader.setUniformValue("mvp", mvp);
	//    m_lineShader.setUniformValue("lineColor", color);
	//    m_vao.bind();
	//    m_vbo.bind();
	//    m_vbo.allocate(lines.constData(), lines.size() * static_cast<int>(sizeof(QVector3D)));
	//    m_lineShader.enableAttributeArray(0);
	//    m_lineShader.setAttributeBuffer(0, GL_FLOAT, 0, 3, sizeof(QVector3D));
	//    glLineWidth(2.0f);
	//    glDrawArrays(GL_LINES, 0, lines.size());
	//    m_vbo.release(); m_vao.release(); m_lineShader.release();
	//};
	//draw(xLines, QVector3D(1,0,0));
	//draw(yLines, QVector3D(0,1,0));
	//draw(zLines, QVector3D(0,0,1));

	//auto project = [&](const QVector3D &p, QPointF &screen) -> bool {
	//    const QVector4D clip = mvp * QVector4D(p, 1.0f);
	//    if (std::abs(clip.w()) < 1e-6f || clip.w() <= 0.0f) return false;
	//    const float nx = clip.x()/clip.w(), ny = clip.y()/clip.w(), nz = clip.z()/clip.w();
	//    if (nz < -1.2f || nz > 1.2f) return false;
	//    screen = QPointF((nx*0.5f+0.5f)*width(), (1.0f-(ny*0.5f+0.5f))*height());
	//    return true;
	//};
	//QPainter painter(this);
	//painter.setRenderHint(QPainter::TextAntialiasing);
	//struct AxisLabel { QVector3D end; QColor color; const char *name; } al[3] = {
	//    {xEnd, Qt::red, "X"}, {yEnd, Qt::green, "Y"}, {zEnd, Qt::blue, "Z"}
	//};
	//for (const auto &a : al) {
	//    QPointF pt;
	//    painter.setPen(a.color);
	//    if (project(a.end, pt)) painter.drawText(pt + QPointF(5,-5), a.name);
	//}
	//for (int i = 0; i <= ticks; ++i) {
	//    const float t = i / static_cast<float>(ticks);
	//    const float xv = bmin.x() + (bmax.x()-bmin.x())*t;
	//    const float yv = bmin.y() + (bmax.y()-bmin.y())*t;
	//    const float zv = m_zMin + (m_zMax-m_zMin)*t;
	//    QPointF pt;
	//    painter.setPen(Qt::red);
	//    if (project(QVector3D(xv,bmin.y(),bmin.z()), pt)) painter.drawText(pt+QPointF(2,12), QString::number(xv,'g',4));
	//    painter.setPen(Qt::green);
	//    if (project(QVector3D(bmin.x(),yv,bmin.z()), pt)) painter.drawText(pt+QPointF(2,12), QString::number(yv,'g',4));
	//    painter.setPen(Qt::blue);
	//    const float zp = bmin.z() + (bmax.z()-bmin.z())*t;
	//    if (project(QVector3D(bmin.x(),bmin.y(),zp), pt)) painter.drawText(pt+QPointF(4,0), QString::number(zv,'g',4));
	//}
	if (m_pointData.isEmpty()) return;

	float xMin = 1e9f, xMax = -1e9f;
	float yMin = 1e9f, yMax = -1e9f;

	for (const auto& p : m_pointData) {
		xMin = std::min(xMin, p.pos.x());
		xMax = std::max(xMax, p.pos.x());
		yMin = std::min(yMin, p.pos.y());
		yMax = std::max(yMax, p.pos.y());
	}

	auto niceStep = [](double v) {
		if (v <= 0.0) return 1.0;
		double e = std::floor(std::log10(v));
		double b = std::pow(10.0, e);
		double f = v / b;
		double n = f <= 1.0 ? 1.0 : f <= 2.0 ? 2.0 : f <= 5.0 ? 5.0 : 10.0;
		return n * b;
	};

	const int targetTicks = 6;

	double xyAbs = std::max({
		std::fabs((double)xMin), std::fabs((double)xMax),
		std::fabs((double)yMin), std::fabs((double)yMax)
		});

	double xyStep = niceStep((xyAbs * 2.0) / targetTicks);
	int xyHalfTicks = std::max(1, (int)std::ceil(xyAbs / xyStep));

	double axisMin = -xyHalfTicks * xyStep;
	double axisMax = xyHalfTicks * xyStep;
	double axisLength = axisMax - axisMin;

	double zRealMin = std::min(0.0, (double)m_zMin);
	double zRealMax = m_zMax;
	double zStep = niceStep((zRealMax - zRealMin) / targetTicks);

	zRealMin = std::floor(zRealMin / zStep) * zStep;
	zRealMax = std::ceil(zRealMax / zStep) * zStep;

	if (zRealMax <= zRealMin)
		zRealMax = zRealMin + zStep;

	double zScale = axisLength / (zRealMax - zRealMin);

	auto mapZ = [&](double z) {
		return (float)((z - zRealMin) * zScale);
	};

	float x0 = (float)axisMin;
	float x1 = (float)axisMax;
	float y0 = (float)axisMin;
	float y1 = (float)axisMax;
	float z0 = 0.0f;
	float z1 = (float)axisLength;
	float tick = (float)(axisLength * 0.018);

	QVector<QVector3D> axis[3], ticks[3];

	axis[0] << QVector3D(x0, y0, z0) << QVector3D(x1, y0, z0);
	axis[1] << QVector3D(x0, y0, z0) << QVector3D(x0, y1, z0);
	axis[2] << QVector3D(x0, y0, z0) << QVector3D(x0, y0, z1);

	for (double x = axisMin; x <= axisMax + xyStep * 0.01; x += xyStep)
		ticks[0] << QVector3D((float)x, y0, z0)
		<< QVector3D((float)x, y0 - tick, z0);

	for (double y = axisMin; y <= axisMax + xyStep * 0.01; y += xyStep)
		ticks[1] << QVector3D(x0, (float)y, z0)
		<< QVector3D(x0 - tick, (float)y, z0);

	for (double z = zRealMin; z <= zRealMax + zStep * 0.01; z += zStep) {
		float dz = mapZ(z);
		ticks[2] << QVector3D(x0, y0, dz)
			<< QVector3D(x0 - tick, y0, dz);
	}

	QVector3D colors[3] = {
		QVector3D(1.0f, 0.2f, 0.2f),
		QVector3D(0.2f, 1.0f, 0.2f),
		QVector3D(0.2f, 0.5f, 1.0f)
	};

	m_lineShader.bind();
	m_lineShader.setUniformValue("mvp", mvp);
	m_vao.bind();
	m_vbo.bind();
	glLineWidth(2.0f);

	for (int i = 0; i < 3; ++i) {
		m_lineShader.setUniformValue("lineColor", colors[i]);

		m_vbo.allocate(axis[i].data(), axis[i].size() * sizeof(QVector3D));
		m_lineShader.enableAttributeArray(0);
		m_lineShader.setAttributeBuffer(0, GL_FLOAT, 0, 3, sizeof(QVector3D));
		glDrawArrays(GL_LINES, 0, axis[i].size());

		m_vbo.allocate(ticks[i].data(), ticks[i].size() * sizeof(QVector3D));
		m_lineShader.setAttributeBuffer(0, GL_FLOAT, 0, 3, sizeof(QVector3D));
		glDrawArrays(GL_LINES, 0, ticks[i].size());
	}

	m_vbo.release();
	m_vao.release();
	m_lineShader.release();

	auto project = [&](const QVector3D& p, QPointF& out) {
		QVector4D v = mvp * QVector4D(p, 1.0f);
		if (v.w() <= 0.0001f) return false;

		float nx = v.x() / v.w();
		float ny = v.y() / v.w();

		out.setX((nx * 0.5f + 0.5f) * width());
		out.setY((1.0f - (ny * 0.5f + 0.5f)) * height());
		return true;
	};

	auto decimals = [](double step) {
		if (step >= 1.0) return 0;
		return std::min(5, std::max(0,
			(int)std::ceil(-std::log10(step))));
	};

	int xyDec = decimals(xyStep);
	int zDec = decimals(zStep);

	QPainter painter(this);
	painter.setRenderHint(QPainter::TextAntialiasing);
	QFont font = painter.font();
	font.setPointSize(9);
	painter.setFont(font);

	QPointF pt;

	painter.setPen(QColor(255, 80, 80));
	for (double x = axisMin; x <= axisMax + xyStep * 0.01; x += xyStep) {
		if (!project(QVector3D((float)x, y0 - tick * 1.5f, z0), pt)) continue;
		QString s = QString::number(std::fabs(x) < 1e-9 ? 0.0 : x, 'f', xyDec);
		int w = painter.fontMetrics().horizontalAdvance(s);
		painter.drawText(pt + QPointF(-w * 0.5, 12), s);
	}

	painter.setPen(QColor(80, 255, 80));
	for (double y = axisMin; y <= axisMax + xyStep * 0.01; y += xyStep) {
		if (!project(QVector3D(x0 - tick * 1.5f, (float)y, z0), pt)) continue;
		QString s = QString::number(std::fabs(y) < 1e-9 ? 0.0 : y, 'f', xyDec);
		int w = painter.fontMetrics().horizontalAdvance(s);
		painter.drawText(pt + QPointF(-w - 3, 4), s);
	}

	painter.setPen(QColor(80, 140, 255));
	for (double z = zRealMin; z <= zRealMax + zStep * 0.01; z += zStep) {
		float dz = mapZ(z);
		if (!project(QVector3D(x0 - tick * 1.5f, y0, dz), pt)) continue;
		QString s = QString::number(std::fabs(z) < 1e-9 ? 0.0 : z, 'f', zDec);
		int w = painter.fontMetrics().horizontalAdvance(s);
		painter.drawText(pt + QPointF(-w - 3, 4), s);
	}
}

/** 绘制与当前颜色范围对应的色标与刻度。 */
void ISOLuxPlot::drawColorBar()
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const int barX = width() - 62;
    const int barY = 55;
    const int barW = 24;
    const int barH = std::max(80, height() - 120);

    QLinearGradient grad(barX, barY, barX, barY + barH);
    for (int i = 0; i < 256; ++i)
        grad.setColorAt(1.0 - i / 255.0, m_colorTable[i]);
    painter.fillRect(barX, barY, barW, barH, grad);
    painter.setPen(Qt::white);
    painter.drawRect(barX, barY, barW, barH);
    painter.drawText(barX - 18, barY - 10, "Light Intensity");

    const int labels = qBound(2, m_levelCount, 12);
    for (int i = 0; i < labels; ++i) {
        const float t = i / static_cast<float>(labels - 1);
        const float value = m_zMax - (m_zMax - m_zMin) * t;
        const int y = barY + static_cast<int>(barH * t);
        painter.drawLine(barX + barW, y, barX + barW + 4, y);
        painter.drawText(barX - 52, y + 4, QString::number(value, 'g', 5));
    }
}

// ---------- 更新接口 ----------
/** 更新 XY 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESXY(double distance, double halfmap)
{
	if (m_iesLoader->light.candela.size() < 1) return;
	m_iesLoader->fixtureX = 0;
	m_iesLoader->fixtureY = 0;
	m_iesLoader->fixtureZ = distance;
	m_halfMap = halfmap;
	m_iesLoader->calculationWidth = halfmap * 2;
	m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
	double halfWidth = m_iesLoader->calculationWidth / 2.0;
	int gridSize = static_cast<int>(m_iesLoader->calculationWidth / m_iesLoader->gridSpacing);
	if (gridSize < 1) gridSize = 1;

	QVector<QVector3D> positions;
	QVector<float> intensities;
	positions.reserve(gridSize * gridSize);
	intensities.reserve(gridSize * gridSize);

	for (int i = 0; i < gridSize; ++i) {
		double x = -halfWidth + i * m_iesLoader->gridSpacing;
		for (int j = 0; j < gridSize; ++j) {
			double y = -halfWidth + j * m_iesLoader->gridSpacing;
			float intensity = m_iesLoader->calculateIlluminanceAtPoint(x, y, 0);
			positions.append(QVector3D(x, y, intensity));
			intensities.append(intensity);
		}
	}
	generateData(positions, intensities);
}

/** 更新 YZ 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESYZ(double distance, double halfmap)
{
	if (m_iesLoader->light.candela.size() < 1) return;
	m_iesLoader->fixtureX = distance;
	m_iesLoader->fixtureY = 0;
	m_iesLoader->fixtureZ = 0;
	m_halfMap = halfmap;
	m_iesLoader->calculationWidth = halfmap * 2;
	m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
	double halfWidth = m_iesLoader->calculationWidth / 2.0;
	int gridSize = static_cast<int>(m_iesLoader->calculationWidth / m_iesLoader->gridSpacing);
	if (gridSize < 1) gridSize = 1;

	QVector<QVector3D> positions;
	QVector<float> intensities;
	positions.reserve(gridSize * gridSize);
	intensities.reserve(gridSize * gridSize);

	for (int i = 0; i < gridSize; ++i) {
		double y = -halfWidth + i * m_iesLoader->gridSpacing;
		for (int j = 0; j < gridSize; ++j) {
			double z = -halfWidth + j * m_iesLoader->gridSpacing;
			float intensity = m_iesLoader->calculateIlluminanceAtPoint(0, y, z);
			positions.append(QVector3D(y, z, intensity));
			intensities.append(intensity);
		}
	}
	generateData(positions, intensities);
}

/** 更新 XZ 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESXZ(double distance, double halfmap)
{
	if (m_iesLoader->light.candela.size() < 1) return;
	m_iesLoader->fixtureX = 0;
	m_iesLoader->fixtureY = distance;
	m_iesLoader->fixtureZ = 0;
	m_halfMap = halfmap;
	m_iesLoader->calculationWidth = halfmap * 2;
	m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
	double halfWidth = m_iesLoader->calculationWidth / 2.0;
	int gridSize = static_cast<int>(m_iesLoader->calculationWidth / m_iesLoader->gridSpacing);
	if (gridSize < 1) gridSize = 1;

	QVector<QVector3D> positions;
	QVector<float> intensities;
	positions.reserve(gridSize * gridSize);
	intensities.reserve(gridSize * gridSize);

	for (int i = 0; i < gridSize; ++i) {
		double x = -halfWidth + i * m_iesLoader->gridSpacing;
		for (int j = 0; j < gridSize; ++j) {
			double z = -halfWidth + j * m_iesLoader->gridSpacing;
			float intensity = m_iesLoader->calculateIlluminanceAtPoint(x, 0, z);
			positions.append(QVector3D(x, z, intensity));
			intensities.append(intensity);
		}
	}
	generateData(positions, intensities);
}

// 带下划线的版本（负方向）
/** 更新 XY 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESXY_(double distance, double halfmap)
{
	if (m_iesLoader->light.candela.size() < 1) return;
	m_iesLoader->fixtureX = 0;
	m_iesLoader->fixtureY = 0;
	m_iesLoader->fixtureZ = distance;
	m_halfMap = halfmap;
	m_iesLoader->calculationWidth = halfmap * 2;
	m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
	double halfWidth = m_iesLoader->calculationWidth / 2.0;
	int gridSize = static_cast<int>(m_iesLoader->calculationWidth / m_iesLoader->gridSpacing);
	if (gridSize < 1) gridSize = 1;

	QVector<QVector3D> positions;
	QVector<float> intensities;
	positions.reserve(gridSize * gridSize);
	intensities.reserve(gridSize * gridSize);

	for (int i = 0; i < gridSize; ++i) {
		double x = -halfWidth + i * m_iesLoader->gridSpacing;
		for (int j = 0; j < gridSize; ++j) {
			double y = -halfWidth + j * m_iesLoader->gridSpacing;
			float intensity = m_iesLoader->calculateIlluminanceAtPoint_(x, y, 0);
			positions.append(QVector3D(x, y, intensity));
			intensities.append(intensity);
		}
	}
	generateData(positions, intensities);
}

/** 更新 YZ 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESYZ_(double distance, double halfmap)
{
	if (m_iesLoader->light.candela.size() < 1) return;
	m_iesLoader->fixtureX = distance;
	m_iesLoader->fixtureY = 0;
	m_iesLoader->fixtureZ = 0;
	m_halfMap = halfmap;
	m_iesLoader->calculationWidth = halfmap * 2;
	m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
	double halfWidth = m_iesLoader->calculationWidth / 2.0;
	int gridSize = static_cast<int>(m_iesLoader->calculationWidth / m_iesLoader->gridSpacing);
	if (gridSize < 1) gridSize = 1;

	QVector<QVector3D> positions;
	QVector<float> intensities;
	positions.reserve(gridSize * gridSize);
	intensities.reserve(gridSize * gridSize);

	for (int i = 0; i < gridSize; ++i) {
		double y = -halfWidth + i * m_iesLoader->gridSpacing;
		for (int j = 0; j < gridSize; ++j) {
			double z = -halfWidth + j * m_iesLoader->gridSpacing;
			float intensity = m_iesLoader->calculateIlluminanceAtPoint_(0, y, z);
			positions.append(QVector3D(y, z, intensity));
			intensities.append(intensity);
		}
	}
	generateData(positions, intensities);
}

/** 更新 XZ 平面对应的等照度或光度图数据。 */
void ISOLuxPlot::updateIESXZ_(double distance, double halfmap)
{
	if (m_iesLoader->light.candela.size() < 1) return;
	m_iesLoader->fixtureX = 0;
	m_iesLoader->fixtureY = distance;
	m_iesLoader->fixtureZ = 0;
	m_halfMap = halfmap;
	m_iesLoader->calculationWidth = halfmap * 2;
	m_iesLoader->gridSpacing = m_iesLoader->calculationWidth / m_iesLoader->m_numOfPoints;
	double halfWidth = m_iesLoader->calculationWidth / 2.0;
	int gridSize = static_cast<int>(m_iesLoader->calculationWidth / m_iesLoader->gridSpacing);
	if (gridSize < 1) gridSize = 1;

	QVector<QVector3D> positions;
	QVector<float> intensities;
	positions.reserve(gridSize * gridSize);
	intensities.reserve(gridSize * gridSize);

	for (int i = 0; i < gridSize; ++i) {
		double x = -halfWidth + i * m_iesLoader->gridSpacing;
		for (int j = 0; j < gridSize; ++j) {
			double z = -halfWidth + j * m_iesLoader->gridSpacing;
			float intensity = m_iesLoader->calculateIlluminanceAtPoint_(x, 0, z);
			positions.append(QVector3D(x, z, intensity));
			intensities.append(intensity);
		}
	}
	generateData(positions, intensities);
}

/** 销毁当前绘图项并清除关联的数据。 */
void ISOLuxPlot::clearPoints()
{
	m_pointData.clear();
	m_gridLines.clear();
	m_contourLines.clear();
	update();
}

/** 显示或隐藏场景坐标轴。 */
void ISOLuxPlot::setAxisVisibility(bool visible)
{
	m_axisVisible = visible;
	update();
}

/** 显示或隐藏场景参考网格。 */
void ISOLuxPlot::setGridVisibility(bool visible)
{
	m_gridVisible = visible;
	update();
}

/** 将三维视图恢复为预设等轴测观察方向。 */
void ISOLuxPlot::setViewToIsometric45()
{
    QVector3D center(0, 0, 0);
    float sceneRadius = 5.0f;
    if (!m_pointData.isEmpty()) {
        QVector3D bmin = m_pointData[0].pos;
        QVector3D bmax = m_pointData[0].pos;
        for (const auto &p : m_pointData) {
            bmin.setX(std::min(bmin.x(), p.pos.x()));
            bmin.setY(std::min(bmin.y(), p.pos.y()));
            bmin.setZ(std::min(bmin.z(), p.pos.z()));
            bmax.setX(std::max(bmax.x(), p.pos.x()));
            bmax.setY(std::max(bmax.y(), p.pos.y()));
            bmax.setZ(std::max(bmax.z(), p.pos.z()));
        }
        center = (bmin + bmax) * 0.5f;
        sceneRadius = 1.0f;
        for (const auto &p : m_pointData)
            sceneRadius = std::max(sceneRadius, (p.pos - center).length());
    }
    QVector3D dir(1,1,1);
    dir.normalize();
    m_view.setToIdentity();
    m_view.lookAt(center + dir * (sceneRadius * 3.0f), center, QVector3D(0,0,1));
    m_rotX = 0.0f;
    m_rotY = 0.0f;
    resizeGL(width(), height());
    update();
}

// ---------- 鼠标交互 ----------
/** 处理鼠标按下，记录交互起点或拾取位置。 */
void ISOLuxPlot::mousePressEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton) {
		m_isDragging = true;
		m_lastMousePos = event->localPos();
		setCursor(Qt::ClosedHandCursor);
	}
	QOpenGLWidget::mousePressEvent(event);
}

/** 处理鼠标移动，更新拖动、平移或拾取状态。 */
void ISOLuxPlot::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isDragging) {
        QPointF delta = event->localPos() - m_lastMousePos;
        float sensitivity = 0.005f;
        m_rotY += delta.x() * sensitivity;
        m_rotX += delta.y() * sensitivity;
        m_rotX = qBound(-1.5f, m_rotX, 1.5f);
        m_lastMousePos = event->localPos();

        QVector3D center(0,0,0);
        float sceneRadius = 5.0f;
        if (!m_pointData.isEmpty()) {
            QVector3D bmin=m_pointData[0].pos, bmax=m_pointData[0].pos;
            for (const auto &p : m_pointData) {
                bmin.setX(std::min(bmin.x(),p.pos.x())); bmax.setX(std::max(bmax.x(),p.pos.x()));
                bmin.setY(std::min(bmin.y(),p.pos.y())); bmax.setY(std::max(bmax.y(),p.pos.y()));
                bmin.setZ(std::min(bmin.z(),p.pos.z())); bmax.setZ(std::max(bmax.z(),p.pos.z()));
            }
            center=(bmin+bmax)*0.5f;
            sceneRadius=1.0f;
            for (const auto &p:m_pointData) sceneRadius=std::max(sceneRadius,(p.pos-center).length());
        }
        QMatrix4x4 rotation;
        rotation.rotate(m_rotX*180.0f/M_PI,1,0,0);
        rotation.rotate(m_rotY*180.0f/M_PI,0,0,1);
        QVector3D base(1,1,1); base.normalize();
        const QVector3D eye=center+rotation.map(base*(sceneRadius*3.0f));
        m_view.setToIdentity();
        m_view.lookAt(eye,center,QVector3D(0,0,1));
        update();
    }
    QOpenGLWidget::mouseMoveEvent(event);
}

/** 处理鼠标释放，结束拖动或点击操作。 */
void ISOLuxPlot::mouseReleaseEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton) {
		m_isDragging = false;
		setCursor(Qt::ArrowCursor);
	}
	QOpenGLWidget::mouseReleaseEvent(event);
}

/** 响应鼠标滚轮，调整当前视图的缩放。 */
void ISOLuxPlot::wheelEvent(QWheelEvent *event)
{
    const float delta = event->angleDelta().y() / 120.0f;
    // Reverse the old behavior: wheel-up zooms in, wheel-down zooms out.
    m_zoom = qBound(0.3f, m_zoom * (1.0f + delta * 0.1f), 5.0f);
    resizeGL(width(), height());
    update();
    event->accept();
}

// ============================================================
// ISOLuxDialog 实现（基本不变，仅 m_3dplot 类型已更新）
// ============================================================

/** 构造等照度图对话框，初始化所需成员与默认状态。 */
ISOLuxDialog::ISOLuxDialog(std::shared_ptr<IESLoader> iesLoader, QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::ISOLuxDialog)
    , m_iesLoader(std::move(iesLoader))
{
	ui->setupUi(this);

	m_isoWidget = new IESIsoWidget(m_iesLoader, ui->iso2d);
	QHBoxLayout* hLayout = new QHBoxLayout();
	ui->iso2d->setLayout(hLayout);
	hLayout->addWidget(m_isoWidget);

	m_3dplot = new ISOLuxPlot(m_iesLoader, ui->iso3d);   // 现在使用纯 OpenGL 类
	QHBoxLayout* hLayout3d = new QHBoxLayout();
	ui->iso3d->setLayout(hLayout3d);
	hLayout3d->addWidget(m_3dplot);

	ui->spinLevels->setValue(5);
	ui->spinDistance->setValue(5);
	ui->spinHalfMapWidth->setValue(10);
	ui->rbUnit0->setChecked(true);
	ui->spinNbOfPoints->setValue(61);
	ui->rb2D->setChecked(true);

	ui->spinLevels->setFocusPolicy(Qt::NoFocus);
	ui->spinNbOfPoints->setFocusPolicy(Qt::NoFocus);
	Qt::WindowFlags flags = Qt::Dialog;
	flags |= Qt::WindowMinMaxButtonsHint;
	flags |= Qt::WindowCloseButtonHint;
	setWindowFlags(flags);
	m_m2feet = 3.2808399;
}

/** 析构等照度图对话框，结束其生命周期及相关资源管理。 */
ISOLuxDialog::~ISOLuxDialog()
{
	if (m_3dplot) {
		delete m_3dplot;
		m_3dplot = nullptr;
	}
	delete ui;
}

/** 重新加载 IES 数据并刷新当前光度图。 */
void ISOLuxDialog::updateIES()
{
	on_cmbPlane_currentIndexChanged(ui->cmbPlane->currentIndex());
}

// 其余槽函数保持不变，沿用原代码
/** 响应绘图半宽变化并重新计算图形。 */
void ISOLuxDialog::on_spinHalfMapWidth_valueChanged(int) { updateIES(); }
/** 响应等照度级数变化并重新计算图形。 */
void ISOLuxDialog::on_spinLevels_valueChanged(int) { updateIES(); }
/** 响应光源距离变化并重新计算图形。 */
void ISOLuxDialog::on_spinDistance_valueChanged(int) { updateIES(); }
/** 响应采样点数变化并重新计算图形。 */
void ISOLuxDialog::on_spinNbOfPoints_valueChanged(int) { updateIES(); }
/** 响应 网格 的显示状态变化。 */
void ISOLuxDialog::on_chkGrid_stateChanged(int value)
{
    m_iesLoader->m_bUseGrid = (value != 0);
    if (m_3dplot) m_3dplot->setGridVisibility(value != 0);
    updateIES();
}

/** 响应切平面选择变化并刷新显示。 */
void ISOLuxDialog::on_cmbPlane_currentIndexChanged(int plane)
{
	bool is2D = ui->rb2D->isChecked();
	double distance = ui->spinDistance->value();
	double halfMap = ui->spinHalfMapWidth->value();

	m_iesLoader->m_levelSize = ui->spinLevels->value();
	m_iesLoader->m_numOfPoints = ui->spinNbOfPoints->value();

	switch (plane) {
	case ePlaneX:
		if (is2D) m_isoWidget->updateIESYZ(distance, halfMap);
		else m_3dplot->updateIESYZ(distance, halfMap);
		break;
	case ePlaneY:
		if (is2D) m_isoWidget->updateIESXZ(distance, halfMap);
		else m_3dplot->updateIESXZ(distance, halfMap);
		break;
	case ePlaneZ:
		if (is2D) m_isoWidget->updateIESXY(distance, halfMap);
		else m_3dplot->updateIESXY(distance, halfMap);
		break;
	case ePlaneX_:
		if (is2D) m_isoWidget->updateIESYZ_(distance, halfMap);
		else m_3dplot->updateIESYZ_(distance, halfMap);
		break;
	case ePlaneY_:
		if (is2D) m_isoWidget->updateIESXZ_(distance, halfMap);
		else m_3dplot->updateIESXZ_(distance, halfMap);
		break;
	case ePlaneZ_:
		if (is2D) m_isoWidget->updateIESXY_(distance, halfMap);
		else m_3dplot->updateIESXY_(distance, halfMap);
		break;
	default: break;
	}
}

/** 响应单位选项 0切换并更新相关设置。 */
void ISOLuxDialog::on_rbUnit0_toggled()
{
	bool isToggled = ui->rbUnit0->isChecked();
	if (!isToggled) return;
	// 转换为米（原代码留空，可按需实现）
}

/** 响应单位选项 1切换并更新相关设置。 */
void ISOLuxDialog::on_rbUnit1_toggled()
{
	bool isToggled = ui->rbUnit1->isChecked();
	double distance = ui->spinDistance->value();
	double halfmap = ui->spinHalfMapWidth->value();

	if (isToggled) {
		int feet_distance = floor(distance * m_m2feet);
		int feet_halfmap = ceil(halfmap * m_m2feet);
		ui->spinDistance->blockSignals(true);
		ui->spinHalfMapWidth->blockSignals(true);
		ui->spinDistance->setValue(feet_distance);
		ui->spinHalfMapWidth->setValue(feet_halfmap);
		ui->spinDistance->blockSignals(false);
		ui->spinHalfMapWidth->blockSignals(false);
		updateIES();
		ui->lbDistance->setText("ft");
		ui->lbHalfmap->setText("ft");
	}
	else {
		int feet_distance = ceil(distance / m_m2feet);
		int feet_halfmap = floor(halfmap / m_m2feet);
		ui->spinDistance->blockSignals(true);
		ui->spinHalfMapWidth->blockSignals(true);
		ui->spinDistance->setValue(feet_distance);
		ui->spinHalfMapWidth->setValue(feet_halfmap);
		ui->spinDistance->blockSignals(false);
		ui->spinHalfMapWidth->blockSignals(false);
		updateIES();
		ui->lbDistance->setText("m");
		ui->lbHalfmap->setText("m");
	}
}

/** 响应二维显示模式切换并更新相关设置。 */
void ISOLuxDialog::on_rb2D_toggled()
{
	ui->isoLuxwidget->setCurrentWidget(ui->iso2d);
}

/** 响应三维显示模式切换并更新相关设置。 */
void ISOLuxDialog::on_rb3D_toggled()
{
    ui->isoLuxwidget->setCurrentWidget(ui->iso3d);
    if (m_3dplot) m_3dplot->setGridVisibility(ui->chkGrid->isChecked());
    updateIES();
    if (m_3dplot) m_3dplot->setViewToIsometric45();
}