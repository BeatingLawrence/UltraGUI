#include "ugloadingbar.h"

#include <math.h>

#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QStaticText>
#include <algorithm>
#include <cmath>

using namespace gui;

const int UGLoadingBar::RefreshPeriodMs(20);

//=========================================================
UGLoadingBar::UGLoadingBar(QWidget* parent)
    : QWidget(parent),
      m_timer(this),
      m_setPoint(0),
      m_progress(0),
      m_pixels(0),
      m_rounded(false),
      m_drawBackGround(true)
{
    setAutoFillBackground(false);
    connect(&m_timer, SIGNAL(timeout()), this, SLOT(_onTimerTick()));
    m_timer.setInterval(UGLoadingBar::RefreshPeriodMs);
}
//=========================================================
UGLoadingBar::~UGLoadingBar() { m_timer.stop(); }
//=========================================================
void UGLoadingBar::setProgressBar(int status)
{
    const auto target = static_cast<uint32_t>(std::clamp(status, 0, 1000));
    if (m_setPoint == target && m_progress == target) return;
    m_setPoint = target;

    if (!m_timer.isActive()) m_timer.start();
}
//=========================================================
void UGLoadingBar::setProgressBarToZero()
{
    const uint8_t previousPercentage = m_progress / 10;
    m_timer.stop();
    m_progress = 0;
    m_setPoint = 0;
    m_pixels   = 0;
    update();

    if (previousPercentage != 0) emit onPercentageChange(0);
}
//=========================================================
void UGLoadingBar::_onTimerTick()
{
    const qint64 steps = m_timer.takeSteps();
    const uint8_t previousPercentage = m_progress / 10;
    for (qint64 step = 0; step < steps && m_timer.isActive(); ++step)
    {
        const uint32_t difference = m_setPoint > m_progress ? m_setPoint - m_progress : m_progress - m_setPoint;
        const uint32_t increment = (difference + 9) / 10;
        if (m_setPoint > m_progress) m_progress += increment;
        else if (m_setPoint < m_progress) m_progress -= increment;
        else m_timer.stop();
    }
    const uint8_t percentage = m_progress / 10;
    if (previousPercentage != percentage) emit onPercentageChange(percentage);
    if (steps) update();
}
//=========================================================
void UGLoadingBar::paintEvent(QPaintEvent* event)
{
    (void)event;
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (m_rounded)
    {
        painter.setRenderHint(QPainter::Antialiasing, true);
    }

    const float factor = m_progress / 1000.0f;
    m_pixels = std::max(0, m_rounded ? width() - height() : width()) * factor;
    const bool geometryChanged = m_geometrySize != size() || m_geometryRounded != m_rounded;
    if (geometryChanged)
    {
        m_geometrySize = size();
        m_geometryRounded = m_rounded;
        m_backgroundPath.clear();
        if (m_rounded)
        {
            m_backgroundPath.moveTo(QPoint(height() / 2, 0));
            m_backgroundPath.lineTo(width() - 1 - height() / 2, 0);
            m_backgroundPath.arcTo(QRect(width() - 1 - height(), 0, height(), height()), 90, -180);
            m_backgroundPath.lineTo(height() / 2, height());
            m_backgroundPath.arcTo(QRect(0, 0, height(), height()), -90, -180);
        }
        else m_backgroundPath.addRect(rect());
    }
    if (geometryChanged || m_geometryPixels != m_pixels)
    {
        m_geometryPixels = m_pixels;
        m_barPath.clear();
        if (m_pixels)
        {
            if (m_rounded)
            {
                m_barPath.moveTo(QPoint(height() / 2, 0));
                m_barPath.lineTo(m_pixels - 1 + height() / 2, 0);
                m_barPath.arcTo(QRect(m_pixels - 1, 0, height(), height()), 90, -180);
                m_barPath.lineTo(height() / 2, height());
                m_barPath.arcTo(QRect(0, 0, height(), height()), -90, -180);
            }
            else m_barPath.addRect(QRect(0, 0, m_pixels, height()));
        }
    }
    if (m_drawBackGround) painter.fillPath(m_backgroundPath, palette().base());
    if (m_pixels) painter.fillPath(m_barPath, palette().accent());

    painter.end();
}
//=========================================================
