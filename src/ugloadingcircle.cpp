#include "ugloadingcircle.h"

#include <algorithm>
#include <cmath>
#include <QPainter>
#include <QResizeEvent>

using namespace gui;

void UGLoadingCircle::_tick()
{
    const qint64 steps = m_timer.takeSteps();
    for (qint64 step = 0; step < steps && m_timer.isActive(); ++step)
    {
        if (m_ccw)
        {
            m_animation -= m_toSum;

            if (m_animation <= 0)
            {
                m_animation = 359;
            }
        }
        else
        {
            m_animation += m_toSum;

            if (m_animation >= 359)
            {
                m_animation = 0;
            }
        }

    }
    if (steps) update();
}
//=========================================================
void UGLoadingCircle::paintEvent(QPaintEvent* event)
{
    (void)event;

    if (!m_loading)
    {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.setPen(QPen(palette().windowText().color(), m_penWidth, Qt::SolidLine, Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);

    const int startAngle16 = (m_ccw ? m_animation : -m_animation) * 16;
    const int spanAngle16  = (m_ccw ? m_spanDegrees : -m_spanDegrees) * 16;
    painter.drawArc(m_arcRect, startAngle16, spanAngle16);
}
//=========================================================
void UGLoadingCircle::_updateGeometry()
{
    const int minSide = std::max(1, std::min(width(), height()));
    m_penWidth = std::max(1, minSide / 10);
    const qreal side = std::max<qreal>(1, minSide - m_penWidth - 2);
    m_arcRect = QRectF(0, 0, side, side);
    m_arcRect.moveCenter(QPointF(width() / 2.0, height() / 2.0));
}

void UGLoadingCircle::resizeEvent(QResizeEvent* event)
{
    _updateGeometry();
    QWidget::resizeEvent(event);
}
//=========================================================
UGLoadingCircle::UGLoadingCircle(QWidget* parent)
    : QWidget(parent),
      m_timer(this),
      m_loading(false),
      m_progress(75),
      m_animation(0),
      m_toSum(4),
      m_ccw(false)
{
    _updateGeometry();
    m_timer.setInterval(10);
    connect(&m_timer, SIGNAL(timeout()), this, SLOT(_tick()));
}
//=========================================================
void UGLoadingCircle::setLoading(bool state)
{
    if (m_loading == state) return;
    m_loading = state;
    update();

    if (state)
    {
        m_timer.start();
    }
    else
    {
        m_timer.stop();
    }
}
//=========================================================
void UGLoadingCircle::setProgress(uint8_t progress)
{
    progress = std::min<uint8_t>(progress, 100);
    if (m_progress == progress) return;
    m_progress = progress;
    m_spanDegrees = progress >= 100 ? 360 : std::max(1, static_cast<int>(std::round((progress / 100.0f) * 359.0f)));
    update();
}
//=========================================================
void UGLoadingCircle::setPixmap(const QPixmap& pixmap)
{
    (void)pixmap;
}
//=========================================================
void UGLoadingCircle::setSpeed(uint32_t speed)
{
    m_toSum = static_cast<uint8_t>(std::max<uint32_t>(1, static_cast<uint32_t>(std::ceil(speed / 100.0f))));
}
//=========================================================
