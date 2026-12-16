#include "animationtimer.h"

#include <QEvent>
#include <QGuiApplication>
#include <algorithm>

using namespace gui::detail;

AnimationTimer::AnimationTimer(QWidget* owner)
    : QTimer(owner), m_owner(owner)
{
    setTimerType(Qt::PreciseTimer);  // Coarse timers may wake before the frame limit.
    setInterval(m_stepMs);
    owner->installEventFilter(this);
    synchronize();
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
            [this](Qt::ApplicationState) { synchronize(); });
}

void AnimationTimer::collectElapsed()
{
    if (!m_elapsed.isValid()) return;
    m_pendingNs += m_elapsed.nsecsElapsed();
    m_elapsed.start();
}

void AnimationTimer::setInterval(int milliseconds)
{
    collectElapsed();
    m_stepMs = std::max(1, milliseconds);
    QTimer::setInterval(std::max(m_stepMs, (1000 + ULTRAGUI_MAX_FPS - 1) / ULTRAGUI_MAX_FPS));
}

void AnimationTimer::start(int milliseconds)
{
    setInterval(milliseconds);
    start();
}

void AnimationTimer::start()
{
    m_requested = true;
    synchronize();
}

void AnimationTimer::stop()
{
    m_requested = false;
    QTimer::stop();
    m_elapsed.invalidate();
    m_pendingNs = 0;
}

void AnimationTimer::synchronize()
{
    QWidget* window = m_owner->window();
    if (m_window != window)
    {
        if (m_window && m_window != m_owner) m_window->removeEventFilter(this);
        m_window = window;
        if (window != m_owner) window->installEventFilter(this);
    }
    const auto state = QGuiApplication::applicationState();
    const bool running = m_requested && m_owner->isVisible() && !m_owner->window()->isMinimized()
                         && state != Qt::ApplicationHidden && state != Qt::ApplicationSuspended;
    if (running && !QTimer::isActive())
    {
        m_elapsed.start();
        QTimer::start();
    }
    else if (!running && QTimer::isActive())
    {
        collectElapsed();
        m_elapsed.invalidate();
        QTimer::stop();
    }
}

qint64 AnimationTimer::takeSteps()
{
    if (!QTimer::isActive()) return 0;
    collectElapsed();
    const qint64 stepNs = qint64(m_stepMs) * 1000000;
    const qint64 steps = m_pendingNs / stepNs;
    m_pendingNs %= stepNs;
    return steps;
}

bool AnimationTimer::eventFilter(QObject* object, QEvent* event)
{
    if ((object == m_owner || object == m_window)
        && (event->type() == QEvent::Show || event->type() == QEvent::Hide
            || event->type() == QEvent::WindowStateChange || event->type() == QEvent::ParentChange))
    {
        synchronize();
        // Child spontaneous show events can precede the window's final state.
        if (event->type() == QEvent::WindowStateChange)
            QTimer::singleShot(0, this, [this] { synchronize(); });
    }
    return false;
}
