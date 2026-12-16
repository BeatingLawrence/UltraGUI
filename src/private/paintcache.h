#ifndef ULTRAGUI_PAINTCACHE_H
#define ULTRAGUI_PAINTCACHE_H

#include <QPainter>
#include <QPixmap>
#include <QWidget>
#include <cmath>

namespace gui::detail
{
// Rasterize only layers that do not change with the current animation/sample.
// Check the full palette/font and the actual paint transform, including HiDPI.
class PaintCache
{
public:
    void invalidate() { m_dirty = true; }
    template <typename Draw>
    void paint(QPainter& target, const QWidget& widget, Draw draw, QRect bounds = QRect())
    {
        if (bounds.isNull()) bounds = widget.rect();
        const qreal ratio = std::max(widget.devicePixelRatioF(),
            std::hypot(target.deviceTransform().m11(), target.deviceTransform().m12()));
        if (m_dirty || m_size != widget.size() || m_bounds != bounds || m_font != widget.font()
            || m_palette != widget.palette() || m_foregroundRole != widget.foregroundRole()
            || m_backgroundRole != widget.backgroundRole() || !qFuzzyCompare(m_ratio, ratio))
        {
            m_size = widget.size();
            m_bounds = bounds;
            m_font = widget.font();
            m_palette = widget.palette();
            m_foregroundRole = widget.foregroundRole();
            m_backgroundRole = widget.backgroundRole();
            m_ratio = ratio;
            const QSize pixels(qCeil(bounds.width() * ratio), qCeil(bounds.height() * ratio));
            if (m_image.size() != pixels || !qFuzzyCompare(m_image.devicePixelRatioF(), ratio))
            {
                m_image = QPixmap(pixels);
                m_image.setDevicePixelRatio(ratio);
            }
            m_image.fill(Qt::transparent);
            QPainter painter(&m_image);
            // Match QWidget::initPainter, not QPixmap's default black pen.
            painter.setFont(QFont(widget.font(), &widget));
            painter.setPen(QPen(widget.palette().brush(widget.foregroundRole()), 1));
            painter.setBackground(widget.palette().brush(widget.backgroundRole()));
            painter.translate(-bounds.topLeft());
            draw(painter);
            m_dirty = false;
        }
        target.drawPixmap(bounds.topLeft(), m_image);
    }

private:
    QPixmap m_image;
    QSize m_size;
    QRect m_bounds;
    QFont m_font;
    QPalette m_palette;
    QPalette::ColorRole m_foregroundRole = QPalette::NoRole, m_backgroundRole = QPalette::NoRole;
    qreal m_ratio = 0;
    bool m_dirty = true;
};
}  // namespace gui::detail
#endif
