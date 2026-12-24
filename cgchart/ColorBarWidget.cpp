#include "ColorBarWidget.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDoubleValidator>
#include <QLocale>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QVector>
#include <qwt_color_map.h>
#include <qwt_interval.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

namespace
{
constexpr int margin = 8;
constexpr int barWidth = 28;
constexpr int tickLength = 6;
constexpr int labelGap = 4;
constexpr int titleGap = 8;
constexpr int controlGap = 8;

/** 根据数值及当前色标映射返回对应颜色。 */
QColor stopColor(const ColorBarPalette::Stop& stop)
{
    return QColor(stop.red, stop.green, stop.blue);
}

/** 将配色节点写入 Qwt 颜色映射。 */
void applyPalette(QwtLinearColorMap* map, ColorBarPalette::Scheme scheme)
{
    const auto stops = ColorBarPalette::stops(scheme);
    map->setColorInterval(stopColor(stops.front()), stopColor(stops.back()));
    map->setMode(QwtLinearColorMap::ScaledColors);
    for (std::size_t i = 1; i + 1 < stops.size(); ++i)
        map->addColorStop(stops[i].position, stopColor(stops[i]));
}

// A Qwt RGB map that first transforms physical Z into the same normalized
// coordinate used by the legend and its picker. The configured mapping is
// immutable, so concurrent Qwt rendering threads may use it safely.
class LogColorMap final : public QwtLinearColorMap
{
public:
    LogColorMap(double minimum, double maximum)
        : m_mapping(minimum, maximum, ColorBarScale::Mode::Log) {}

    /** 根据数值及当前色标映射返回对应颜色。 */
    QRgb rgb(const QwtInterval& interval, double value) const override
    {
        const double p = mappedPosition(interval, value);
        if (!std::isfinite(p))
            return 0u;
        return QwtLinearColorMap::rgb(QwtInterval(0.0, 1.0), p);
    }

    /** 根据数值及当前色标映射返回对应颜色。 */
    uint colorIndex(int numColors, const QwtInterval& interval, double value) const override
    {
        const double p = mappedPosition(interval, value);
        if (numColors <= 1 || !std::isfinite(p))
            return 0u;
        return QwtLinearColorMap::colorIndex(numColors, QwtInterval(0.0, 1.0), p);
    }

    // Qwt's optional indexed/table rendering must sample the *palette* at
    // uniform normalized positions, not apply the logarithm a second time.
    /** 按光强数值生成连续的颜色映射表。 */
    QVector<QRgb> colorTable(int numColors) const override
    {
        if (numColors <= 0)
            return {};
        QVector<QRgb> table(numColors);
        const QwtInterval unit(0.0, 1.0);
        for (int i = 0; i < numColors; ++i)
            table[i] = QwtLinearColorMap::rgb(unit, numColors == 1 ? 0.0 : double(i) / (numColors - 1));
        return table;
    }

    /** 按光强数值生成连续的颜色映射表。 */
    QVector<QRgb> colorTable256() const override { return colorTable(256); }

private:
    /** 根据映射规则计算数值的归一化位置。 */
    double mappedPosition(const QwtInterval& interval, double value) const
    {
        if (m_mapping.matches(interval.minValue(), interval.maxValue()))
            return m_mapping.position(value);
        return ColorBarScale::Mapping(interval.minValue(), interval.maxValue(),
                                      ColorBarScale::Mode::Log).position(value);
    }

    const ColorBarScale::Mapping m_mapping;
};
}

// Native Qt spin box, with scientific notation and range-relative stepping.
// Keep the unrounded selected value in the owning ColorBarWidget: simply
// focusing/leaving the five-decimal display must never round a picked sample.
class ColorBarValueSpinBox final : public QDoubleSpinBox
{
public:
    /** 构造色标数值编辑控件，初始化所需成员与默认状态。 */
    explicit ColorBarValueSpinBox(ColorBarWidget* owner, QWidget* parent)
        : QDoubleSpinBox(parent), m_owner(owner)
    {
        setLocale(QLocale::c());
        setDecimals(323);
        setRange(-std::numeric_limits<double>::max(),
                  std::numeric_limits<double>::max());
        setKeyboardTracking(false);
        setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        setAlignment(Qt::AlignLeft);
        setMinimumWidth(QFontMetrics(font()).horizontalAdvance("-1.23456e+308") + 34);

        // Record only actual user edits, not Qt's formatting of the display.
        connect(lineEdit(), &QLineEdit::textEdited, this, [this](const QString& text) {
            m_editedText = text;
            m_hasEdit = true;
        });
        connect(this, &QAbstractSpinBox::editingFinished, this, [this]() {
            commitEdit();
        });
    }

    /** 设置输入控件当前显示的样本数值。 */
    void setSample(double sample)
    {
        m_hasEdit = false;
        m_editedText.clear();
        const QSignalBlocker blocker(this);
        QDoubleSpinBox::setValue(sample);
        // Enforce the exact scientific representation of the owner's sample,
        // even for a tiny value below QDoubleSpinBox's fixed-point resolution.
        lineEdit()->setText(textFromValue(sample));
        update();
    }

protected:
    /** 将数值格式化为编辑器中的显示文本。 */
    QString textFromValue(double value) const override
    {
        return QString::number(value == 0.0 ? 0.0 : value, 'e', 5);
    }

    /** 解析输入文本并返回数值。 */
    double valueFromText(const QString& text) const override
    {
        bool ok = false;
        const double number = QLocale::c().toDouble(text.trimmed(), &ok);
        if (ok && std::isfinite(number))
            return number;
        return m_owner->selectedValue();
    }

    /** 检查编辑器输入是否符合数值约束。 */
    QValidator::State validate(QString& input, int& pos) const override
    {
        QDoubleValidator validator(-std::numeric_limits<double>::max(),
                                    std::numeric_limits<double>::max(), 323);
        validator.setNotation(QDoubleValidator::ScientificNotation);
        QLocale locale = QLocale::c();
        locale.setNumberOptions(QLocale::RejectGroupSeparator);
        validator.setLocale(locale);
        return validator.validate(input, pos);
    }

    /** 修正输入文本使其符合编辑器格式。 */
    void fixup(QString& input) const override
    {
        input = textFromValue(m_owner->selectedValue());
    }

    /** 根据当前值判断是否允许向上或向下步进。 */
    StepEnabled stepEnabled() const override
    {
        if (!m_owner || isReadOnly())
            return StepNone;
        StepEnabled result = StepNone;
        const double value = m_owner->selectedValue();
        if (value < m_owner->maximum()) result |= StepUpEnabled;
        if (value > m_owner->minimum()) result |= StepDownEnabled;
        return result;
    }

    /** 按指定步数调整编辑器数值。 */
    void stepBy(int steps) override
    {
        if (steps == 0)
            return;
        commitEdit();
        // An arrow step moves by 1% of the displayed color range. In Log
        // mode this is a log-space step, not a fixed raw-value increment.
        const double position = m_owner->normalizedPosition(m_owner->selectedValue());
        if (!std::isfinite(position))
            return;
        const double next = m_owner->valueAtPosition(
            std::min(std::max(position + steps * 0.01, 0.0), 1.0));
        m_owner->setSelectedValue(next);
        setSample(m_owner->selectedValue());
    }

private:
    /** 提交当前输入的色标数值。 */
    void commitEdit()
    {
        if (m_hasEdit)
        {
            const QString edited = m_editedText;
            m_hasEdit = false;
            bool ok = false;
            const double value = QLocale::c().toDouble(edited.trimmed(), &ok);
            if (ok && std::isfinite(value))
                m_owner->setSelectedValue(value);
        }
        // Restore canonical formatting, including after an invalid/partial edit.
        setSample(m_owner->selectedValue());
    }

    ColorBarWidget* m_owner;
    QString m_editedText;
    bool m_hasEdit = false;
};

/** 构造交互色标控件，初始化所需成员与默认状态。 */
ColorBarWidget::ColorBarWidget(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    // The top stretch is the custom-painted legend; real Qt controls occupy
    // the bottom (Value, Linear/Log, and the color scheme selector).
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(margin, margin, margin, margin);
    outerLayout->setSpacing(controlGap);
    outerLayout->addStretch(1);

    m_controls = new QWidget(this);
    auto* controlLayout = new QVBoxLayout(m_controls);
    controlLayout->setContentsMargins(0, 0, 0, 0);
    controlLayout->setSpacing(6);

    auto* valueLayout = new QHBoxLayout();
    valueLayout->setSpacing(6);
    auto* valueLabel = new QLabel(tr("Value"), m_controls);
    m_valueSpinBox = new ColorBarValueSpinBox(this, m_controls);
    m_valueSpinBox->setObjectName("colorBarValue");
    m_valueSpinBox->setAccessibleName(tr("Picked value"));
    valueLabel->setBuddy(m_valueSpinBox);
    valueLayout->addWidget(valueLabel);
    valueLayout->addWidget(m_valueSpinBox, 1);
    controlLayout->addLayout(valueLayout);

    auto* scaleLayout = new QHBoxLayout();
    scaleLayout->setSpacing(8);
    m_linearCheck = new QCheckBox(tr("Linear"), m_controls);
    m_logCheck = new QCheckBox(tr("Log"), m_controls);
    m_linearCheck->setObjectName("colorBarLinear");
    m_logCheck->setObjectName("colorBarLog");
    auto* modeGroup = new QButtonGroup(this);
    modeGroup->setExclusive(true);
    modeGroup->addButton(m_linearCheck);
    modeGroup->addButton(m_logCheck);
    m_linearCheck->setChecked(true);
    scaleLayout->addStretch(1);
    scaleLayout->addWidget(m_linearCheck);
    scaleLayout->addWidget(m_logCheck);
    scaleLayout->addStretch(1);
    controlLayout->addLayout(scaleLayout);

    // The palette selector belongs to the reusable ColorBarWidget rather than
    // any particular viewer. It also hides together with the whole legend.
    m_colorSchemeCombo = new QComboBox(m_controls);
    m_colorSchemeCombo->setObjectName("colorSchemeCombo");
    m_colorSchemeCombo->setAccessibleName(tr("Color scheme"));
    m_colorSchemeCombo->setToolTip(tr("Select the color palette"));
    m_colorSchemeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for (const auto scheme : ColorBarPalette::schemes())
        m_colorSchemeCombo->addItem(colorSchemeName(scheme), static_cast<int>(scheme));

    m_colorSchemeCombo->setCurrentIndex(m_colorSchemeCombo->findData(static_cast<int>(m_scheme)));
    controlLayout->addWidget(m_colorSchemeCombo);
    outerLayout->addWidget(m_controls);

    connect(m_colorSchemeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, [this](int index) {
            if (index >= 0)
                setColorScheme(static_cast<ColorScheme>(m_colorSchemeCombo->itemData(index).toInt()));
        });

    connect(m_linearCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked) setScaleMode(ScaleMode::Linear);
    });
    connect(m_logCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked) setScaleMode(ScaleMode::Log);
    });
    updateValueDisplay();
    updateScaleToolTip();
}

/** 根据当前或指定的配色方案创建 Qwt 色彩映射。 */
QwtLinearColorMap* ColorBarWidget::createColorMap(ColorScheme scheme)
{
    auto* map = new QwtLinearColorMap();
    applyPalette(map, scheme);
    return map;
}

/** 根据当前或指定的配色方案创建 Qwt 色彩映射。 */
QwtLinearColorMap* ColorBarWidget::createColorMap() const
{
    if (m_scaleMode == ScaleMode::Linear)
        return createColorMap(m_scheme);
    auto* map = new LogColorMap(m_minimum, m_maximum);
    applyPalette(map, m_scheme);
    return map;
}

/** 返回指定颜色方案的显示名称。 */
QString ColorBarWidget::colorSchemeName(ColorScheme scheme)
{
    switch (scheme)
    {
    case ColorScheme::BlackToWhiteColor:     return tr("Black to white (color)");
    case ColorScheme::WhiteToBlackColor:     return tr("White to black (color)");
    case ColorScheme::WhiteToBlackGrayScale: return tr("White to black (gray scale)");
    case ColorScheme::BlueToRed:             return tr("Blue to red");
    case ColorScheme::RedToBlue:             return tr("Red to blue");
    case ColorScheme::BlackToWhiteGrayScale: return tr("Black to white (gray scale)");
    }
    return QString();
}

/** 切换色标的颜色方案并刷新显示。 */
void ColorBarWidget::setColorScheme(ColorScheme scheme)
{
    if (!ColorBarPalette::isValid(scheme) || m_scheme == scheme)
        return;
    m_scheme = scheme;
    // Keep API calls and the built-in combo in sync without re-entering the slot.
    {
        const QSignalBlocker blocker(m_colorSchemeCombo);
        m_colorSchemeCombo->setCurrentIndex(
            m_colorSchemeCombo->findData(static_cast<int>(m_scheme)));
    }
    update();
    emit colorSchemeChanged(m_scheme);
}

/** 设置色标的线性或对数映射模式。 */
void ColorBarWidget::setScaleMode(ScaleMode mode)
{
    if (!ColorBarScale::isValid(mode) || m_scaleMode == mode)
        return;
    m_scaleMode = mode;
    {
        const QSignalBlocker blockLinear(m_linearCheck);
        const QSignalBlocker blockLog(m_logCheck);
        if (mode == ScaleMode::Linear)
            m_linearCheck->setChecked(true);
        else
            m_logCheck->setChecked(true);
    }
    updateScaleToolTip();
    updateValueDisplay();
    updateGeometry();
    update();
    emit scaleModeChanged(m_scaleMode);
}

/** 设置当前控件的数值范围。 */
bool ColorBarWidget::setRange(double minimum, double maximum)
{
    if (!ColorBarScale::Mapping(minimum, maximum, m_scaleMode).valid())
        return false;
    if (m_minimum != minimum || m_maximum != maximum)
    {
        const double previous = selectedValue();
        m_minimum = minimum;
        m_maximum = maximum;
        updateValueDisplay();
        updateScaleToolTip();
        updateGeometry();
        update();
        emit rangeChanged(m_minimum, m_maximum);
        if (selectedValue() != previous)
            emit selectedValueChanged(selectedValue());
    }
    return true;
}

/** 设置色标显示的刻度数量。 */
void ColorBarWidget::setTickCount(int count)
{
    count = std::min(std::max(count, 2), 21);
    if (m_tickCount != count)
    {
        m_tickCount = count;
        updateGeometry();
        update();
    }
}

/** 设置图表或色标标题。 */
void ColorBarWidget::setTitle(const QString& title)
{
    if (m_title != title)
    {
        m_title = title;
        updateGeometry();
        update();
    }
}

/** 将数值映射为色标上的归一化位置。 */
double ColorBarWidget::normalizedPosition(double value) const
{
    return ColorBarScale::Mapping(m_minimum, m_maximum, m_scaleMode).position(value);
}

/** 将色标归一化位置反算为实际数值。 */
double ColorBarWidget::valueAtPosition(double position) const
{
    return ColorBarScale::Mapping(m_minimum, m_maximum, m_scaleMode).valueAt(position);
}

/** 更新色标选中值并刷新相关显示。 */
bool ColorBarWidget::setSelectedValue(double value)
{
    if (!std::isfinite(value))
        return false;
    if (m_hasSelection && m_selectedValue == value)
        return true;
    m_selectedValue = value == 0.0 ? 0.0 : value;
    m_hasSelection = true;
    updateValueDisplay();
    update();
    emit selectedValueChanged(m_selectedValue);
    return true;
}

/** 清除色标选中值。 */
void ColorBarWidget::clearSelectedValue()
{
    if (!m_hasSelection)
        return;
    m_hasSelection = false;
    updateValueDisplay();
    update();
    emit selectedValueChanged(selectedValue());
}

/** 同步色标选中值的输入与显示。 */
void ColorBarWidget::updateValueDisplay()
{
    const double value = selectedValue();
    m_valueSpinBox->setSample(value);
    // A sample outside a manually narrowed range is still shown faithfully.
    if (m_hasSelection && (value < m_minimum || value > m_maximum))
        m_valueSpinBox->setToolTip(tr("Picked value is outside the color range; the marker is clamped to the endpoint."));
    else if (m_hasSelection)
        m_valueSpinBox->setToolTip(tr("Picked value: %1. Edit the value or use the arrows to move along the color bar.").arg(QString::number(value, 'g', 17)));
    else
        m_valueSpinBox->setToolTip(tr("Click or drag on the color bar, click a deformation map, or enter a value."));
}

/** 根据当前映射模式刷新色标提示。 */
void ColorBarWidget::updateScaleToolTip()
{
    m_linearCheck->setToolTip(tr("Linear scale: equal distances correspond to equal value differences."));
    if (m_minimum > 0.0)
        m_logCheck->setToolTip(tr("Logarithmic scale: equal distances correspond to equal positive value ratios."));
    else if (m_maximum < 0.0)
        m_logCheck->setToolTip(tr("Mirrored logarithmic scale for negative values."));
    else
        m_logCheck->setToolTip(tr("Signed-log scale for a range containing zero (linear near zero, logarithmic away from zero)."));
}

/** 计算指定刻度的数值。 */
double ColorBarWidget::tickValue(int index, int count) const
{
    return valueAtPosition(double(index) / double(count - 1));
}

/** 生成色标刻度的文本列表。 */
QStringList ColorBarWidget::tickLabels(int count) const
{
    QStringList labels;
    for (int precision = 2; precision <= 16; ++precision)
    {
        labels.clear();
        bool distinct = true;
        for (int i = 0; i < count; ++i)
        {
            const double value = tickValue(i, count);
            const QString label = QString::number(value == 0.0 ? 0.0 : value,
                                                  'e', precision);
            if (!labels.isEmpty() && labels.last() == label)
                distinct = false;
            labels.append(label);
        }
        if (distinct)
            break;
    }
    return labels;
}

/** 返回控件所需的最小建议尺寸。 */
QSize ColorBarWidget::minimumSizeHint() const
{
    const QFontMetrics fm(font());
    int textWidth = 0;
    for (int count = 2; count <= m_tickCount; ++count)
        for (const auto& label : tickLabels(count))
            textWidth = std::max(textWidth, fm.horizontalAdvance(label));

    const QSize controlsSize = m_controls ? m_controls->minimumSizeHint() : QSize(0, 0);
    const int width = std::max({barWidth + tickLength + labelGap + textWidth,
                                fm.horizontalAdvance(m_title), controlsSize.width()}) + 2 * margin;
    const int titleHeight = m_title.isEmpty() ? 0 : fm.height() + titleGap;
    return QSize(width, 2 * margin + titleHeight + 3 * fm.height() + 2
                          + controlGap + controlsSize.height());
}

/** 返回控件的建议布局尺寸。 */
QSize ColorBarWidget::sizeHint() const
{
    const QSize minimum = minimumSizeHint();
    return QSize(minimum.width(), std::max(minimum.height(), 360));
}

/** 计算色标及刻度所在的布局区域。 */
QRect ColorBarWidget::legendArea() const
{
    QRect area = rect().adjusted(margin, margin, -margin, -margin);
    if (m_controls)
        area.setBottom(m_controls->geometry().top() - controlGap - 1);
    return area;
}

/** 计算色标渐变区域的绘制矩形。 */
QRect ColorBarWidget::colorBarRect() const
{
    const QRect area = legendArea();
    const QFontMetrics fm(font());
    int top = area.top();
    if (!m_title.isEmpty())
        top += fm.height() + titleGap;
    top += (fm.height() + 1) / 2;
    const int bottom = area.bottom() - (fm.height() + 1) / 2;
    if (bottom <= top || area.width() < barWidth)
        return QRect();
    return QRect(area.left(), top, barWidth, bottom - top + 1);
}

/** 使用 QPainter 绘制控件的内容。 */
void ColorBarWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    const QFontMetrics fm(font());
    const QColor textColor = palette().color(QPalette::WindowText);
    painter.setPen(textColor);

    const QRect area = legendArea();
    if (!m_title.isEmpty())
        painter.drawText(QRect(area.left(), area.top(), area.width(), fm.height()),
                         Qt::AlignHCenter | Qt::AlignVCenter, m_title);

    const QRect bar = colorBarRect();
    if (bar.isEmpty())
        return;
    const int height = bar.height() - 1;

    // The strip is a uniform palette, not a second numeric log transform.
    // Only the independently computed tick values and pick mapping vary by mode.
    QImage strip(1, height + 1, QImage::Format_RGB32);
    const std::unique_ptr<QwtLinearColorMap> map(createColorMap(m_scheme));
    const QwtInterval unitInterval(0.0, 1.0);
    for (int y = 0; y <= height; ++y)
        strip.setPixel(0, y, map->rgb(unitInterval, 1.0 - double(y) / height));
    painter.drawImage(bar, strip);
    painter.drawRect(bar.adjusted(0, 0, -1, -1));

    const int count = std::min(m_tickCount,
                               std::max(2, height / (fm.height() + 4) + 1));
    const auto labels = tickLabels(count);
    const int tickStart = bar.right() + 1;
    const int labelStart = tickStart + tickLength + labelGap;
    for (int i = 0; i < count; ++i)
    {
        const int y = bar.bottom() - qRound(double(i) * height / (count - 1));
        painter.drawLine(tickStart, y, tickStart + tickLength, y);
        painter.drawText(QRect(labelStart, y - fm.height() / 2,
                               std::max(0, area.right() - labelStart + 1), fm.height()),
                         Qt::AlignLeft | Qt::AlignVCenter, labels.at(i));
    }

    if (m_hasSelection)
    {
        const int y = bar.bottom() - qRound(normalizedPosition(m_selectedValue) * height);
        // Contrasting pick marker remains visible on all six palettes.
        painter.setPen(QPen(Qt::black, 3));
        painter.drawLine(bar.left(), y, bar.right(), y);
        painter.setPen(QPen(Qt::white, 1));
        painter.drawLine(bar.left(), y, bar.right(), y);
    }
}

/** 从鼠标位置拾取色标上的数值。 */
void ColorBarWidget::pickValueAt(int y)
{
    const QRect bar = colorBarRect();
    if (bar.height() < 2)
        return;
    const double p = double(bar.bottom() - y) / double(bar.height() - 1);
    setSelectedValue(valueAtPosition(std::min(std::max(p, 0.0), 1.0)));
}

/** 处理鼠标按下，记录交互起点或拾取位置。 */
void ColorBarWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && colorBarRect().contains(event->pos()))
    {
        m_dragging = true;
        pickValueAt(event->pos().y());
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

/** 处理鼠标移动，更新拖动、平移或拾取状态。 */
void ColorBarWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging && (event->buttons() & Qt::LeftButton))
    {
        pickValueAt(event->pos().y());
        event->accept();
        return;
    }
    if (!(event->buttons() & Qt::LeftButton))
        m_dragging = false;
    QWidget::mouseMoveEvent(event);
}

/** 处理鼠标释放，结束拖动或点击操作。 */
void ColorBarWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_dragging && event->button() == Qt::LeftButton)
    {
        m_dragging = false;
        pickValueAt(event->pos().y());
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}
