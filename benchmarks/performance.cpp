#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSysInfo>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <iostream>

#include "ugbutton.h"
#include "ugframe.h"
#include "ugloadingcircle.h"
#include "ugloadingdots.h"
#include "ugloadingsquares.h"
#include "ugoscilloscope.h"
#include "ugplotter.h"
#include "ugsegdisplay.h"
#include "ugtoggle.h"

namespace
{
QImage imageFor(QWidget& widget, qreal dpr = 1)
{
    QImage image(widget.size() * dpr, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(dpr);
    image.fill(Qt::transparent);
    return image;
}

template <typename Change>
QJsonObject measure(QWidget& widget, Change change)
{
    widget.resize(640, 240);
    QImage image = imageFor(widget);
    for (int i = 0; i < 10; ++i) widget.render(&image);
    QVector<double> times;
    for (int i = 0; i < 200; ++i)
    {
        change(i);
        QElapsedTimer clock;
        clock.start();
        widget.render(&image);
        times.push_back(clock.nsecsElapsed() / 1000000.0);
    }
    std::sort(times.begin(), times.end());
    return {{"median_ms", times[times.size() / 2]}, {"p95_ms", times[times.size() * 95 / 100]}};
}

struct EventCounter : QObject
{
    QObject* ignored = nullptr;
    int timers = 0;
    int paints = 0;
    bool eventFilter(QObject* object, QEvent* event) override
    {
        if (object == ignored) return false;
        if (event->type() == QEvent::Timer) ++timers;
        if (event->type() == QEvent::Paint) ++paints;
        return false;
    }
};

QJsonObject animations(bool visible)
{
    QWidget panel;
    panel.resize(420, 160);
    for (int i = 0; i < 4; ++i)
    {
        auto* circle = new gui::UGLoadingCircle(&panel);
        circle->setGeometry(i * 100, 0, 40, 40);
        circle->setSpeed(240);
        circle->setLoading();
        auto* dots = new gui::UGLoadingDots(&panel);
        dots->setGeometry(i * 100, 50, 40, 40);
        dots->setLoading();
        auto* squares = new gui::UGLoadingSquares(&panel);
        squares->setGeometry(i * 100, 100, 40, 40);
        squares->setLoading();
    }
    if (visible) panel.show();
    QApplication::processEvents();
    QVector<double> gaps;
    QElapsedTimer heartbeatClock;
    QTimer heartbeat;
    heartbeat.setTimerType(Qt::PreciseTimer);
    heartbeat.setInterval(10);
    QObject::connect(&heartbeat, &QTimer::timeout, [&] {
        gaps.push_back(heartbeatClock.nsecsElapsed() / 1000000.0);
        heartbeatClock.start();
    });
    heartbeatClock.start();
    heartbeat.start();
    EventCounter counter;
    counter.ignored = &heartbeat;
    qApp->installEventFilter(&counter);
    QEventLoop loop;
    QElapsedTimer clock;
    clock.start();
    QTimer::singleShot(1200, &loop, &QEventLoop::quit);
    loop.exec();
    qApp->removeEventFilter(&counter);
    std::sort(gaps.begin(), gaps.end());
    return {{"elapsed_ms", clock.elapsed()}, {"timer_events", counter.timers - 1}, {"paint_events", counter.paints},
        {"heartbeat_p95_ms", gaps.isEmpty() ? 0 : gaps[gaps.size() * 95 / 100]},
        {"heartbeat_max_ms", gaps.isEmpty() ? 0 : gaps.back()}};
}

void snapshots(const QString& dir)
{
    QDir().mkpath(dir);
    gui::UGPlotter plotter;
    plotter.setName("Signal");
    for (int i = 0; i < 40; ++i) plotter.add(std::sin(i / 5.0f));
    gui::UGOscilloscope scope;
    QVector<float> frame;
    for (int i = 0; i < 241; ++i) frame.push_back(std::sin(i / 15.0f));
    scope.setFrame(frame, 120);
    scope.setSampleWindow(10, 241, 120);
    gui::UGFrame border;
    border.setTitle("A long frame title", Qt::AlignRight);
    gui::UGButton button;
    button.setText("UltraGUI");
    button.setBorderRadius(5);
    gui::UGToggle toggle;
    toggle.setOnText("ON");
    toggle.setOffText("OFF");
    gui::UGSegDisplay display;
    display.setValue(-12.34f);
    display.setUnit("Volt");
    const QList<QPair<QString, QWidget*>> widgets = {{"plotter", &plotter}, {"scope", &scope},
        {"frame", &border}, {"button", &button}, {"toggle", &toggle}, {"display", &display}};
    for (const auto& entry : widgets)
      for (bool dark : {false, true})
      {
        if (dark)
        {
            QPalette palette = entry.second->palette();
            palette.setColor(QPalette::Button, QColor(0x1e1e1e));
            palette.setColor(QPalette::ButtonText, Qt::white);
            palette.setColor(QPalette::WindowText, Qt::white);
            palette.setColor(QPalette::Base, QColor(0x3e3e3e));
            palette.setColor(QPalette::Text, Qt::white);
            palette.setColor(QPalette::AlternateBase, QColor(0x5e5e5e));
            palette.setColor(QPalette::Window, QColor(0x212121));
            entry.second->setPalette(palette);
        }
        for (int dpr : {1, 2})
        {
            entry.second->resize(320, entry.first == "toggle" || entry.first == "button" ? 50 : 180);
            QImage image = imageFor(*entry.second, dpr);
            entry.second->render(&image);
            image.save(dir + '/' + entry.first + (dark ? "_dark" : "") + QString::number(dpr) + ".png");
        }
      }
}
}  // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    if (argc == 3 && QString::fromLocal8Bit(argv[1]) == "--snapshots")
    {
        snapshots(QString::fromLocal8Bit(argv[2]));
        return 0;
    }
    if (argc == 4 && QString::fromLocal8Bit(argv[1]) == "--compare")
    {
        const QDir before(QString::fromLocal8Bit(argv[2]));
        const QDir after(QString::fromLocal8Bit(argv[3]));
        const auto files = before.entryList({"*.png"}, QDir::Files);
        if (files.isEmpty() || files != after.entryList({"*.png"}, QDir::Files))
        {
            std::cerr << "Snapshot sets differ or are empty\n";
            return 1;
        }
        bool equal = true;
        for (const auto& name : files)
        {
            const QImage a(before.filePath(name)), b(after.filePath(name));
            if (a == b) continue;
            int different = 0;
            for (int y = 0; y < a.height(); ++y)
                for (int x = 0; x < a.width(); ++x)
                    if (x >= b.width() || y >= b.height() || a.pixel(x, y) != b.pixel(x, y)) ++different;
            std::cerr << name.toStdString() << ": " << different << " differing pixels\n";
            equal = false;
        }
        return equal ? 0 : 1;
    }
    QJsonObject report{{"qt", qVersion()}, {"platform", QSysInfo::prettyProductName()},
                       {"cpu_arch", QSysInfo::currentCpuArchitecture()}, {"qpa", app.platformName()}};
    gui::UGPlotter plotter;
    plotter.setHorizontalScale(10, 0.001f, 1);
    for (int i = 0; i < 9999; ++i) plotter.add(std::sin(i / 25.0f));
    report["plotter_dense_static"] = measure(plotter, [](int) {});
    report["plotter_dense_dynamic"] = measure(plotter, [&plotter](int i) { plotter.add(std::sin(i / 25.0f)); });
    gui::UGOscilloscope scope;
    QVector<float> frame(50001);
    for (int i = 0; i < frame.size(); ++i)
        frame[i] = i % 997 == 0 ? (i % 2 ? -1.0f : 1.0f) : 0.1f * std::sin(i / 15.0f);
    scope.setFrame(frame, 25000);
    scope.setSampleWindow(10, 50001, 25000);
    report["scope_dense_static"] = measure(scope, [](int) {});
    report["scope_dense_dynamic"] = measure(scope, [&scope](int i) { scope.setZeroIndex(25000 + i % 100); });
    report["animations_visible"] = animations(true);
    report["animations_hidden"] = animations(false);
    if (argc > 1) snapshots(QString::fromLocal8Bit(argv[1]));
    std::cout << QJsonDocument(report).toJson().constData();
}
