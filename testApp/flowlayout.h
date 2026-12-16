#ifndef ULTRAGUI_FLOWLAYOUT_H
#define ULTRAGUI_FLOWLAYOUT_H

#include <QLayout>
#include <QWidget>
#include <algorithm>

// Minimum width is independent of column count, so desktop layouts can shrink
// to portrait. Geometry is assigned exclusively through QLayout.
class FlowLayout final : public QLayout
{
public:
    explicit FlowLayout(QWidget* parent = nullptr, int cardWidth = 0, int maxColumns = 2)
        : QLayout(parent), m_cardWidth(cardWidth), m_maxColumns(maxColumns)
    {
        setContentsMargins(0, 0, 0, 0);
        setSpacing(cardWidth ? 16 : 8);
    }
    ~FlowLayout() override { while (auto* item = takeAt(0)) delete item; }
    void addItem(QLayoutItem* item) override { m_items.append(item); invalidate(); }
    void moveItem(int from, int to) { m_items.move(from, to); invalidate(); }
    int count() const override { return m_items.size(); }
    QLayoutItem* itemAt(int index) const override { return m_items.value(index); }
    QLayoutItem* takeAt(int index) override
    {
        if (index < 0 || index >= m_items.size()) return nullptr;
        return m_items.takeAt(index);
    }
    Qt::Orientations expandingDirections() const override { return Qt::Horizontal; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override { return arrange(QRect(0, 0, width, 0), false); }
    QSize minimumSize() const override
    {
        QSize result;
        for (auto* item : m_items) result = result.expandedTo(item->minimumSize());
        const auto margins = contentsMargins();
        return result + QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
    }
    QSize sizeHint() const override { return minimumSize(); }
    void setGeometry(const QRect& rect) override { QLayout::setGeometry(rect); arrange(rect, true); }

private:
    int arrange(QRect rect, bool apply) const
    {
        const auto margins = contentsMargins();
        rect.adjust(margins.left(), margins.top(), -margins.right(), -margins.bottom());
        const int available = std::max(1, rect.width());
        const int gap = spacing();
        const int columns = m_cardWidth ? std::clamp((available + gap) / (m_cardWidth + gap), 1, m_maxColumns) : 1;
        const int cardSize = (available - (columns - 1) * gap) / columns;
        int x = rect.x(), y = rect.y(), rowHeight = 0;
        for (auto* item : m_items)
        {
            if (item->isEmpty()) continue;
            const int width = m_cardWidth ? cardSize : std::min(available, item->sizeHint().width());
            const int height = item->hasHeightForWidth() ? item->heightForWidth(width) : item->sizeHint().height();
            if (x != rect.x() && x + width > rect.x() + available)
            {
                x = rect.x();
                y += rowHeight + gap;
                rowHeight = 0;
            }
            if (apply) item->setGeometry(QRect(x, y, width, std::max(height, item->minimumSize().height())));
            x += width + gap;
            rowHeight = std::max(rowHeight, std::max(height, item->minimumSize().height()));
        }
        return y + rowHeight - rect.y() + margins.top() + margins.bottom();
    }
    QList<QLayoutItem*> m_items;
    int m_cardWidth, m_maxColumns;
};
#endif
