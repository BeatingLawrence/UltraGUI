#include "ugpicker.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QScroller>
#include <QScrollerProperties>
#include <QScrollEvent>
#include <QScrollPrepareEvent>
#include <algorithm>
#include <cmath>

#include "ugconfiguration.h"
#include "ultragui.h"

#define MARGIN_LEFT 5
#define MARGIN_RIGHT 5

using namespace gui;

namespace
{
constexpr qreal PickerBorderWidth = 1.0;
constexpr qreal PickerBorderInset = PickerBorderWidth / 2.0;
}  // namespace

//=========================================================
void UGPickerSelector::_computeGeometry()
{
    m_frame.clear();
    QRectF r(rect());

    if (m_border)
        r.adjust(PickerBorderInset, PickerBorderInset, -PickerBorderInset, -PickerBorderInset);

    if (m_radius)
        m_frame.addRoundedRect(r, m_radius, m_radius);
    else
        m_frame.addRect(r);

    m_geometryRequired = false;
}
//=========================================================
void UGPickerSelector::paintEvent(QPaintEvent* event)
{
    (void)event;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (m_geometryRequired) _computeGeometry();

    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_palette.base());
    painter.drawPath(m_frame);
    painter.restore();

    if (m_step > 0)
    {
        painter.save();
        painter.setClipPath(m_frame);

        int offset = m_offset % m_step;
        QRect r(0, 0, width(), m_step);

        painter.save();
        painter.translate(QPoint(0, -offset));
        painter.setPen(QPen(m_palette.text(), 1));

        for (int i = m_offset / m_step; i < m_entries->size(); i++)
        {
            if (r.translated(QPoint(0, -offset)).contains(m_cursor))
                painter.fillRect(r, UltraGui::faded(m_palette.accent().color()));

            painter.drawText(r.adjusted(MARGIN_LEFT, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft,
                             (*m_entries)[i].text);
            r.translate(0, m_step);

            if (r.translated(QPoint(0, (-offset) - m_step)).bottom() > height()) break;
        }
        painter.restore();

        if (m_newEntryAnimTimer.isActive())
        {
            // new entry animation in progress

            QColor color(m_palette.accent().color());
            QRect animation(0, 0, width(), m_step);
            animation.moveBottom(height());

            QLinearGradient gradient(animation.topLeft(), animation.bottomLeft());
            color.setAlpha(0);
            gradient.setColorAt(0, color);
            color.setAlpha(m_newEntryAnimation * 5);
            gradient.setColorAt(1, color);
            painter.fillRect(animation, QBrush(gradient));
        }
        painter.restore();
    }

    if (m_border)
    {
        painter.save();
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(m_palette.buttonText(), PickerBorderWidth, Qt::SolidLine, Qt::RoundCap, Qt::MiterJoin));
        painter.drawPath(m_frame);
        painter.restore();
    }
    painter.end();
}
//=========================================================
void UGPickerSelector::mousePressEvent(QMouseEvent* event)
{
    if (!QRectF(rect()).contains(event->position()))
    {
        event->accept();
        hide();
        return;
    }
    if (event->button() != Qt::LeftButton)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    event->accept();
    auto* scroller = QScroller::scroller(this);
    m_pressPosition.reset();
    if (scroller->state() != QScroller::Scrolling) m_pressPosition = event->position();
    scroller->stop();
    m_snapToBottom = false;

    // Qt Widgets delivers touchscreen input to popups as mouse events.
    m_scrollDrag = UGConfiguration::instance().pointingDevice() == PointingDevice::TouchScreen
        || event->deviceType() == QInputDevice::DeviceType::TouchScreen;
    if (m_scrollDrag)
    {
        m_cursor = QPoint(-1, -1);
        scroller->handleInput(QScroller::InputPress, event->position(), event->timestamp());
        update();
    }
}
//=========================================================
void UGPickerSelector::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
    {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    event->accept();
    if (m_scrollDrag)
    {
        m_scrollDrag = false;
        if (QScroller::scroller(this)->handleInput(QScroller::InputRelease, event->position(), event->timestamp()))
            m_pressPosition.reset();
    }
    _releaseSelection(event->position());
}
//=========================================================
void UGPickerSelector::_cancelSelectionIfMoved(const QPointF& position)
{
    if (m_pressPosition && (position - *m_pressPosition).manhattanLength() >= QApplication::startDragDistance())
        m_pressPosition.reset();
}
//=========================================================
void UGPickerSelector::_releaseSelection(const QPointF& position)
{
    _cancelSelectionIfMoved(position);
    const bool isTap = m_pressPosition.has_value();
    m_pressPosition.reset();
    if (!isTap || m_step <= 0 || !QRectF(rect()).contains(position)) return;

    const auto index = static_cast<uint32_t>((position.y() + m_offset) / m_step);
    if (index >= m_entries->size()) return;
    hide();
    emit onSelect(index);
}
//=========================================================
void UGPickerSelector::mouseMoveEvent(QMouseEvent* event)
{
    _cancelSelectionIfMoved(event->position());
    if (m_scrollDrag && event->buttons().testFlag(Qt::LeftButton))
    {
        if (QScroller::scroller(this)->handleInput(QScroller::InputMove, event->position(), event->timestamp()))
            m_pressPosition.reset();
        event->accept();
        return;
    }
    if (UGConfiguration::instance().pointingDevice() != PointingDevice::Mouse)
    {
        QWidget::mouseMoveEvent(event);
        return;
    }

    m_cursor = event->pos();
    update();
    QWidget::mouseMoveEvent(event);
}
//=========================================================
void UGPickerSelector::wheelEvent(QWheelEvent* event)
{
    qreal delta = event->pixelDelta().y();
    if (qFuzzyIsNull(delta)) delta = event->angleDelta().y() / 120.0 * std::max(1, m_step) * 3;
    m_scrollDrag = false;
    m_pressPosition.reset();
    QScroller::scroller(this)->stop();

    if (delta > 0)
        decOffset(delta);
    else
        incOffset(-delta);

    update();
    event->accept();
}
//=========================================================
void UGPickerSelector::hideEvent(QHideEvent* event)
{
    m_scrollDrag = false;
    m_pressPosition.reset();
    QScroller::scroller(this)->stop();
    emit onHide();
    QWidget::hideEvent(event);
}
//=========================================================
void UGPickerSelector::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::FontChange) update();
    QWidget::changeEvent(event);
}
//=========================================================
void UGPickerSelector::resizeEvent(QResizeEvent* event)
{
    m_geometryRequired = true;
    QWidget::resizeEvent(event);
}
//=========================================================
QRect UGPickerSelector::_cappedToScreen(const QRect& r)
{
    QScreen* screen = QApplication::screenAt(r.topLeft());

    if (!screen && parentWidget()) screen = parentWidget()->screen();

    if (!screen) screen = QApplication::primaryScreen();

    if (!screen) return r;

    QRect screenRect = screen->availableGeometry();
    if (!screenRect.isValid()) screenRect = screen->geometry();
    if (!screenRect.isValid()) return r;
    QRect ret(r);
    const int pickerBottom = r.top() + m_step - 1;
    const int below = std::max(0, screenRect.bottom() - r.top() + 1);
    const int above = std::max(0, pickerBottom - screenRect.top() + 1);
    if (r.height() > below && above > below)
    {
        ret.setHeight(std::max(1, std::min(r.height(), above)));
        ret.moveBottom(pickerBottom);
    }
    else ret.setHeight(std::max(1, std::min(r.height(), below)));
    ret.setWidth(std::min(std::max(1, r.width()), screenRect.width()));
    ret.moveLeft(std::clamp(ret.left(), screenRect.left(), screenRect.right() - ret.width() + 1));
    ret.moveTop(std::clamp(ret.top(), screenRect.top(), screenRect.bottom() - ret.height() + 1));

    return ret;
}
//=========================================================
void UGPickerSelector::incOffset(float x)
{
    int max = maxOffset();
    x       = ceil(x);

    if (m_offset + x > max)
    {
        m_offset       = max;
        m_snapToBottom = true;  // snap
    }
    else
        m_offset += x;
}
//=========================================================
void UGPickerSelector::decOffset(float x)
{
    if (m_offset - x < 0)
        m_offset = 0;
    else
        m_offset -= x;

    m_snapToBottom = false;  // unsnap
}
//=========================================================
int UGPickerSelector::maxOffset() { return std::max(0, static_cast<int>(m_entries->size() * m_step) - height()); }
//=========================================================
void UGPickerSelector::_onTimerTick()
{
    const qint64 steps = m_newEntryAnimTimer.takeSteps();
    for (qint64 step = 0; step < steps && m_newEntryAnimTimer.isActive(); ++step)
    {
        if (m_newEntryAnimation)
            m_newEntryAnimation--;
        else
            m_newEntryAnimTimer.stop();

        if (m_snapToBottom)
            if (m_offset < maxOffset()) incOffset((float)m_step / 25.0f);
    }
    if (steps) update();
}
//=========================================================
UGPickerSelector::UGPickerSelector(QList<UltraEntry>* list, QWidget* parent)
    : QWidget(parent, Qt::Popup | Qt::NoDropShadowWindowHint),
      m_entries(list),
      m_maxLines(20),
      m_step(0),
      m_offset(0),
      m_newEntryAnimTimer(this),
      m_newEntryAnimation(0),
      m_snapToBottom(false),
      m_palette(),
      m_radius(0),
      m_border(false),
      m_geometryRequired(true),
      m_frame()
{
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);
    m_newEntryAnimTimer.setInterval(10);
    m_newEntryAnimTimer.setSingleShot(false);
    setMouseTracking(UGConfiguration::instance().pointingDevice() == PointingDevice::Mouse);
    auto* scroller = QScroller::scroller(this);
    auto properties = scroller->scrollerProperties();
    properties.setScrollMetric(QScrollerProperties::HorizontalOvershootPolicy, QScrollerProperties::OvershootAlwaysOff);
    properties.setScrollMetric(QScrollerProperties::VerticalOvershootPolicy, QScrollerProperties::OvershootAlwaysOff);
    scroller->setScrollerProperties(properties);

    connect(&m_newEntryAnimTimer, SIGNAL(timeout()), this, SLOT(_onTimerTick()));
}
//=========================================================
void UGPickerSelector::move_resize(QRect r)
{
    m_step = r.height();

    r.setHeight(r.height() * (m_entries->size() > m_maxLines ? m_maxLines : m_entries->size()));
    r = _cappedToScreen(r);

    move(r.topLeft());
    resize(r.size());

    m_offset       = 0;
    m_snapToBottom = false;
}
//=========================================================
bool UGPickerSelector::event(QEvent* event)
{
    if (event->type() == QEvent::ScrollPrepare)
    {
        auto* prepare = static_cast<QScrollPrepareEvent*>(event);
        prepare->setViewportSize(size());
        prepare->setContentPosRange(QRectF(0, 0, 0, maxOffset()));
        prepare->setContentPos(QPointF(0, m_offset));
        prepare->accept();
        return true;
    }
    if (event->type() == QEvent::Scroll)
    {
        auto* scroll = static_cast<QScrollEvent*>(event);
        m_offset = std::clamp(static_cast<int>(std::lround(scroll->contentPos().y())), 0, maxOffset());
        m_snapToBottom = false;
        m_cursor = QPoint(-1, -1);
        update();
        event->accept();
        return true;
    }
    return QWidget::event(event);
}
//=========================================================
void UGPickerSelector::setMaxLines(uint32_t lines) { m_maxLines = lines; }
//=========================================================
void UGPickerSelector::newEntry()
{
    if (!isVisible()) return;

    m_newEntryAnimation = 25;
    m_newEntryAnimTimer.start();
}
//=========================================================
void UGPickerSelector::set_palette(const QPalette& p)
{
    m_palette = p;
    update();
}
//=========================================================
void UGPickerSelector::setBorder(bool border)
{
    if (m_border == border) return;
    m_border           = border;
    m_geometryRequired = true;
    update();
}
//=========================================================
void UGPickerSelector::setRadius(uint8_t radius)
{
    if (m_radius == radius) return;
    m_radius           = radius;
    m_geometryRequired = true;
    update();
}
//=========================================================
void UGPicker::_computeGeometry()
{
    m_frame.clear();
    QRectF r(rect());

    if (m_border)
        r.adjust(PickerBorderInset, PickerBorderInset, -PickerBorderInset, -PickerBorderInset);
    else
        r.adjust(-1.0, -1.0, 1.0, 1.0);

    if (m_radius)
        m_frame.addRoundedRect(r, m_radius, m_radius);
    else
        m_frame.addRect(r);

    m_geometryRequired = false;
}
//=========================================================
void UGPicker::_updateSelectorPos()
{
    m_selector.move_resize(QRect(mapToGlobal(QPoint(0, 0)), size()));
}
//=========================================================
void UGPicker::paintEvent(QPaintEvent* event)
{
    (void)event;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (m_geometryRequired) _computeGeometry();

    painter.save();
    if (m_border)
        painter.setPen(QPen(palette().buttonText(), PickerBorderWidth, Qt::SolidLine, Qt::RoundCap, Qt::MiterJoin));
    else
        painter.setPen(QPen(Qt::NoPen));

    painter.setBrush(QBrush(palette().button()));
    painter.drawPath(m_frame);
    painter.restore();

    QString text = "-";

    if (m_index != -1 && !m_entries.empty()) text = m_entries[m_index].text;

    painter.drawText(rect().adjusted(MARGIN_LEFT, 0, -(height() / 2), 0), Qt::AlignVCenter | Qt::AlignLeft,
                     text);

    QRectF icon(0, 0, (float)height() / 4.0f, (float)height() / 4.0f);
    icon.moveCenter(QPointF((float)width() - icon.width(), (float)height() / 2.0f));

    painter.setPen(QPen(palette().accent().color(), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    const qreal inset = 1.0;
    const qreal left = icon.left() + inset;
    const qreal right = icon.right() - inset;
    const qreal top = icon.top() + inset;
    const qreal bottom = icon.bottom() - inset;
    painter.drawLine(QPointF(left, top), QPointF(right, top));
    painter.drawLine(QPointF(left, icon.center().y()), QPointF(right, icon.center().y()));
    painter.drawLine(QPointF(left, bottom), QPointF(right, bottom));
}
//=========================================================
void UGPicker::moveEvent(QMoveEvent* event)
{
    _updateSelectorPos();
    QWidget::moveEvent(event);
}
//=========================================================
void UGPicker::resizeEvent(QResizeEvent* event)
{
    _updateSelectorPos();
    m_geometryRequired = true;
    QWidget::resizeEvent(event);
}
//=========================================================
void UGPicker::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::FontChange)
        m_selector.setFont(font());
    else if (event->type() == QEvent::PaletteChange)
        m_selector.set_palette(palette());

    QWidget::changeEvent(event);
}
//=========================================================
void UGPicker::mousePressEvent(QMouseEvent* event)
{
    _updateSelectorPos();
    m_open = true;
    m_selector.show();
    hide();
    update();
    QWidget::mousePressEvent(event);
}
//=========================================================
void UGPicker::_selected(uint32_t index)
{
    if (index >= m_entries.size()) return;

    m_index = index;
    emit onPick(&m_entries[index]);
    update();
}
//=========================================================
void UGPicker::_selectorHide()
{
    m_open = false;
    if (!m_destroying) show();
    update();
}
//=========================================================
UGPicker::UGPicker(QWidget* parent)
    : QWidget(parent),
      m_entries(),
      m_selector(&m_entries, this),
      m_index(-1),
      m_open(false),
      m_destroying(false),
      m_border(false),
      m_radius(0),
      m_geometryRequired(true),
      m_frame()
{
    setMouseTracking(false);
    auto policy = sizePolicy();
    policy.setRetainSizeWhenHidden(true);
    setSizePolicy(policy);

    m_selector.hide();
    connect(&m_selector, SIGNAL(onSelect(uint32_t)), this, SLOT(_selected(uint32_t)));
    connect(&m_selector, SIGNAL(onHide()), this, SLOT(_selectorHide()));
}
//=========================================================
UGPicker::~UGPicker() { m_destroying = true; }
//=========================================================
void UGPicker::addEntry(const UltraEntry& entry)
{
    m_entries.push_back(entry);
    if (m_entries.size() == 1) update();

    m_selector.newEntry();
}
//=========================================================
void UGPicker::setMaxLines(uint32_t lines) { m_selector.setMaxLines(lines); }
//=========================================================
void UGPicker::setBorder(bool border)
{
    if (m_border == border) return;
    m_border           = border;
    m_selector.setBorder(border);
    m_geometryRequired = true;
    update();
}
//=========================================================
void UGPicker::setRadius(uint8_t radius)
{
    if (m_radius == radius) return;
    m_radius = radius;
    m_selector.setRadius(radius);
    m_geometryRequired = true;
    update();
}
//=========================================================
int32_t UGPicker::currentID() const
{
    auto e = current();
    if (!e) return UG_INVALID_ID;
    return e->id;
}
//=========================================================
const UltraEntry* UGPicker::current() const
{
    if (m_index == -1 || m_index >= m_entries.size()) return nullptr;
    return &m_entries[m_index];
}
//=========================================================
void UGPicker::clear()
{
    m_entries.clear();
    m_index = -1;
    m_selector.hide();
    update();
}
//=========================================================
