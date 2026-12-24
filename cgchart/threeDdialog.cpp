#include "threeDdialog.h"
#include "ui_threeddialog.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>
#include <algorithm>
#include <limits>
#include <cstddef>
#include <QSurfaceFormat>
#include <QDebug>
#include <QLinearGradient>

// ============================================================
// IESPointCloudWidget 实现
// ============================================================

/** 构造三维 IES 绘图控件，初始化所需成员与默认状态。 */
IESPointCloudWidget::IESPointCloudWidget(std::shared_ptr<IESLoader> iesLoader, QWidget *parent)
	: QOpenGLWidget(parent)
	, m_iesLoader(iesLoader)
{
    // Antialias thin wireframe edges without changing the existing GL profile.
    QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
    fmt.setSamples(std::max(4, fmt.samples()));
    setFormat(fmt);
	setFocusPolicy(Qt::StrongFocus);
	buildColorTable();
	m_model.setToIdentity();
	m_view.lookAt(QVector3D(0, 0, 5.0f),
		QVector3D(0, 0, 0),
		QVector3D(0, 1, 0));
}

/** 析构三维 IES 绘图控件，结束其生命周期及相关资源管理。 */
IESPointCloudWidget::~IESPointCloudWidget()
{
	if (context() && context()->isValid()) {
		makeCurrent();
        m_surfaceVao.destroy();
        m_surfaceVbo.destroy();
        m_triangleIbo.destroy();
        m_meshIbo.destroy();
		m_vao.destroy();
		m_vbo.destroy();
        m_pointShader.removeAllShaders();
        m_lineShader.removeAllShaders();
        doneCurrent();
	}
}

/** 创建 OpenGL 上下文所需的着色器、缓存及绘制状态。 */
void IESPointCloudWidget::initializeGL()
{
	initializeOpenGLFunctions();

    // Surface shader: color remains the intensity lookup color; the
    // Shape shading mode adds smooth view-space lighting.
    m_pointShader.addShaderFromSourceCode(QOpenGLShader::Vertex, R"GLSL(
#version 330 core
layout (location=0) in vec3 aPos;
layout (location=1) in vec3 aColor;
layout (location=2) in vec3 aNormal;
uniform mat4 mvp;
uniform mat4 modelView;
uniform mat3 normalMatrix;
out vec3 fragColor;
out vec3 viewNormal;
out vec3 viewPosition;
void main() {
    gl_Position = mvp * vec4(aPos, 1.0);
    fragColor = aColor;
    viewNormal = normalMatrix * aNormal;
    viewPosition = (modelView * vec4(aPos, 1.0)).xyz;
}
)GLSL");
    m_pointShader.addShaderFromSourceCode(QOpenGLShader::Fragment, R"GLSL(
#version 330 core
in vec3 fragColor;
in vec3 viewNormal;
in vec3 viewPosition;
uniform bool shaded;
out vec4 outColor;
void main() {
    if (!shaded) {
        outColor = vec4(fragColor, 1.0);
        return;
    }
    vec3 N = normalize(viewNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(-viewPosition);
    vec3 L = normalize(vec3(0.35, 0.55, 1.0));
    vec3 F = normalize(vec3(-0.65, 0.25, 0.7));
    float key = max(dot(N, L), 0.0);
    float fill = max(dot(N, F), 0.0);
    float spec = key > 0.0
        ? pow(max(dot(N, normalize(L + V)), 0.0), 24.0) : 0.0;
    vec3 rgb = fragColor * (0.43 + 0.46 * key + 0.15 * fill)
               + vec3(0.11 * spec);
    outColor = vec4(clamp(rgb, 0.0, 1.0), 1.0);
}
)GLSL");
    if (!m_pointShader.link())
        qWarning() << "IES surface shader:" << m_pointShader.log();

	// 线着色器
	m_lineShader.addShaderFromSourceCode(QOpenGLShader::Vertex,
		"#version 330 core\n"
		"layout (location=0) in vec3 aPos;\n"
		"uniform mat4 mvp;\n"
		"void main() { gl_Position = mvp * vec4(aPos, 1.0); }\n"
	);
	m_lineShader.addShaderFromSourceCode(QOpenGLShader::Fragment,
		"#version 330 core\n"
		"uniform vec3 lineColor;\n"
		"out vec4 outColor;\n"
		"void main() { outColor = vec4(lineColor, 1.0); }\n"
	);
    if (!m_lineShader.link())
        qWarning() << "IES line shader:" << m_lineShader.log();

	m_vao.create();
	m_vbo.create();
    m_surfaceVao.create();
    m_surfaceVbo.create();
    m_triangleIbo.create();
    m_meshIbo.create();
    m_surfaceVbo.setUsagePattern(QOpenGLBuffer::StaticDraw);
    m_triangleIbo.setUsagePattern(QOpenGLBuffer::StaticDraw);
    m_meshIbo.setUsagePattern(QOpenGLBuffer::StaticDraw);
    m_geometryDirty = true;

	glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
	glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
}

/** 窗口尺寸发生改变时更新视口和投影。 */
void IESPointCloudWidget::resizeGL(int w, int h)
{
    // A rotation does not change the enclosing sphere. Avoid scanning all
    // vertices on every wheel/resize and keep the depth range tight.
    const float aspect = float(std::max(1, w)) / float(std::max(1, h));
    const float radius = std::max(1e-6f, m_sceneRadius);
    const float distance = std::max(radius, -m_view.map(QVector3D()).z());
    const float nearPlane = std::max(radius * 0.001f, distance - radius * 1.55f);
    const float farPlane = std::max(nearPlane + radius, distance + radius * 1.8f);
    m_projection.setToIdentity();
    m_projection.perspective(45.0f / m_zoom, aspect, nearPlane, farPlane);
}

/** 根据当前渲染状态绘制场景及辅助图形。 */
void IESPointCloudWidget::paintGL()
{
    // QPainter overlays and the hidden-line pass must not leak GL state.
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (m_pointsData.isEmpty()) {
        QPainter p(this);
        p.setPen(Qt::white);
        p.drawText(rect(), Qt::AlignCenter, "No data");
        return;
    }

    const QMatrix4x4 mvp = m_projection * m_view * m_model;
    drawPoints(mvp);

    // Reference planes and axes are annotations: draw them on top so their checkboxes have an obvious effect.
    glDisable(GL_DEPTH_TEST);
    if (m_showAxis) drawAxes(mvp);
    if (m_showXY) drawLines(mvp, m_planeGridLines[0], QColor(255, 0, 0), 1.0f);
    if (m_showXZ) drawLines(mvp, m_planeGridLines[1], QColor(0, 255, 0), 1.0f);
    if (m_showYZ) drawLines(mvp, m_planeGridLines[2], QColor(0, 0, 255), 1.0f);
    glEnable(GL_DEPTH_TEST);

    // Both Shape and Color now use the same intensity color encoding.
    drawColorBar();
    if (m_showAxis) drawLabels();
}

// ---------- 颜色表 ----------
/** 按光强数值生成连续的颜色映射表。 */
void IESPointCloudWidget::buildColorTable()
{
	m_colorTable.resize(256);
	for (int i = 0; i < 256; ++i) {
		double t = i / 255.0;
		double r, g, b;
		if (t < 0.25) { double lt = t / 0.25; r = 0.0; g = 0.5*lt; b = 1.0 - 0.5*lt; }
		else if (t < 0.5) { double lt = (t - 0.25) / 0.25; r = 0.0; g = 0.5 + 0.5*lt; b = 0.5 - 0.5*lt; }
		else if (t < 0.75) { double lt = (t - 0.5) / 0.25; r = 1.0*lt; g = 1.0; b = 0.0; }
		else { double lt = (t - 0.75) / 0.25; r = 1.0; g = 1.0 - 0.5*lt; b = 0.0; }
		m_colorTable[i] = QColor::fromRgbF(r, g, b);
	}
}

/** 根据数值及当前色标映射返回对应颜色。 */
QColor IESPointCloudWidget::getColor(float v) const
{
    if (!(m_zMax > m_zMin)) return m_colorTable[128];
	float t = (v - m_zMin) / (m_zMax - m_zMin);
	t = qBound(0.0f, t, 1.0f);
	int idx = (int)(t * 255);
	return m_colorTable[idx];
}

// ---------- 数据加载 ----------
/** 根据 Shape 或 Color 模式从 IES 数据构建顶点和光强信息。 */
void IESPointCloudWidget::updateDataFromIES(bool useShape)
{
    const bool hadData = !m_pointsData.isEmpty();
    const float oldRadius = std::max(1e-6f, m_sceneRadius);
    const QMatrix4x4 invView = m_view.inverted();
    const QVector3D oldEye = invView.map(QVector3D());

    clearPoints();
    auto &loader = (*m_iesLoader);
    if (loader.light.candela.empty()) return;

    // coords, intensity are flattened row-major by meshgrid(theta,phi).
    // Use the actual aligned arrays and derive dimensions from the loader,
    // rather than hard-coding 181 rows and 361 columns (which were reversed).
    const size_t n = std::min(loader.coords.size(), loader.intensity.size());
    if (!n || n > size_t(std::numeric_limits<int>::max() / sizeof(RenderVertex)))
        return;
    m_pointsData.resize(static_cast<int>(n));
    m_zMin = std::numeric_limits<float>::max();
    m_zMax = std::numeric_limits<float>::lowest();
    float maxRadius = 0.0f;
    int validCount = 0;
    for (size_t i = 0; i < n; ++i) {
        auto& p = m_pointsData[static_cast<int>(i)];
        const QVector3D dir = loader.coords[i];
        const double raw = loader.intensity[i];
        if (!std::isfinite(raw) || !std::isfinite(dir.x()) ||
            !std::isfinite(dir.y()) || !std::isfinite(dir.z()) ||
            dir.lengthSquared() < 1e-12f ||
            raw > double(std::numeric_limits<float>::max()) / 4.0)
            continue;

        // Candela is nonnegative; keep the original physical radius in
        // Shape and use a unit radius in Color.
        const float intensity = static_cast<float>(std::max(0.0, raw));
        p.direction = dir.normalized();
        p.pos = p.direction * (useShape ? intensity : 1.0f);
        p.intensity = intensity;
        p.valid = true;
        m_zMin = std::min(m_zMin, intensity);
        m_zMax = std::max(m_zMax, intensity);
        maxRadius = std::max(maxRadius, useShape ? intensity : 1.0f);
        ++validCount;
    }
    if (!validCount) {
        clearPoints();
        return;
    }
    m_sceneRadius = maxRadius > 0.0f ? std::max(1e-6f, maxRadius) : 1.0f;
    const size_t rows = loader.newPhis_all.size();
    const size_t cols = loader.newThetas_all.size();
    if (rows > 1 && cols > 1 && rows <= n / cols &&
        rows * cols == n && loader.coords.size() == loader.intensity.size()) {
        m_gridRows = static_cast<int>(rows);
        m_gridCols = static_cast<int>(cols);
    }

    buildRenderGeometry();
    generateAxis();
    generatePlaneGrids();

    // Switching Mesh/Shading/Shape/Color must not reset the viewing angle.
    QVector3D direction(1.0f, -1.0f, 0.7f);
    QVector3D up(0.0f, 0.0f, 1.0f);
    float distance = m_sceneRadius * 4.4f;
    if (hadData && oldEye.length() > 0.0f) {
        direction = oldEye.normalized();
        up = invView.mapVector(QVector3D(0, 1, 0)).normalized();
        distance = std::max(2.5f, oldEye.length() / oldRadius) * m_sceneRadius;
    }
    m_view.setToIdentity();
    m_view.lookAt(direction.normalized() * distance, QVector3D(), up);
    resizeGL(width(), height());
    update();
}

/** 销毁当前绘图项并清除关联的数据。 */
void IESPointCloudWidget::clearPoints()
{
    m_pointsData.clear();
    m_renderVertices.clear();
    m_triangleIndices.clear();
    m_meshIndices.clear();
    m_meshHasLines = false;
    m_geometryDirty = true;
    m_gridRows = m_gridCols = 0;
    m_axisLines.clear();
    for (auto& grid : m_planeGridLines)
        grid.clear();
    update();
}

/** 按光强半径填充三维 Shape 绘图数据。 */
void IESPointCloudWidget::FillShapeData()
{
	m_fillStyle = eShape;
	updateDataFromIES(true);
}

/** 按单位半径及光强颜色填充三维 Color 绘图数据。 */
void IESPointCloudWidget::FillColorData()
{
	m_fillStyle = eColor;
	updateDataFromIES(false);
}

/** 切换为线框的 Shape 显示模式并重建 IES 图形。 */
void IESPointCloudWidget::updateIESDataMesh_shape()
{
    setProperty("_ies_render_mode", 2); // Mesh + Shape = colored candela-radius wireframe
    FillShapeData();
}
/** 切换为实体着色的 Shape 显示模式并重建 IES 图形。 */
void IESPointCloudWidget::updateIESDataShading_shape()
{
    setProperty("_ies_render_mode", 0); // Shading + Shape = filled candela-radius surface
    FillShapeData();
}
/** 切换为实体着色的 Color 显示模式并重建 IES 图形。 */
void IESPointCloudWidget::updateIESDataShading_Color()
{
    setProperty("_ies_render_mode", 1); // Shading + Color = filled unit-radius colored surface
    FillColorData();
}
/** 切换为线框的 Color 显示模式并重建 IES 图形。 */
void IESPointCloudWidget::updateIESDataMesh_color()
{
    setProperty("_ies_render_mode", 3); // Mesh + Color = sparse colored wireframe
    FillColorData();
}

// ---------- Structured topology / smooth normals ----------
/** 重建用于绘制的点、曲面或线框数据。 */
void IESPointCloudWidget::buildRenderGeometry()
{
    m_renderVertices.clear();
    m_triangleIndices.clear();
    m_meshIndices.clear();
    m_meshHasLines = false;
    m_geometryDirty = true;

    const int n = m_pointsData.size();
    if (!n) return;
    QVector<QVector3D> normalSums(n, QVector3D());
    const float radius = std::max(1e-6f, m_sceneRadius);
    const auto normalized = [](const QVector3D& v, const QVector3D& fallback) {
        const float squared = v.lengthSquared();
        return squared > 1e-24f ? v / std::sqrt(squared) : fallback;
    };
    const bool validGrid = m_gridRows > 1 && m_gridCols > 1 &&
        qint64(m_gridRows) * m_gridCols == n;

    if (validGrid) {
        const int rows = m_gridRows, cols = m_gridCols;
        m_triangleIndices.reserve((rows - 1) * (cols - 1) * 6);
        auto triangle = [&](int a, int b, int c) {
            const auto& pa = m_pointsData[a];
            const auto& pb = m_pointsData[b];
            const auto& pc = m_pointsData[c];
            if (!pa.valid || !pb.valid || !pc.valid) return;

            const QVector3D va = pa.pos / radius;
            const QVector3D vb = pb.pos / radius;
            const QVector3D vc = pc.pos / radius;
            QVector3D normal = QVector3D::crossProduct(vb - va, vc - va);
            if (normal.lengthSquared() <= 1e-24f) return; // coincident poles/zero intensity

            // Orient faces away from the photometric origin.
            if (QVector3D::dotProduct(normal, va + vb + vc) < 0.0f) {
                std::swap(b, c);
                normal = -normal;
            }
            m_triangleIndices << GLuint(a) << GLuint(b) << GLuint(c);
            normalSums[a] += normal;
            normalSums[b] += normal;
            normalSums[c] += normal;
        };
        for (int r = 0; r + 1 < rows; ++r) {
            for (int c = 0; c + 1 < cols; ++c) {
                const int a = r * cols + c;
                const int b = a + 1;
                const int d = a + cols;
                const int e = d + 1;
                triangle(a, b, e);
                triangle(a, e, d);
            }
        }

        const auto coincident = [&](int a, int b) {
            return m_pointsData[a].valid && m_pointsData[b].valid &&
                ((m_pointsData[a].pos / radius) -
                 (m_pointsData[b].pos / radius)).lengthSquared() < 1e-12f;
        };

        // Average normals at coincident poles and duplicate 0/360-degree
        // seam vertices so shading stays smooth across the closed surface.
        for (int c = 0; c < cols; ++c) {
            bool collapsed = (c == 0 || c == cols - 1);
            if (collapsed) {
                for (int r = 1; r < rows; ++r) {
                    if (!coincident(c, r * cols + c)) {
                        collapsed = false;
                        break;
                    }
                }
            }
            if (collapsed) {
                QVector3D sum;
                for (int r = 0; r < rows; ++r)
                    sum += normalSums[r * cols + c];
                for (int r = 0; r < rows; ++r)
                    normalSums[r * cols + c] = sum;
            } else {
                const int last = (rows - 1) * cols + c;
                if (coincident(c, last)) {
                    const QVector3D sum = normalSums[c] + normalSums[last];
                    normalSums[c] = normalSums[last] = sum;
                }
            }
        }

        // Real wireframe: keep a readable set of meridians and parallels,
        // but use all intermediate samples along each selected line so
        // curved lobes are not reduced to long inaccurate chords.
        const int rowStep = m_fillStyle == eShape
            ? std::max(1, (rows - 1 + 59) / 60) : 3;
        const int colStep = m_fillStyle == eShape
            ? std::max(1, (cols - 1 + 44) / 45) : 3;
        const auto edge = [&](int a, int b) {
            if (!m_pointsData[a].valid || !m_pointsData[b].valid) return;
            const QVector3D d = m_pointsData[a].pos / radius -
                                m_pointsData[b].pos / radius;
            if (d.lengthSquared() <= 1e-24f) return;
            m_meshIndices << GLuint(a) << GLuint(b);
        };
        bool closedSeam = true;
        for (int c = 0; c < cols; ++c) {
            if (!coincident(c, (rows - 1) * cols + c)) {
                closedSeam = false;
                break;
            }
        }
        const auto rowLine = [&](int r) {
            for (int c = 0; c + 1 < cols; ++c)
                edge(r * cols + c, r * cols + c + 1);
        };
        const auto columnLine = [&](int c) {
            for (int r = 0; r + 1 < rows; ++r)
                edge(r * cols + c, (r + 1) * cols + c);
        };
        for (int r = 0; r < rows - 1; r += rowStep)
            rowLine(r);
        if (!closedSeam)
            rowLine(rows - 1);
        for (int c = 0; c < cols - 1; c += colStep)
            columnLine(c);
        columnLine(cols - 1);
        m_meshHasLines = !m_meshIndices.isEmpty();
    }

    // Unstructured or collapsed input: indexed points, only valid samples.
    if (!m_meshHasLines) {
        for (int i = 0; i < n; ++i)
            if (m_pointsData[i].valid) m_meshIndices << GLuint(i);
    }

    m_renderVertices.reserve(n);
    for (int i = 0; i < n; ++i) {
        const auto& p = m_pointsData[i];
        const QVector3D normal = normalized(normalSums[i], p.direction);
        const QColor color = getColor(p.intensity);
        m_renderVertices.push_back({
            p.pos.x(), p.pos.y(), p.pos.z(),
            float(color.redF()), float(color.greenF()), float(color.blueF()),
            normal.x(), normal.y(), normal.z()
        });
    }
}

/** 将顶点属性和索引数据上传至 OpenGL 缓冲区。 */
bool IESPointCloudWidget::uploadRenderGeometry()
{
    if (!m_geometryDirty) return true;
    if (!m_surfaceVao.isCreated() || !m_surfaceVbo.isCreated() ||
        !m_triangleIbo.isCreated() || !m_meshIbo.isCreated() ||
        !m_pointShader.isLinked()) return false;

    // GL 3.3 VAO remembers vertex attribute formats and index binding.
    m_surfaceVao.bind();
    m_surfaceVbo.bind();
    m_surfaceVbo.allocate(m_renderVertices.constData(),
        m_renderVertices.size() * int(sizeof(RenderVertex)));
    m_pointShader.enableAttributeArray(0);
    m_pointShader.setAttributeBuffer(0, GL_FLOAT, offsetof(RenderVertex, px), 3, sizeof(RenderVertex));
    m_pointShader.enableAttributeArray(1);
    m_pointShader.setAttributeBuffer(1, GL_FLOAT, offsetof(RenderVertex, red), 3, sizeof(RenderVertex));
    m_pointShader.enableAttributeArray(2);
    m_pointShader.setAttributeBuffer(2, GL_FLOAT, offsetof(RenderVertex, nx), 3, sizeof(RenderVertex));
    m_triangleIbo.bind();
    m_triangleIbo.allocate(m_triangleIndices.constData(),
        m_triangleIndices.size() * int(sizeof(GLuint)));
    m_meshIbo.bind();
    m_meshIbo.allocate(m_meshIndices.constData(),
        m_meshIndices.size() * int(sizeof(GLuint)));
    m_surfaceVao.release();
    m_surfaceVbo.release();
    m_geometryDirty = false;
    return true;
}

// ---------- 生成坐标轴 ----------
/** 生成场景参考坐标轴的线段。 */
void IESPointCloudWidget::generateAxis()
{
    m_axisLines.clear();
    float len = m_sceneRadius * ((m_fillStyle == eColor) ? 1.25f : 1.08f);

    m_axisLines << QVector3D(0, 0, 0) << QVector3D(len, 0, 0)
                << QVector3D(0, 0, 0) << QVector3D(0, len, 0)
                << QVector3D(0, 0, 0) << QVector3D(0, 0, len);
}

// ---------- 生成三个平面极坐标网格 ----------
/** 生成平面参考网格的线段。 */
void IESPointCloudWidget::generatePlaneGrids()
{
	// 平面网格用于显示最大半径的参考圆环
	// 这里生成三个平面的极坐标网格，半径取数据中的最大距离
    const float maxR = m_sceneRadius;
	int radialDiv = 12;
	int circles = 5;

	auto makePolarGrid = [&](QVector<QVector3D> &lines, const QMatrix4x4 &rot) {
		lines.clear();
		// 中心点 (0,0,0)
		QVector3D center(0, 0, 0);
		// 径向线
		for (int i = 0; i < radialDiv; ++i) {
			double angle = 2.0*M_PI * i / radialDiv;
			QVector3D p(maxR*cos(angle), maxR*sin(angle), 0);
			lines.push_back(center);
			lines.push_back(p);
		}
		// 同心圆
		for (int c = 1; c <= circles; ++c) {
			float r = maxR * c / circles;
			for (int i = 0; i < radialDiv; ++i) {
				double angle = 2.0*M_PI * i / radialDiv;
				QVector3D p1(r*cos(angle), r*sin(angle), 0);
				double angle2 = 2.0*M_PI * (i + 1) / radialDiv;
				QVector3D p2(r*cos(angle2), r*sin(angle2), 0);
				lines.push_back(p1);
				lines.push_back(p2);
			}
		}
		// 应用旋转
		for (auto &v : lines) v = rot.map(v);
	};

	// 三个平面：XY (不变), XZ (绕X旋转90), YZ (绕Y旋转90?)
	QMatrix4x4 rotXY; // 单位
	QMatrix4x4 rotXZ; rotXZ.rotate(90, 1, 0, 0);
	QMatrix4x4 rotYZ; rotYZ.rotate(90, 0, 1, 0);

	makePolarGrid(m_planeGridLines[0], rotXY);
	makePolarGrid(m_planeGridLines[1], rotXZ);
	makePolarGrid(m_planeGridLines[2], rotYZ);
}

// ---------- 绘制函数 ----------
/** 绘制光度或照度数据所对应的点、曲面或线框。 */
void IESPointCloudWidget::drawPoints(const QMatrix4x4 &mvp)
{
    if (m_renderVertices.isEmpty() || !m_pointShader.isLinked()) return;
    if (!m_pointShader.bind()) return;
    if (!uploadRenderGeometry()) {
        m_pointShader.release();
        return;
    }

    const int mode = property("_ies_render_mode").isValid()
        ? property("_ies_render_mode").toInt()
        : (m_fillStyle == eShape ? 0 : 1);
    const bool shading = mode == 0 || mode == 1;
    const bool shape = m_fillStyle == eShape;
    const QMatrix4x4 mv = m_view * m_model;
    m_pointShader.setUniformValue("mvp", mvp);
    m_pointShader.setUniformValue("modelView", mv);
    m_pointShader.setUniformValue("normalMatrix", mv.normalMatrix());
    m_pointShader.setUniformValue("shaded", false);

    m_surfaceVao.bind();
    glDisable(GL_CULL_FACE); // keep two-sided photometric lobes, including concavities
    if (shading && !m_triangleIndices.isEmpty()) {
        m_pointShader.setUniformValue("shaded", shape);
        m_triangleIbo.bind();
        glDrawElements(GL_TRIANGLES, m_triangleIndices.size(), GL_UNSIGNED_INT, nullptr);
    } else {
        // Hidden-line rendering for Mesh+Shape: write the surface depth
        // without painting a flat solid, then show the visible colored grid.
        const bool hiddenLine = !shading && shape && m_meshHasLines &&
            !m_triangleIndices.isEmpty();
        if (hiddenLine) {
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(1.0f, 1.0f);
            m_triangleIbo.bind();
            glDrawElements(GL_TRIANGLES, m_triangleIndices.size(), GL_UNSIGNED_INT, nullptr);
            glDisable(GL_POLYGON_OFFSET_FILL);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthFunc(GL_LEQUAL);
        }

        if (!m_meshIndices.isEmpty()) {
            m_meshIbo.bind();
            if (m_meshHasLines) glLineWidth(1.0f);
            else glPointSize(2.5f);
            glDrawElements(m_meshHasLines ? GL_LINES : GL_POINTS,
                m_meshIndices.size(), GL_UNSIGNED_INT, nullptr);
        }
        if (hiddenLine) glDepthFunc(GL_LESS);
    }
    m_surfaceVao.release();
    m_pointShader.release();
}

/** 绘制指定线段集合。 */
void IESPointCloudWidget::drawLines(const QMatrix4x4 &mvp, const QVector<QVector3D> &lines, const QColor &color, float width)
{
	if (lines.isEmpty()) return;
	m_lineShader.bind();
	m_lineShader.setUniformValue("mvp", mvp);
	m_lineShader.setUniformValue("lineColor", QVector3D(color.redF(), color.greenF(), color.blueF()));
	m_vao.bind();
	m_vbo.bind();
	m_vbo.allocate(lines.data(), lines.size() * sizeof(QVector3D));
	m_lineShader.enableAttributeArray(0);
	m_lineShader.setAttributeBuffer(0, GL_FLOAT, 0, 3, sizeof(QVector3D));
	glLineWidth(width);
	glDrawArrays(GL_LINES, 0, lines.size());
	m_vbo.release();
	m_vao.release();
	m_lineShader.release();
}

/** 绘制坐标轴及辅助参考线。 */
void IESPointCloudWidget::drawAxes(const QMatrix4x4 &mvp)
{
    if (m_axisLines.size() < 6) return;
    const float len = m_axisLines[1].x();
    const float tickLen = len * 0.025f;
    const float arrowBack = len * 0.08f;
    const float arrowSide = len * 0.035f;

    QVector<QVector3D> xLines, yLines, zLines;
    xLines << QVector3D(0, 0, 0) << QVector3D(len, 0, 0)
           << QVector3D(len, 0, 0) << QVector3D(len - arrowBack, arrowSide, 0)
           << QVector3D(len, 0, 0) << QVector3D(len - arrowBack, -arrowSide, 0);
    yLines << QVector3D(0, 0, 0) << QVector3D(0, len, 0)
           << QVector3D(0, len, 0) << QVector3D(arrowSide, len - arrowBack, 0)
           << QVector3D(0, len, 0) << QVector3D(-arrowSide, len - arrowBack, 0);
    zLines << QVector3D(0, 0, 0) << QVector3D(0, 0, len)
           << QVector3D(0, 0, len) << QVector3D(arrowSide, 0, len - arrowBack)
           << QVector3D(0, 0, len) << QVector3D(-arrowSide, 0, len - arrowBack);

    const int ticks = 5;
    for (int i = 1; i <= ticks; ++i) {
        const float v = len * i / ticks;
        xLines << QVector3D(v, -tickLen, 0) << QVector3D(v, tickLen, 0);
        yLines << QVector3D(-tickLen, v, 0) << QVector3D(tickLen, v, 0);
        zLines << QVector3D(-tickLen, 0, v) << QVector3D(tickLen, 0, v);
    }
    drawLines(mvp, xLines, Qt::red, 2.0f);
    drawLines(mvp, yLines, Qt::green, 2.0f);
    drawLines(mvp, zLines, Qt::blue, 2.0f);
}

/** 绘制平面参考网格。 */
void IESPointCloudWidget::drawPlaneGrids(const QMatrix4x4 &mvp)
{
	// 根据开关绘制
	if (m_showXY) drawLines(mvp, m_planeGridLines[0], QColor(255, 0, 0), 1.0f);
	if (m_showXZ) drawLines(mvp, m_planeGridLines[1], QColor(0, 255, 0), 1.0f);
	if (m_showYZ) drawLines(mvp, m_planeGridLines[2], QColor(0, 0, 255), 1.0f);
}

/** 绘制与当前颜色范围对应的色标与刻度。 */
void IESPointCloudWidget::drawColorBar()
{
    if (m_pointsData.isEmpty() || width() < 180 || height() < 140)
        return;

    // Compact readable legend; Shape radius and both modes' colors show cd.
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const int barW = 14;
    const int panelW = 112;
    const int panelH = std::min(234, height() - 24);
    const int panelX = width() - panelW - 12;
    const int panelY = 12;
    const int barX = panelX + 12;
    const int barY = panelY + 32;
    const int barH = panelH - 45;

    painter.setPen(QColor(180, 190, 206, 90));
    painter.setBrush(QColor(15, 19, 30, 210));
    painter.drawRoundedRect(QRect(panelX, panelY, panelW, panelH), 7, 7);
    painter.setPen(QColor(235, 239, 245));
    painter.drawText(QRect(panelX + 7, panelY + 5, panelW - 14, 20),
                     Qt::AlignCenter, QString::fromUtf8("Intensity (cd)"));
    const QRect bar(barX, barY, barW, barH);

    if (m_zMax > m_zMin) {
        QLinearGradient grad(barX, barY, barX, barY + barH);
        for (int i = 0; i < 256; ++i)
            grad.setColorAt(1.0 - i / 255.0, m_colorTable[i]);
        painter.fillRect(bar, grad);
        for (int i = 0; i < 5; ++i) {
            const float t = i / 4.0f;
            const float value = m_zMax - (m_zMax - m_zMin) * t;
            const int y = barY + static_cast<int>(barH * t);
            painter.drawLine(barX + barW, y, barX + barW + 4, y);
            painter.drawText(QRect(barX + barW + 7, y - 9, panelW - 40, 18),
                Qt::AlignLeft | Qt::AlignVCenter, QString::number(value, 'g', 5));
        }
    } else {
        painter.fillRect(bar, getColor(m_zMin));
        painter.drawText(QRect(barX + barW + 7, barY + barH / 2 - 9, panelW - 40, 18),
            Qt::AlignLeft | Qt::AlignVCenter, QString::number(m_zMin, 'g', 5));
    }
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(bar);
}

/** 绘制坐标轴或场景中的文字标注。 */
void IESPointCloudWidget::drawLabels()
{
    if (!m_showAxis || m_axisLines.size() < 6) return;
    const QMatrix4x4 mvp = m_projection * m_view * m_model;
    const float len = m_axisLines[1].x();

    auto project = [&](const QVector3D &p, QPointF &screen) -> bool {
        const QVector4D clip = mvp * QVector4D(p, 1.0f);
        if (std::abs(clip.w()) < 1e-6f || clip.w() <= 0.0f) return false;
        const float nx = clip.x() / clip.w();
        const float ny = clip.y() / clip.w();
        const float nz = clip.z() / clip.w();
        if (nz < -1.2f || nz > 1.2f) return false;
        screen.setX((nx * 0.5f + 0.5f) * width());
        screen.setY((1.0f - (ny * 0.5f + 0.5f)) * height());
        return true;
    };

    QPainter painter(this);
    painter.setRenderHint(QPainter::TextAntialiasing);
    const int ticks = 5;
    const struct AxisInfo { QVector3D dir; QColor color; const char *name; } axes[3] = {
        { QVector3D(1,0,0), Qt::red, "X" },
        { QVector3D(0,1,0), Qt::green, "Y" },
        { QVector3D(0,0,1), Qt::blue, "Z" }
    };

    for (const auto &axis : axes) {
        painter.setPen(axis.color);
        QPointF endPt;
        if (project(axis.dir * (len * 1.08f), endPt))
            painter.drawText(endPt + QPointF(4, -4), axis.name);
        for (int i = 1; i <= ticks; ++i) {
            const float v = len * i / ticks;
            QPointF pt;
            if (project(axis.dir * v, pt))
                painter.drawText(pt + QPointF(3, 12),
                    m_fillStyle == eShape
                        ? QString::number(v, 'g', 4) + " cd"
                        : QString::number(v, 'g', 4));
        }
    }
}

// ---------- 槽函数 ----------
/** 响应 XY 平面 的显示状态变化。 */
void IESPointCloudWidget::on_chkOXY_stateChanged(int state)
{
	m_showXY = (state == Qt::Checked);
	update();
}
/** 响应 XZ 平面 的显示状态变化。 */
void IESPointCloudWidget::on_chkOXZ_stateChanged(int state)
{
	m_showXZ = (state == Qt::Checked);
	update();
}
/** 响应 YZ 平面 的显示状态变化。 */
void IESPointCloudWidget::on_chkOYZ_stateChanged(int state)
{
	m_showYZ = (state == Qt::Checked);
	update();
}
/** 响应 坐标轴 的显示状态变化。 */
void IESPointCloudWidget::on_chkAxis_stateChanged(int state)
{
	m_showAxis = (state == Qt::Checked);
	update();
}

// ---------- 鼠标交互 ----------
/** 处理鼠标按下，记录交互起点或拾取位置。 */
void IESPointCloudWidget::mousePressEvent(QMouseEvent *e)
{
	if (e->button() == Qt::LeftButton) {
		m_dragging = true;
		m_lastMouse = e->localPos();
		setCursor(Qt::ClosedHandCursor);
		e->accept();
	}
}
/** 处理鼠标移动，更新拖动、平移或拾取状态。 */
void IESPointCloudWidget::mouseMoveEvent(QMouseEvent *e)
{
	if (!m_dragging || !(e->buttons() & Qt::LeftButton))
		return;

	QPointF delta = e->localPos() - m_lastMouse;
	m_lastMouse = e->localPos();

	if (delta.isNull())
		return;

	float w = std::max(1, width());
	float h = std::max(1, height());

	// 对应 vtkInteractorStyleTrackballCamera::Rotate()
	// 左右方向已按前面确认的操作方向修正
	float azimuth = -200.0f * delta.x() / w;
	float elevation = -200.0f * delta.y() / h;

	QMatrix4x4 invView = m_view.inverted();

	QVector3D eye = invView.map(QVector3D(0, 0, 0));
	QVector3D up = invView.mapVector(QVector3D(0, 1, 0)).normalized();
	QVector3D focal(0, 0, 0);

	// Camera 必须始终位于模型外
	if ((eye - focal).lengthSquared() < m_sceneRadius * m_sceneRadius * 0.01f) {
        eye = QVector3D(0, 0, m_sceneRadius * 4.4f);
        up = QVector3D(0, 1, 0);
    }

	// --------------------------------------------------------
	// Azimuth
	// 绕当前 ViewUp 旋转 Camera Position
	// --------------------------------------------------------
	QMatrix4x4 rot;
	rot.rotate(azimuth, up);

	QVector3D offset = eye - focal;
	offset = rot.mapVector(offset);
	eye = focal + offset;

	// --------------------------------------------------------
	// Elevation
	// 必须在 Azimuth 后重新计算 Camera Right
	// --------------------------------------------------------
	QVector3D viewDir = (focal - eye).normalized();
	QVector3D right =
		QVector3D::crossProduct(viewDir, up);

	if (right.lengthSquared() > 1e-8f) {
		right.normalize();

		rot.setToIdentity();
		rot.rotate(elevation, right);

		offset = eye - focal;
		offset = rot.mapVector(offset);

		eye = focal + offset;
		up = rot.mapVector(up).normalized();
	}

	// --------------------------------------------------------
	// 对应 vtkCamera::OrthogonalizeViewUp()
	// --------------------------------------------------------
	viewDir = (focal - eye).normalized();

	right = QVector3D::crossProduct(viewDir, up);

	if (right.lengthSquared() > 1e-8f) {
		right.normalize();
		up = QVector3D::crossProduct(right, viewDir).normalized();
	}

	// 注意：一定要重新 setToIdentity()
	// 不能在旧 view matrix 后继续叠 lookAt()
	m_view.setToIdentity();
	m_view.lookAt(eye, focal, up);

	//resizeGL(width(), height());
	update();
	e->accept();
}
/** 处理鼠标释放，结束拖动或点击操作。 */
void IESPointCloudWidget::mouseReleaseEvent(QMouseEvent *e)
{
	if (e->button() == Qt::LeftButton) {
		m_dragging = false;
		setCursor(Qt::ArrowCursor);
		e->accept();
	}
}
/** 响应鼠标滚轮，调整当前视图的缩放。 */
void IESPointCloudWidget::wheelEvent(QWheelEvent *e)
{
    const float delta = e->angleDelta().y() / 120.0f;
    // Reverse the old behavior: wheel-up zooms in, wheel-down zooms out.
    m_zoom = qBound(0.3f, m_zoom * (1.0f + delta * 0.1f), 5.0f);
    resizeGL(width(), height());
    update();
    e->accept();
}

// ============================================================
// ThreeDDialog 实现
// ============================================================
/** 构造三维光度图对话框，初始化所需成员与默认状态。 */
ThreeDDialog::ThreeDDialog(std::shared_ptr<IESLoader> iesLoader, QWidget *parent)
	: QDialog(parent), m_iesLoader(iesLoader), ui(new Ui::ThreeDDialog)
{
	ui->setupUi(this);
	m_iesWidget = new IESPointCloudWidget(m_iesLoader, ui->widgetThreeD);
	QHBoxLayout *layout = new QHBoxLayout();
	ui->widgetThreeD->setLayout(layout);
	layout->addWidget(m_iesWidget);

	// 连接信号槽
	connect(ui->chkOXY, &QCheckBox::stateChanged, m_iesWidget, &IESPointCloudWidget::on_chkOXY_stateChanged);
	connect(ui->chkOXZ, &QCheckBox::stateChanged, m_iesWidget, &IESPointCloudWidget::on_chkOXZ_stateChanged);
	connect(ui->chkOYZ, &QCheckBox::stateChanged, m_iesWidget, &IESPointCloudWidget::on_chkOYZ_stateChanged);
	connect(ui->chkAxis, &QCheckBox::stateChanged, m_iesWidget, &IESPointCloudWidget::on_chkAxis_stateChanged);

	connect(ui->rbViewMesh, &QRadioButton::toggled, this, &ThreeDDialog::updateIESData);
	connect(ui->rbViewShading, &QRadioButton::toggled, this, &ThreeDDialog::updateIESData);
	connect(ui->rbColor, &QRadioButton::toggled, this, &ThreeDDialog::updateIESData);
	connect(ui->rbShape, &QRadioButton::toggled, this, &ThreeDDialog::updateIESData);

	// 初始状态
	ui->rbViewShading->setChecked(true);
	ui->rbColor->setChecked(true);
	updateIES();
}

/** 析构三维光度图对话框，结束其生命周期及相关资源管理。 */
ThreeDDialog::~ThreeDDialog()
{
	delete ui;
}

/** 重新加载 IES 数据并刷新当前光度图。 */
void ThreeDDialog::updateIES()
{
	if ((*m_iesLoader).light.candela.empty()) return;
	updateIESData(true);
	// 同步开关状态
	m_iesWidget->on_chkOXY_stateChanged(ui->chkOXY->checkState());
	m_iesWidget->on_chkOXZ_stateChanged(ui->chkOXZ->checkState());
	m_iesWidget->on_chkOYZ_stateChanged(ui->chkOYZ->checkState());
	m_iesWidget->on_chkAxis_stateChanged(ui->chkAxis->checkState());
}

/** 切换为实体着色的 Color 显示模式并重建 IES 图形。 */
void ThreeDDialog::updateIESData(bool checked)
{
    // Radio groups emit both the deselected and selected signals.
    if (!checked) return;
	bool bShading = ui->rbViewShading->isChecked();
	bool bMesh = ui->rbViewMesh->isChecked();
	bool bShape = ui->rbShape->isChecked();
	bool bColor = ui->rbColor->isChecked();

	if (bShading && bShape)
		m_iesWidget->updateIESDataShading_shape();
	else if (bShading && bColor)
		m_iesWidget->updateIESDataShading_Color();
	else if (bMesh && bShape)
		m_iesWidget->updateIESDataMesh_shape();
	else if (bMesh && bColor)
		m_iesWidget->updateIESDataMesh_color();
}