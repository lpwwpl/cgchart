#pragma once

#include <QWidget>
#include <QString>
#include <QStringList>
#include <QMetaType>
#include "ColorBarPalette.h"
#include "ColorBarScale.h"
class QwtLinearColorMap;
class ColorBarValueSpinBox;
class QCheckBox;
class QComboBox;
class QMouseEvent;

// Vertical, continuous color legend. The maximum is always at the top.
// Use createColorMap() for each QwtPlotSpectrogram sharing this legend.
class ColorBarWidget : public QWidget
{
    Q_OBJECT

public:
    using ColorScheme = ColorBarPalette::Scheme;
    using ScaleMode = ColorBarScale::Mode;

    /** 构造交互色标控件，初始化所需成员与默认状态。 */
    explicit ColorBarWidget(QWidget* parent = nullptr);

    /** 返回当前颜色方案。 */
    ColorScheme colorScheme() const { return m_scheme; }
    /** 返回当前色标映射模式。 */
    ScaleMode scaleMode() const { return m_scaleMode; }
    /** 返回色标最小值。 */
    double minimum() const { return m_minimum; }
    /** 返回色标最大值。 */
    double maximum() const { return m_maximum; }
    /** 返回色标刻度数量。 */
    int tickCount() const { return m_tickCount; }
    /** 返回当前标题。 */
    QString title() const { return m_title; }

    // No explicit pick yet: Value defaults to the upper range endpoint.
    /** 判断当前是否存在选中的色标数值。 */
    bool hasSelectedValue() const { return m_hasSelection; }
    /** 获取选中的色标数值。 */
    double selectedValue() const { return m_hasSelection ? m_selectedValue : m_maximum; }
    // Position 0 is min (bottom); 1 is max (top).
    /** 将数值映射为色标上的归一化位置。 */
    double normalizedPosition(double value) const;
    /** 将色标归一化位置反算为实际数值。 */
    double valueAtPosition(double position) const;
    /** 计算色标渐变区域的绘制矩形。 */
    QRect colorBarRect() const;

    // Each call returns a new map. Qwt takes ownership when passed to
    // QwtPlotSpectrogram::setColorMap(). Static one-argument overload is linear.
    /** 根据当前或指定的配色方案创建 Qwt 色彩映射。 */
    static QwtLinearColorMap* createColorMap(ColorScheme scheme);
    /** 根据当前或指定的配色方案创建 Qwt 色彩映射。 */
    QwtLinearColorMap* createColorMap() const;
    /** 返回指定颜色方案的显示名称。 */
    static QString colorSchemeName(ColorScheme scheme);

    /** 设置当前控件的数值范围。 */
    bool setRange(double minimum, double maximum);
    /** 设置色标显示的刻度数量。 */
    void setTickCount(int count); // includes both endpoints; reduced if needed
    /** 设置图表或色标标题。 */
    void setTitle(const QString& title);

    /** 返回控件的建议布局尺寸。 */
    QSize sizeHint() const override;
    /** 返回控件所需的最小建议尺寸。 */
    QSize minimumSizeHint() const override;

public Q_SLOTS:
    /** 切换色标的颜色方案并刷新显示。 */
    void setColorScheme(ColorBarPalette::Scheme scheme);
    /** 设置色标的线性或对数映射模式。 */
    void setScaleMode(ColorBarScale::Mode mode);
    // Keep the actual sample (even if it is beyond the visible color range).
    /** 更新色标选中值并刷新相关显示。 */
    bool setSelectedValue(double value);
    /** 清除色标选中值。 */
    void clearSelectedValue();

Q_SIGNALS:
    /** 通知监听者色标颜色方案已切换。 */
    void colorSchemeChanged(ColorBarPalette::Scheme scheme);
    /** 通知监听者色标映射模式变化。 */
    void scaleModeChanged(ColorBarScale::Mode mode);
    /** 通知监听者色标数值范围变化。 */
    void rangeChanged(double minimum, double maximum);
    /** 通知监听者色标选中值已经变化。 */
    void selectedValueChanged(double value);

protected:
    /** 使用 QPainter 绘制控件的内容。 */
    void paintEvent(QPaintEvent* event) override;
    /** 处理鼠标按下，记录交互起点或拾取位置。 */
    void mousePressEvent(QMouseEvent* event) override;
    /** 处理鼠标移动，更新拖动、平移或拾取状态。 */
    void mouseMoveEvent(QMouseEvent* event) override;
    /** 处理鼠标释放，结束拖动或点击操作。 */
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    /** 计算色标及刻度所在的布局区域。 */
    QRect legendArea() const;
    /** 从鼠标位置拾取色标上的数值。 */
    void pickValueAt(int y);
    /** 同步色标选中值的输入与显示。 */
    void updateValueDisplay();
    /** 根据当前映射模式刷新色标提示。 */
    void updateScaleToolTip();
    /** 计算指定刻度的数值。 */
    double tickValue(int index, int count) const;
    /** 生成色标刻度的文本列表。 */
    QStringList tickLabels(int count) const;

    ColorScheme m_scheme = ColorScheme::BlueToRed;
    ScaleMode m_scaleMode = ScaleMode::Linear;
    double m_minimum = 0.0;
    double m_maximum = 1.0;
    int m_tickCount = 11;
    QString m_title;
    double m_selectedValue = 0.0;
    bool m_hasSelection = false;
    bool m_dragging = false;
    QWidget* m_controls = nullptr;
    ColorBarValueSpinBox* m_valueSpinBox = nullptr;
    QCheckBox* m_linearCheck = nullptr;
    QCheckBox* m_logCheck = nullptr;
    QComboBox* m_colorSchemeCombo = nullptr;
};

Q_DECLARE_METATYPE(ColorBarPalette::Scheme)
Q_DECLARE_METATYPE(ColorBarScale::Mode)
