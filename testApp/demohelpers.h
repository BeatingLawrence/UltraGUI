#ifndef ULTRAGUI_DEMOHELPERS_H
#define ULTRAGUI_DEMOHELPERS_H

#include "flowlayout.h"
#include "ugbutton.h"
#include "ugconfiguration.h"
#include <QAbstractSlider>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFontMetrics>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QScrollPrepareEvent>
#include <QScroller>
#include <QScrollerProperties>
#include <QVBoxLayout>

namespace demo
{
class Application final : public QApplication
{
public:
    using QApplication::QApplication;

    bool notify(QObject* receiver, QEvent* event) override
    {
        if (event->type() != QEvent::MouseButtonDblClick || !qobject_cast<QAbstractButton*>(receiver))
            return QApplication::notify(receiver, event);

        const auto* tap = static_cast<QMouseEvent*>(event);
        const bool fromTouchscreen = tap->deviceType() == QInputDevice::DeviceType::TouchScreen;
        const bool synthesizedInTouchMode = tap->source() != Qt::MouseEventNotSynthesized
            && gui::UGConfiguration::instance().pointingDevice() == gui::PointingDevice::TouchScreen;
        if (tap->button() != Qt::LeftButton || (!fromTouchscreen && !synthesizedInTouchMode))
            return QApplication::notify(receiver, event);

        auto* button = static_cast<QAbstractButton*>(receiver);
        for (auto* parent = button->parentWidget(); parent; parent = parent->parentWidget())
        {
            auto* area = qobject_cast<QScrollArea*>(parent);
            if (!area) continue;
            auto* viewport = area->viewport();
            if (!QScroller::hasScroller(viewport) || QScroller::scroller(viewport)->state() != QScroller::Pressed)
                break;

            // Qt delivers the second touch as a double click. The flick recognizer
            // consumes that event while Pressed even though no drag has begun.
            QMouseEvent press(QEvent::MouseButtonPress, tap->position(), tap->scenePosition(),
                              tap->globalPosition(), tap->button(), tap->buttons(), tap->modifiers(),
                              tap->source(), tap->pointingDevice());
            press.setTimestamp(tap->timestamp());
            const bool handled = QApplication::notify(receiver, &press);
            event->setAccepted(press.isAccepted());
            return handled;
        }
        return QApplication::notify(receiver, event);
    }
};

class PageScrollArea final : public QScrollArea
{
public:
    PageScrollArea()
        : m_touchMode(gui::UGConfiguration::instance().pointingDevice() == gui::PointingDevice::TouchScreen)
    {
        if (!m_touchMode) return;

        auto* scroller = QScroller::scroller(viewport());
        auto settings = scroller->scrollerProperties();
        settings.setScrollMetric(QScrollerProperties::DragStartDistance, 0.0015); // metres
        settings.setScrollMetric(QScrollerProperties::MinimumVelocity, 0.02); // metres per second
        settings.setScrollMetric(QScrollerProperties::MaximumVelocity, 0.8); // metres per second
        // A touch during a slow coast must also prepare the next drag.
        settings.setScrollMetric(QScrollerProperties::MaximumClickThroughVelocity, 0.0);
        settings.setScrollMetric(QScrollerProperties::HorizontalOvershootPolicy, QScrollerProperties::OvershootAlwaysOff);
        settings.setScrollMetric(QScrollerProperties::VerticalOvershootPolicy, QScrollerProperties::OvershootAlwaysOff);
        scroller->setScrollerProperties(settings);
    }

protected:
    bool viewportEvent(QEvent* event) override
    {
        if (m_touchMode && event->type() == QEvent::ScrollPrepare)
        {
            auto* prepare = static_cast<QScrollPrepareEvent*>(event);
            auto* slider = qobject_cast<QAbstractSlider*>(viewport()->childAt(prepare->startPos().toPoint()));
            if (slider && slider->orientation() == Qt::Horizontal)
            {
                // Qt normally rejects scrolls starting over sliders. The page
                // can handle vertical gestures and leave horizontal ones to the control.
                auto* bar = verticalScrollBar();
                prepare->setViewportSize(viewport()->size());
                prepare->setContentPosRange(QRectF(0, 0, 0, bar->maximum()));
                prepare->setContentPos(QPointF(0, bar->value()));
                prepare->accept();
                return true;
            }
        }
        return QScrollArea::viewportEvent(event);
    }

    void hideEvent(QHideEvent* event) override
    {
        QScroller::scroller(viewport())->stop();
        QScrollArea::hideEvent(event);
    }

private:
    const bool m_touchMode;
};

class Card final : public QFrame
{
protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const bool dark = palette().window().color().lightness() < 128;
        painter.setBrush(QColor(dark ? "#1f2937" : "#ffffff"));
        painter.setPen(QPen(palette().mid(), 1));
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
    }
};

inline QLabel* label(const QString& text, const QString& name = QString())
{
    auto* widget = new QLabel(text);
    widget->setObjectName(name);
    widget->setWordWrap(true);
    widget->setTextFormat(Qt::PlainText);
    widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    return widget;
}

inline gui::UGButton* button(const QString& text, const QString& name = QString())
{
    auto* widget = new gui::UGButton;
    widget->setObjectName(name);
    widget->setText(text);
    widget->setAccessibleName(text);
    widget->setMinimumSize(std::max(44, QFontMetrics(widget->font()).horizontalAdvance(text) + 24), 44);
    widget->setBorderRadius(7);
    widget->useHovering(true);
    return widget;
}

inline QCheckBox* check(const QString& text, bool checked = false, const QString& name = QString())
{
    QString wrapped = text;
    if (wrapped.size() > 18)
    {
        const int space = wrapped.lastIndexOf(' ', 18);
        if (space > 0) wrapped[space] = '\n';
    }
    auto* widget = new QCheckBox(wrapped);
    widget->setAccessibleName(text);
    widget->setObjectName(name);
    widget->setChecked(checked);
    widget->setMinimumHeight(44);
    return widget;
}

inline QComboBox* combo(const QStringList& entries, const QString& name = QString())
{
    auto* widget = new QComboBox;
    widget->setObjectName(name);
    widget->addItems(entries);
    widget->setMinimumHeight(40);
    widget->setMinimumWidth(0);
    widget->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return widget;
}

inline FlowLayout* controls(QVBoxLayout* parent)
{
    auto* row = new QWidget;
    auto* flow = new FlowLayout(row);
    parent->addWidget(row);
    return flow;
}

inline QFormLayout* form(QVBoxLayout* parent)
{
    auto* layout = new QFormLayout;
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    layout->setRowWrapPolicy(QFormLayout::WrapLongRows);
    layout->setSpacing(10);
    parent->addLayout(layout);
    return layout;
}

inline QVBoxLayout* card(FlowLayout* grid, const QString& title, const QString& description)
{
    auto* frame = new Card;
    frame->setProperty("demoCard", true);
    frame->setMinimumWidth(240);
    auto* layout = new QVBoxLayout(frame);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(12);
    auto* heading = label(title);
    auto font = heading->font();
    font.setBold(true);
    heading->setFont(font);
    layout->addWidget(heading);
    layout->addWidget(label(description));
    grid->addWidget(frame);
    return layout;
}

struct Page
{
    QScrollArea* scroll;
    FlowLayout* cards;
};

inline Page page(const QString& name, const QString& title, const QString& description, int columns = 2)
{
    auto* scroll = new PageScrollArea;
    scroll->setObjectName(name);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* content = new QWidget;
    content->setObjectName(name + "Content");
    auto* root = new QVBoxLayout(content);
    root->setContentsMargins(16, 16, 16, 24);
    root->setSpacing(16);
    root->setSizeConstraint(QLayout::SetMinAndMaxSize);
    auto* heading = label(title);
    auto font = heading->font();
    font.setPointSizeF(20);
    font.setBold(true);
    heading->setFont(font);
    root->addWidget(heading);
    root->addWidget(label(description));
    auto* grid = new QWidget;
    grid->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    auto* cards = new FlowLayout(grid, 310, columns);
    root->addWidget(grid);
    root->addStretch();
    scroll->setWidget(content);
    QScroller::grabGesture(scroll->viewport(), QScroller::TouchGesture);
    return {scroll, cards};
}
}  // namespace demo
#endif
