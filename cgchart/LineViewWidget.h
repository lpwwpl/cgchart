#ifndef LINEVIEWWIDGET_H
#define LINEVIEWWIDGET_H
#include "FieldGlyphWidget.h"
class LineViewWidget : public FieldGlyphWidget {
public:
    /** 构造线段视场视图，初始化所需成员与默认状态。 */
    explicit LineViewWidget(QWidget* parent=nullptr);
};
#endif
