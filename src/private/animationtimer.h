#ifndef ULTRAGUI_ANIMATIONTIMER_H
#define ULTRAGUI_ANIMATIONTIMER_H

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>
#include <QPointer>
#include "ultragui_global.h"

namespace gui::detail
{
// Internal timer: logical animation time is separate from the paint cadence.
// isActive() includes a requested animation that is suspended while hidden.
class ULTRAGUI_EXPORT AnimationTimer : public QTimer
{
public:
    explicit AnimationTimer(QWidget* owner);
    void setInterval(int milliseconds);
    void start();
    void start(int milliseconds);
    void stop();
    bool isActive() const { return m_requested; }
    qint64 takeSteps();

protected:
    bool eventFilter(QObject* object, QEvent* event) override;

private:
    void synchronize();
    void collectElapsed();
    QWidget* m_owner;
    QPointer<QWidget> m_window;
    QElapsedTimer m_elapsed;
    qint64 m_pendingNs = 0;
    int m_stepMs = 20;
    bool m_requested = false;
};
}  // namespace gui::detail
#endif
