#include "ugtoggle.h"

#include <math.h>
#include <algorithm>

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

#include "ultragui.h"

using namespace gui;

//=========================================================
UGToggle::UGToggle(QWidget* parent)
    : ButtonLogic(parent),
      m_slideAnimation(0),
      m_animationMax(0),
      m_timer(this),
      m_path(),
      m_onText(),
      m_offText()
{
    setToggleMode(true);
    m_timer.setInterval(20);
    connect(&m_timer, SIGNAL(timeout()), this, SLOT(_onTimerTick()));
}
//=========================================================
UGToggle::~UGToggle() { m_timer.stop(); }
//=========================================================
void UGToggle::setState(bool state) { forceState(state); }
//=========================================================
void UGToggle::setOnText(const QString& text)
{
    if (m_onText == text) return;
    m_textSize = QSize();
    m_onText = text;
    update();
}
//=========================================================
void UGToggle::setOffText(const QString& text)
{
    if (m_offText == text) return;
    m_textSize = QSize();
    m_offText = text;
    update();
}
//=========================================================
void UGToggle::_onTimerTick()
{
    const qint64 steps = m_timer.takeSteps();
    for (qint64 step = 0; step < steps && m_timer.isActive(); ++step)
    {
        const unsigned int target = isActive() ? m_animationMax : 0;
        if (m_slideAnimation == target)
        {
            m_timer.stop();
            break;
        }
        const unsigned int diff = m_slideAnimation > target ? m_slideAnimation - target : target - m_slideAnimation;
        const unsigned int increment = static_cast<unsigned int>(std::ceil(diff / 5.0f));
        if (m_slideAnimation < target) m_slideAnimation += increment;
        else m_slideAnimation -= increment;
    }
    if (steps) update();
}
//=========================================================
void UGToggle::paintEvent(QPaintEvent* event)
{
    (void)event;
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.fillPath(m_path, UltraGui::transient(palette().base().color(), palette().accent().color(),
                                                 (m_animationMax ? ((float)m_slideAnimation / (float)m_animationMax) * 255.0f : 0.0f)));

    painter.setPen(QPen(Qt::PenStyle::NoPen));
    painter.setBrush(palette().alternateBase());
    float cursorDimension = (float)height() / (isHovering() ? 3.0f : 4.0f);
    painter.drawEllipse(QPointF((float)height() / 2.0f + (float)m_slideAnimation, (float)height() / 2.0f),
                        cursorDimension, cursorDimension);

    const int textAreaWidth = width() - height();
    if (textAreaWidth > 0)
    {
        if (m_textSize != size() || m_textFont != font())
        {
            m_textSize = size();
            m_textFont = font();
            const QFontMetrics metrics(font());
            m_elidedOnText = metrics.elidedText(m_onText, Qt::ElideRight, textAreaWidth);
            m_elidedOffText = metrics.elidedText(m_offText, Qt::ElideRight, textAreaWidth);
        }
        const int offset = static_cast<int>(m_slideAnimation);
        const QRect onTextArea(offset - textAreaWidth, 0, textAreaWidth, height());
        const QRect offTextArea(height() + offset, 0, textAreaWidth, height());

        painter.save();
        painter.setClipPath(m_path);
        painter.setFont(font());

        if (!m_onText.isEmpty())
        {
            painter.setPen(palette().highlightedText().color());
            painter.drawText(onTextArea, Qt::AlignCenter, m_elidedOnText);
        }

        if (!m_offText.isEmpty())
        {
            painter.setPen(palette().text().color());
            painter.drawText(offTextArea, Qt::AlignCenter, m_elidedOffText);
        }

        painter.restore();
    }
}
//=========================================================
void UGToggle::resizeEvent(QResizeEvent* event)
{
    m_animationMax = std::max(0, width() - height());
    m_slideAnimation = std::min(m_slideAnimation, m_animationMax);
    m_path         = QPainterPath(QPoint(height() / 2, 0));
    m_path.lineTo(width() - (height() / 2), 0);
    m_path.arcTo(QRect(width() - height(), 0, height(), height()), 90, -180);
    m_path.lineTo(height() / 2, height());
    m_path.arcTo(QRect(0, 0, height(), height()), -90, -180);
}
//=========================================================
void UGToggle::stateChange(bool newState) { m_timer.start(); }
//=========================================================
