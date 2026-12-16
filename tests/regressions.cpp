#include <QApplication>
#include <QImage>
#include <QMetaObject>
#include <QEventLoop>
#include <QThread>
#include <QEnterEvent>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QScreen>
#include <QScrollPrepareEvent>
#include <QScroller>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "ugloadingbar.h"
#include "ugbutton.h"
#include "ugconfiguration.h"
#include "ugpicker.h"
#include "ugoscilloscope.h"
#include "ugplotter.h"
#include "ugselector.h"
#include "ugloadingcircle.h"
#include "ugloadingdots.h"
#include "ugloadingsquares.h"
#include "private/animationtimer.h"
#include "private/peakpath.h"

namespace
{
void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

QImage snapshot(QWidget& widget)
{
    widget.resize(320, 180);
    QImage image(widget.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    widget.render(&image);
    return image;
}

void plotterScroll()
{
    gui::UGPlotter plotter;
    for (int i = 0; i < 40; ++i) plotter.add((i % 7) / 7.0f);
    plotter.setScrollStep(uint32_t{10});
    const QImage latest = snapshot(plotter);

    plotter.scroll_R();
    require(snapshot(plotter) == latest, "Scrolling right at the latest sample must stay there");
    plotter.scroll_L();
    const QImage previous = snapshot(plotter);
    require(previous != latest, "Scrolling left must show earlier samples");
    plotter.scroll_L();
    plotter.scroll_R();
    require(snapshot(plotter) == previous, "Normal scrolling must move back one step");
    plotter.scroll_R();
    require(snapshot(plotter) == latest, "An exact step back must reach the latest sample");
    plotter.scroll_L();
    plotter.setScrollStep(uint32_t{20});
    plotter.scroll_R();
    require(snapshot(plotter) == latest, "A step beyond the latest sample must stop there");
    plotter.setScrollStep(uint32_t{0});
    plotter.scroll_R();
    require(snapshot(plotter) == latest, "A zero step must leave the graph unchanged");
}

void oscilloscopeBuffer()
{
    gui::UGOscilloscope scope;
    for (int i = 0; i < 100; ++i) scope.add(0.5f);
    scope.setHorizontalScale(1.0f, 1, 1.0f);
    scope.add(0.25f);
    scope.add(0.75f);

    gui::UGOscilloscope reference;
    reference.setHorizontalScale(1.0f, 1, 1.0f);
    reference.add(0.75f);
    require(snapshot(scope) == snapshot(reference), "Shrinking must discard the previous buffer state");

    scope.setHorizontalScale(10.0f, 1, 1.0f);
    reference.setHorizontalScale(10.0f, 1, 1.0f);
    require(snapshot(scope) == snapshot(reference), "Growing must start with an empty buffer");
    for (int i = 0; i < 25; ++i)
    {
        scope.add(i / 25.0f);
        reference.add(i / 25.0f);
    }
    require(snapshot(scope) == snapshot(reference), "A reallocated buffer must accept new samples");
    scope.clear();
    reference.clear();
    require(snapshot(scope) == snapshot(reference), "Clearing must empty the graph");
}

void selectorEntries()
{
    gui::UGSelector selector;
    for (int i = 0; i < 300; ++i) selector.addEntry(gui::UltraEntry(QString::number(i), i));
    require(selector.setGrayed(299), "Entries beyond index 255 must be found");
    selector.setActiveEntry(299);
    require(selector.current() == nullptr, "A grayed entry must not become selected");
    require(selector.setGrayed(299, false), "Entries beyond index 255 must be enabled again");
    selector.setActiveEntry(299);
    require(selector.current() && selector.current()->id == 299, "The enabled entry must be selectable");
    require(!selector.setGrayed(1000), "A missing ID must return false without hanging");
}

void wait(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, Qt::PreciseTimer, &loop, &QEventLoop::quit);
    loop.exec();
}

template <typename Predicate>
void waitUntil(Predicate predicate, int timeout = 2500)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while (!predicate() && elapsed.elapsed() < timeout) wait(10);
    require(predicate(), "Timed out waiting for animation completion");
}

void loadingbarInstances()
{
    gui::UGLoadingBar first, second;
    std::vector<uint8_t> firstChanges, secondChanges;
    QObject::connect(&first, &gui::UGLoadingBar::onPercentageChange,
                     [&firstChanges](uint8_t value) { firstChanges.push_back(value); });
    QObject::connect(&second, &gui::UGLoadingBar::onPercentageChange,
                     [&secondChanges](uint8_t value) { secondChanges.push_back(value); });
    first.show();
    second.show();
    first.setProgressBar(1000);
    second.setProgressBar(1000);
    waitUntil([&] { return !firstChanges.empty() && !secondChanges.empty()
        && firstChanges.back() == 100 && secondChanges.back() == 100; });
    require(!firstChanges.empty() && firstChanges.back() == 100, "The first bar must reach 100 percent");
    require(!firstChanges.empty() && !secondChanges.empty(), "Each bar must emit its own percentage changes");
    const auto count = firstChanges.size();
    wait(60);
    require(firstChanges.size() == count, "An unchanged percentage must not emit a signal");

    first.setProgressBarToZero();
    require(firstChanges.back() == 0, "An immediate reset must report zero percent");
    wait(60);
    require(firstChanges.size() == count + 1, "A reset must not emit zero twice");
    first.setProgressBar(-1);
    wait(80);
    require(firstChanges.size() == count + 1, "Negative progress must remain at zero");
    second.setProgressBar(2000);
    wait(80);
    require(secondChanges.back() == 100, "Progress above the maximum must stay at 100 percent");
}

void animationClock()
{
    QWidget owner;
    gui::detail::AnimationTimer timer(&owner);
    timer.setInterval(5);
    require(timer.interval() >= 17, "Refresh must not exceed 60 FPS");
    qint64 steps = 0;
    int callbacks = 0;
    QObject::connect(&timer, &QTimer::timeout, [&] { steps += timer.takeSteps(); ++callbacks; });
    timer.start();
    require(timer.isActive() && !static_cast<QTimer&>(timer).isActive(), "A hidden animation must be requested but suspended");
    owner.show();
    const int duration = std::max(220, timer.interval() * 2 + 10);
    QElapsedTimer clock;
    clock.start();
    wait(duration);
    require(steps >= (clock.elapsed() - timer.interval() - 10) / 5 && steps <= (clock.elapsed() + 10) / 5,
        "Animation speed must follow elapsed time, not refresh count");
    require(callbacks <= duration / timer.interval() + 2, "Too many refresh callbacks");
    owner.hide();
    const qint64 pausedSteps = steps;
    const int pausedCallbacks = callbacks;
    wait(150);
    require(steps == pausedSteps && callbacks == pausedCallbacks, "Hidden animations must not wake up");
    owner.show();
    const int resumeDuration = std::max(110, timer.interval() + 10);
    wait(resumeDuration);
    require(steps - pausedSteps >= (resumeDuration - timer.interval() - 10) / 5
        && steps - pausedSteps <= (resumeDuration + 20) / 5, "Resume must exclude time spent hidden");
    const auto beforeDelay = steps;
    QThread::msleep(resumeDuration);  // Simulate a delayed event loop, not an animation frame.
    QApplication::processEvents();
    require(steps - beforeDelay >= (resumeDuration - 10) / 5, "A delayed refresh must catch up logical time");
    timer.stop();
}

void stackedAnimations()
{
    QWidget panel;
    gui::UGLoadingCircle circle(&panel);
    gui::UGLoadingDots dots(&panel);
    gui::UGLoadingSquares squares(&panel);
    circle.setLoading();
    dots.setLoading();
    squares.setLoading();
    const auto timers = panel.findChildren<QTimer*>();
    require(timers.size() == 3, "All loading animations must use an owned timer");
    for (auto* timer : timers) require(!timer->isActive(), "Never-shown widgets must not run timers");
    panel.show();
    wait(40);
    for (auto* timer : timers) require(timer->isActive(), "Visible animations must resume automatically");
    panel.hide();
    for (auto* timer : timers) require(!timer->isActive(), "Hiding an ancestor must suspend its animations");
    panel.show();
    for (auto* timer : timers) require(timer->isActive(), "Showing an ancestor must resume its animations");
    panel.showMinimized();
    wait(30);
    for (auto* timer : timers) require(!timer->isActive(), "A minimized window must suspend child animations");
    panel.showNormal();
    wait(30);
    for (auto* timer : timers) require(timer->isActive(), "Restoring a window must resume child animations");
    circle.setLoading(false);
    dots.setLoading(false);
    squares.setLoading(false);
    panel.hide();
    panel.show();
    for (auto* timer : timers) require(!timer->isActive(), "Stopped animations must stay stopped after showing");
}

void peakReduction()
{
    QPainterPath reduced;
    {
        gui::detail::PeakPath path(reduced, 1);
        for (int i = 0; i < 10000; ++i)
            path.add(QPointF(i / 100.0, i == 102 ? 100 : i == 103 ? -100 : 0));
    }
    require(reduced.elementCount() < 500, "Dense rendering must scale with pixel columns");
    bool positive = false, negative = false;
    for (int i = 0; i < reduced.elementCount(); ++i)
    {
        positive |= reduced.elementAt(i).y == 100;
        negative |= reduced.elementAt(i).y == -100;
    }
    require(positive && negative, "Both isolated peaks in the same pixel must survive reduction");
    QPainterPath sparse;
    {
        gui::detail::PeakPath path(sparse, 2);
        path.add({0, 0});
        path.add({1, 10});
        path.add({2, -10});
    }
    require(sparse.elementCount() == 3, "Sparse paths must keep every original point");
    require(sparse.elementAt(1).x == 1 && sparse.elementAt(1).y == 10, "Sparse sample coordinates must be unchanged");
}

void cacheInvalidation()
{
    gui::UGPlotter plotter;
    gui::UGPlotter reference;
    for (int i = 0; i < 40; ++i)
    {
        plotter.add(i / 50.0f);
        reference.add(i / 50.0f);
    }
    snapshot(plotter);  // Warm the cache before mutating its keys.
    QPalette palette = plotter.palette();
    palette.setColor(QPalette::Base, Qt::black);
    palette.setColor(QPalette::Text, Qt::white);
    palette.setColor(QPalette::WindowText, Qt::white);
    for (auto* widget : {&plotter, &reference})
    {
        widget->setPalette(palette);
        widget->setName("Updated");
        widget->setVerticalScale(2, 0.5f);
        widget->setHorizontalScale(5, 0.1f, 0.5f);
        widget->setSelected(true);
    }
    require(snapshot(plotter) == snapshot(reference), "Palette and scale changes must invalidate cached layers");
    plotter.setSelected(false);
    const QImage plotterCached = snapshot(plotter);
    QImage plotterExport(plotterCached.size(), plotterCached.format());
    plotterExport.fill(Qt::transparent);
    plotter.renderTo(&plotterExport);
    require(plotterCached == plotterExport, "Cached axes must inherit the widget's foreground color in dark themes");

    gui::UGOscilloscope scope;
    QVector<float> frame{0, 0.5f, -0.5f, 1, -1, 0};
    scope.setFrame(frame, 3);
    scope.setSampleWindow(10, 7, 3);
    QImage cached = snapshot(scope);
    QImage exported(cached.size(), cached.format());
    exported.fill(Qt::transparent);
    scope.renderTo(&exported);
    require(exported == cached, "Sparse on-screen rendering and full-resolution export must agree");
}
void buttonHover()
{
    for (int value : {30, 179})
    {
        gui::UGButton button;
        button.resize(120, 44);
        QPalette colors = button.palette();
        colors.setColor(QPalette::Button, QColor(value, value, value));
        colors.setColor(QPalette::Accent, QColor(32, 128, 240));
        button.setPalette(colors);
        button.show();
        auto pixel = [&] {
            QImage image(button.size(), QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            button.render(&image);
            return image.pixelColor(button.rect().center());
        };
        auto settled = [&] {
            for (auto* timer : button.findChildren<QTimer*>()) if (timer->isActive()) return false;
            return true;
        };
        auto enter = [&] {
            const QPointF local = button.rect().center();
            QEnterEvent event(local, local, button.mapToGlobal(local.toPoint()));
            QApplication::sendEvent(&button, &event);
        };
        const QColor idle = pixel();
        enter(); wait(40);
        require(pixel() == idle, "Hover must remain opt-in for existing library users");
        button.useHovering(true);
        enter(); waitUntil(settled);
        const QColor hovered = pixel();
        require(hovered.blue() - hovered.red() > 25, "Hover must show an accent tint in both light and dark themes");
        require(hovered != colors.accent().color(), "Hover must remain distinct from the fully active state");
        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(&button, &leave);
        waitUntil(settled);
        require(pixel() == idle, "Leaving must restore the original button color");
    }
}
void pickerTouch()
{
    gui::UGConfiguration::instance().setPointingDevice(gui::PointingDevice::TouchScreen);
    gui::UGPicker picker;
    picker.resize(240, 44);
    picker.setMaxLines(6);
    for (int i = 1; i <= 30; ++i) picker.addEntry(gui::UltraEntry(QString::number(i), i));
    const QRect bounds = QApplication::primaryScreen()->availableGeometry();
    picker.move(bounds.left() + 20, bounds.bottom() - 60);
    picker.show();
    wait(20);
    const QPointF local = picker.rect().center();
    QMouseEvent open(QEvent::MouseButtonPress, local, picker.mapToGlobal(local.toPoint()), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&picker, &open);
    wait(20);
    auto* popup = picker.findChild<QWidget*>();
    require(popup && popup->isVisible(), "The picker must open a visible popup");
    const QRect pickerGlobal(picker.mapToGlobal(QPoint(0, 0)), picker.size());
    require(popup->geometry().top() < pickerGlobal.top(), "A picker near the screen bottom must open upward");
    require(popup->geometry().bottom() >= pickerGlobal.bottom() - 2, "The open popup must stay aligned with and cover the picker");
    require(bounds.contains(popup->geometry()), "The popup must stay inside the usable screen");

    int picks = 0;
    QObject::connect(&picker, &gui::UGPicker::onPick, [&picks] { ++picks; });
    const QPointingDevice screen("Test touchscreen", 1, QInputDevice::DeviceType::TouchScreen,
                                 QPointingDevice::PointerType::Finger,
                                 QInputDevice::Capability::Position, 1, 0);
    auto touch = [&](QEvent::Type type, const QPointF& pos, ulong timestamp) {
        // QWidget popups receive these synthesized mouse events from a touchscreen.
        const auto button = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
        const auto buttons = type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton;
        QMouseEvent event(type, pos, pos, popup->mapToGlobal(pos), button, buttons,
                          Qt::NoModifier, Qt::MouseEventSynthesizedByQt, &screen);
        event.setTimestamp(timestamp);
        QApplication::sendEvent(popup, &event);
    };

    const QPoint start(popup->width() / 2, popup->height() - 24);
    const QPoint end(start.x(), 24);
    touch(QEvent::MouseButtonPress, start, 10);
    require(popup->isVisible() && picks == 0, "Touching a row must leave the list open until release");
    touch(QEvent::MouseMove, end, 180);
    auto* scroller = QScroller::scroller(popup);
    require(scroller->state() == QScroller::Dragging, "A vertical drag must engage touch scrolling");
    wait(40);
    QScrollPrepareEvent prepare(popup->rect().center());
    QApplication::sendEvent(popup, &prepare);
    require(prepare.contentPos().y() > picker.height(), "Dragging must scroll past the first row");
    touch(QEvent::MouseButtonRelease, end, 260);
    require(popup->isVisible() && picks == 0, "Releasing a drag must not select a row or close the popup");
    waitUntil([&] { return scroller->state() == QScroller::Inactive; });

    QScrollPrepareEvent afterDrag(end);
    QApplication::sendEvent(popup, &afterDrag);
    const int expectedId = (end.y() + qRound(afterDrag.contentPos().y())) / picker.height() + 1;
    touch(QEvent::MouseButtonPress, end, 3000);
    require(popup->isVisible() && picks == 0, "A tap must not select on press");
    touch(QEvent::MouseButtonRelease, end, 3060);
    require(!popup->isVisible() && picks == 1 && picker.currentID() == expectedId,
            "A tap must select the visible row on release, accounting for the scroll offset");

    gui::UGConfiguration::instance().setPointingDevice(gui::PointingDevice::Mouse);
    QApplication::sendEvent(&picker, &open);
    const QPointF first(popup->width() / 2, picker.height() / 2);
    const QPointF global = popup->mapToGlobal(first);
    QMouseEvent press(QEvent::MouseButtonPress, first, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, first, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(popup, &release);
    require(popup->isVisible() && picks == 1, "A release without a press in the popup must be ignored");
    QApplication::sendEvent(popup, &press);
    require(popup->isVisible() && picks == 1, "A mouse press must keep the popup open");
    QApplication::sendEvent(popup, &release);
    require(!popup->isVisible() && picks == 2 && picker.currentID() == 1, "A mouse click must select on release");
}
}  // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    try
    {
        require(argc == 2, "Specify one regression case");
        const QString name = QString::fromLocal8Bit(argv[1]);
        if (name == "plotter_scroll") plotterScroll();
        else if (name == "oscilloscope_buffer") oscilloscopeBuffer();
        else if (name == "selector_entries") selectorEntries();
        else if (name == "loadingbar_instances") loadingbarInstances();
        else if (name == "animation_clock") animationClock();
        else if (name == "stacked_animations") stackedAnimations();
        else if (name == "peak_reduction") peakReduction();
        else if (name == "cache_invalidation") cacheInvalidation();
        else if (name == "button_hover") buttonHover();
        else if (name == "picker_touch") pickerTouch();
        else throw std::runtime_error("Unknown regression case");
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
