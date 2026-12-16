#include "demohelpers.h"
#include "mainwindow.h"
#include "ugbutton.h"
#include "ugbuttonarray.h"
#include "ugconfiguration.h"
#include "ugselector.h"
#include "ugscroll.h"
#include "ugpicker.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QImage>
#include <QLabel>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QSlider>
#include <QStackedWidget>
#include <QTimer>
#include <iostream>
#include <stdexcept>

namespace
{
void require(bool condition, const QString& message)
{
    if (!condition) throw std::runtime_error(message.toStdString());
}
void wait(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}
template <typename T> T* control(QWidget& parent, const char* name)
{
    auto* widget = parent.findChild<T*>(name);
    require(widget, QString("Missing control: %1").arg(name));
    return widget;
}
void click(QWidget* widget, QPoint point = QPoint())
{
    for (QWidget* parent = widget->parentWidget(); parent; parent = parent->parentWidget())
        if (auto* area = qobject_cast<QScrollArea*>(parent)) { area->ensureWidgetVisible(widget); break; }
    wait(10);
    if (point.isNull()) point = widget->rect().center();
    const QPointF global = widget->mapToGlobal(point);
    QMouseEvent down(QEvent::MouseButtonPress, QPointF(point), global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent up(QEvent::MouseButtonRelease, QPointF(point), global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(widget, &down);
    QApplication::sendEvent(widget, &up);
    wait(10);
}
void snapshot(QWidget& widget, const QString& path)
{
    QImage image(widget.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    widget.render(&image);
    require(image.save(path), "Cannot save layout snapshot");
}

void checkTouchInput()
{
    gui::UGConfiguration::instance().setPointingDevice(gui::PointingDevice::TouchScreen);
    MainWindow window;
    window.resize(360, 800);
    window.show();
    wait(30);
    auto* area = control<QScrollArea>(window, "pageButtons");
    auto* button = control<gui::UGButton>(window, "testButton");
    area->ensureWidgetVisible(button);
    const QPointF local = button->rect().center();
    const QPointF global = button->mapToGlobal(local);
    const QPointF viewportPos = area->viewport()->mapFromGlobal(global);
    const QPointingDevice screen("Test touchscreen", 2, QInputDevice::DeviceType::TouchScreen,
                                 QPointingDevice::PointerType::Finger,
                                 QInputDevice::Capability::Position, 1, 0);
    auto send = [&](QEvent::Type type, Qt::MouseButtons buttons, ulong timestamp) {
        QMouseEvent event(type, local, window.mapFromGlobal(global), global, Qt::LeftButton, buttons,
                          Qt::NoModifier, Qt::MouseEventSynthesizedByQt, &screen);
        event.setTimestamp(timestamp);
        QApplication::sendEvent(button, &event);
    };

    int clicks = 0;
    QObject::connect(button, &gui::UGButton::onClick, [&clicks] { ++clicks; });
    auto* scroller = QScroller::scroller(area->viewport());
    for (ulong i = 0; i < 8; ++i)
    {
        const ulong timestamp = 100 + i * 160;
        scroller->handleInput(QScroller::InputPress, viewportPos, timestamp);
        send(i % 2 ? QEvent::MouseButtonDblClick : QEvent::MouseButtonPress, Qt::LeftButton, timestamp);
        scroller->handleInput(QScroller::InputRelease, viewportPos, timestamp + 35);
        send(QEvent::MouseButtonRelease, Qt::NoButton, timestamp + 35);
    }
    require(clicks == 8, QString("Eight rapid taps must deliver eight clicks, got %1").arg(clicks));

    auto* scrollbar = area->verticalScrollBar();
    scrollbar->setValue(0);
    const QPointF scrollStart = area->viewport()->rect().center();
    const QPointF shortDrag = scrollStart - QPointF(0, 0.0025 * scroller->pixelPerMeter().y());
    scroller->handleInput(QScroller::InputPress, scrollStart, 1600);
    scroller->handleInput(QScroller::InputMove, shortDrag, 1640);
    require(scroller->state() == QScroller::Dragging, "A short vertical gesture must start scrolling");
    QElapsedTimer elapsed;
    elapsed.start();
    while (scrollbar->value() == 0 && elapsed.elapsed() < 500) wait(10);
    require(scrollbar->value() > 0, "Content must follow a short drag before the finger is released");
    scroller->handleInput(QScroller::InputRelease, shortDrag, 1720);
    scroller->stop();

    const QPointF flickStep(0, 0.006 * scroller->pixelPerMeter().y());
    scrollbar->setValue(scrollbar->maximum() / 3);
    scroller->handleInput(QScroller::InputPress, scrollStart, 2000);
    scroller->handleInput(QScroller::InputMove, scrollStart - flickStep, 2100);
    scroller->handleInput(QScroller::InputMove, scrollStart - 2 * flickStep, 2200);
    wait(35);
    const int atRelease = scrollbar->value();
    scroller->handleInput(QScroller::InputRelease, scrollStart - 2 * flickStep, 2201);
    require(scroller->state() == QScroller::Scrolling, "A flick must continue after the finger lifts");
    elapsed.restart();
    while (scrollbar->value() == atRelease && elapsed.elapsed() < 250) wait(10);
    require(scrollbar->value() > atRelease && scroller->state() == QScroller::Scrolling,
            "The page must visibly coast before the next swipe");

    const int beforeSecondSwipe = scrollbar->value();
    scroller->handleInput(QScroller::InputPress, scrollStart, 2250);
    scroller->handleInput(QScroller::InputMove, scrollStart - flickStep, 2290);
    require(scroller->state() == QScroller::Dragging, "A second swipe must take over while the first is still coasting");
    elapsed.restart();
    while (scrollbar->value() == beforeSecondSwipe && elapsed.elapsed() < 250) wait(10);
    require(scrollbar->value() > beforeSecondSwipe, "The second swipe must advance the page before release");
    scroller->handleInput(QScroller::InputRelease, scrollStart - flickStep, 2300);
    scroller->stop();

    control<QComboBox>(window, "pageNavigation")->setCurrentIndex(3);
    auto* graphs = control<QScrollArea>(window, "pageSignals");
    auto* slider = control<QSlider>(window, "scopePosition");
    graphs->ensureWidgetVisible(slider);
    const QPointF sliderPos = slider->mapTo(graphs->viewport(), slider->rect().center());
    require(graphs->viewport()->childAt(sliderPos.toPoint()) == slider, "The swipe must start over the slider");
    auto* graphScroller = QScroller::scroller(graphs->viewport());
    graphScroller->handleInput(QScroller::InputPress, sliderPos, 2400);
    graphScroller->handleInput(QScroller::InputMove, sliderPos + flickStep, 2440);
    require(graphScroller->state() == QScroller::Dragging, "A vertical swipe over a horizontal slider must scroll the page");
    graphScroller->stop();
    graphScroller->handleInput(QScroller::InputPress, sliderPos, 2500);
    graphScroller->handleInput(QScroller::InputMove, sliderPos + QPointF(flickStep.y(), 0), 2540);
    require(graphScroller->state() == QScroller::Inactive, "A horizontal gesture must remain available to the slider");
    gui::UGConfiguration::instance().setPointingDevice(gui::PointingDevice::Mouse);
}
}

int main(int argc, char* argv[])
{
    demo::Application app(argc, argv);
    try
    {
        checkTouchInput();
        MainWindow window;
        window.show();
        wait(30);
        auto* stack = control<QStackedWidget>(window, "stackedWidget");
        auto* navigation = control<QComboBox>(window, "pageNavigation");
        auto* pickerTimer = control<QTimer>(window, "pickerDemoTimer");
        auto* demoTimer = control<QTimer>(window, "pageDemoTimer");
        auto* autoAdd = control<QCheckBox>(window, "autoAddEntries");
        auto* graphRunning = control<QCheckBox>(window, "graphRunning");
        auto* autoProgress = control<QCheckBox>(window, "autoProgress");
        require(stack->count() == 5 && navigation->count() == 5, "Five complete demo sections must be available");
        autoAdd->setChecked(true);
        const QString images = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString();
        if (!images.isEmpty()) QDir().mkpath(images);
        int heartbeats = 0;
        QTimer heartbeat;
        heartbeat.setInterval(10);
        QObject::connect(&heartbeat, &QTimer::timeout, [&] { ++heartbeats; });
        heartbeat.start();
        for (const QSize size : {QSize(320, 640), QSize(360, 800), QSize(600, 960), QSize(1040, 820), QSize(900, 420)})
        {
            window.resize(size);
            wait(20);
            require(window.width() == size.width(), QString("Window minimum width prevents %1px portrait layout; actual %2").arg(size.width()).arg(window.width()));
            for (int page = 0; page < stack->count(); ++page)
            {
                navigation->setCurrentIndex(page);
                wait(30);
                auto* area = qobject_cast<QScrollArea*>(stack->currentWidget());
                require(area, "Every section must be a scrollable, resizable page");
                area->verticalScrollBar()->setValue(0);
                if (!images.isEmpty() && (size.width() == 320 || size.width() == 1040))
                    snapshot(window, images + QString("/%1-page-%2.png").arg(size.width()).arg(page));
                require(area->widgetResizable(), "Page content must follow the viewport width");
                require(area->widget()->width() <= area->viewport()->width(), QString("%1 content overflows at %2px: %3 > %4").arg(area->objectName()).arg(size.width()).arg(area->widget()->width()).arg(area->viewport()->width()));
                require(area->horizontalScrollBar()->maximum() == 0, "No page may require horizontal scrolling");
                for (auto* child : area->widget()->findChildren<QWidget*>())
                {
                    if (!child->isVisible() || child->isWindow()) continue;
                    auto* parent = child->parentWidget();
                    require(child->x() >= -2 && child->geometry().right() <= parent->width() + 2,
                        QString("Clipped %1 %2 in %3 at %4px: x=%5 width=%6 parent=%7").arg(child->metaObject()->className(), child->objectName(), area->objectName()).arg(size.width()).arg(child->x()).arg(child->width()).arg(parent->width()));
                    require(child->y() >= -2 && child->geometry().bottom() <= parent->height() + 2,
                        QString("Vertically clipped %1 %2 in %3 at %4px").arg(child->metaObject()->className(), child->objectName(), area->objectName()).arg(size.width()));
                }
                require(pickerTimer->isActive() == (page == 1), "Picker generation must follow the active selection page");
                require(demoTimer->isActive() == (page == 3 || page == 4), "Only signals and loading pages need the demo producer");
                for (int inactive = 0; inactive < stack->count(); ++inactive)
                    if (inactive != page)
                        for (auto* timer : stack->widget(inactive)->findChildren<QTimer*>())
                            require(!timer->isActive(), "Animations on an inactive page must suspend automatically");
            }
        }
        require(heartbeats >= 30, "The event loop must remain responsive during resizing and navigation");

        window.resize(360, 800);
        navigation->setCurrentIndex(0);
        wait(10);
        auto* firstArea = qobject_cast<QScrollArea*>(stack->currentWidget());
        auto* inertia = QScroller::scroller(firstArea->viewport());
        inertia->scrollTo(QPointF(0, firstArea->verticalScrollBar()->maximum()), 1000);
        wait(10);
        require(inertia->state() != QScroller::Inactive, "The touch-scroll inertia probe must start scrolling");
        navigation->setCurrentIndex(1);
        require(inertia->state() == QScroller::Inactive, "Page changes must also stop touch-scroll inertia");
        navigation->setCurrentIndex(0);
        auto* automatic = control<QCheckBox>(window, "buttonAuto");
        automatic->setChecked(false);
        auto* button = control<gui::UGButton>(window, "testButton");
        click(button);
        require(!button->isButtonActive(), "Manual button mode must emit a request without changing state");
        click(control<gui::UGButton>(window, "forceButtonOn"));
        require(button->isButtonActive(), "Manual ON must apply the button state");
        click(control<gui::UGButton>(window, "forceButtonOff"));
        require(!button->isButtonActive(), "Manual OFF must apply the button state");

        navigation->setCurrentIndex(1);
        autoAdd->setChecked(false);
        require(!pickerTimer->isActive(), "Disabling automatic additions must stop the producer");
        click(control<gui::UGButton>(window, "resetPicker"));
        click(control<gui::UGButton>(window, "addPickerEntry"));
        require(control<QLabel>(window, "pickerStatus")->text().startsWith("5 options"), "The add-entry demo must update its list");
        auto* selector = control<gui::UGSelector>(window, "demoSelector");
        click(selector, QPoint(selector->width() / 2, selector->height() / 2));
        require(selector->current() && selector->current()->id == 2, "Selector taps must select the matching entry");
        control<QCheckBox>(window, "disableSelectorEntry")->setChecked(true);
        require(selector->current() && selector->current()->id != 2, "Disabling the selected entry must move away from it");
        auto* array = control<gui::UGButtonArray>(window, "horizontalArray");
        for (auto* child : array->findChildren<gui::UGButton*>()) if (child->entry().id == 2) click(child);
        require(array->current() && array->current()->id == 2, "Array controls must report their selected ID");
        auto* scroll = control<gui::UGScroll>(window, "demoScroll");
        int scrollID = 0;
        QObject::connect(scroll, &gui::UGScroll::onChange, [&scrollID](int id) { scrollID = id; });
        click(scroll, QPoint(scroll->width() - 15, scroll->height() / 2));
        require(scrollID == 3, "The scroll demo must skip the disabled middle entry");

        navigation->setCurrentIndex(2);
        control<QDoubleSpinBox>(window, "numericValue")->setValue(7.25);
        require(control<QLabel>(window, "valueReadout")->text() == "7.25", "Numeric input must update the shared value");
        click(control<gui::UGButton>(window, "zeroValue"));
        require(control<QDoubleSpinBox>(window, "numericValue")->value() == 0, "Reset must return the value to zero");
        click(control<gui::UGButton>(window, "nanValue"));
        click(control<gui::UGButton>(window, "restoreValue"));

        navigation->setCurrentIndex(3);
        graphRunning->setChecked(false);
        require(!demoTimer->isActive(), "Pausing acquisition must stop generation");
        control<QComboBox>(window, "waveform")->setCurrentIndex(2);
        control<QComboBox>(window, "scopeWindow")->setCurrentIndex(2);
        click(control<gui::UGButton>(window, "plotOlder"));
        click(control<gui::UGButton>(window, "plotNewer"));
        graphRunning->setChecked(true);
        require(demoTimer->isActive(), "Acquisition must resume on demand");

        navigation->setCurrentIndex(4);
        autoProgress->setChecked(false);
        control<QSlider>(window, "progressControl")->setValue(700);
        require(control<QLabel>(window, "progressLabel")->text().contains("70%"), "Manual progress must update the demo");
        auto* indicators = control<QCheckBox>(window, "indicatorsRunning");
        indicators->setChecked(false);
        control<QComboBox>(window, "animationSpeed")->setCurrentIndex(3);
        for (auto* timer : stack->currentWidget()->findChildren<QTimer*>())
            if (timer->parent()->objectName().startsWith("indicator_")) require(!timer->isActive(), "Speed changes must not restart stopped indicators");
        indicators->setChecked(true);
        autoProgress->setChecked(true);
        window.hide();
        require(!pickerTimer->isActive() && !demoTimer->isActive(), "Hiding the application must suspend its demo producers");
        for (auto* timer : stack->findChildren<QTimer*>()) require(!timer->isActive(), "All hidden widget animation timers must be stopped");
        window.show();
        wait(30);
        require(demoTimer->isActive(), "The active page must resume on show");

        control<QComboBox>(window, "themeCombo")->setCurrentIndex(1);
        require(window.palette().window().color().lightness() < 128, "Dark mode must change the actual window palette");
        require(control<QSlider>(window, "progressControl")->palette().base().color().lightness() < 128, "Dark mode must reach controls inside cards");
        window.resize(320, 640);
        wait(30);
        if (!images.isEmpty()) snapshot(window, images + "/320-dark-loading.png");
        QFont larger = window.font();
        larger.setPointSizeF(std::max(10.0, larger.pointSizeF()) * 1.3);
        window.setFont(larger);
        window.resize(360, 800);
        wait(20);
        require(window.width() == 360, "Larger fonts must not force a wider phone window");
        for (int page = 0; page < stack->count(); ++page)
        {
            navigation->setCurrentIndex(page);
            wait(20);
            auto* area = qobject_cast<QScrollArea*>(stack->currentWidget());
            require(area->widget()->width() <= area->viewport()->width(), QString("Larger fonts overflow page %1").arg(page));
        }
        std::cout << "Five pages fit portrait, tablet, desktop and landscape; interactive demos and visibility timers passed.\n";
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
