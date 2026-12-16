#include "ugplotter.h"

#include <QPainter>
#include <QPainterPath>
#include <QPdfWriter>
#include <QPixmap>
#include <cmath>

#include "ultragui.h"
#include "private/peakpath.h"

#define LEFT_MARGIN 30
#define RIGHT_MARGIN 10
#define TOP_MARGIN 10
#define BUFFER_SIZE 10000

using namespace gui;

//===============================================
void UGPlotter::paintEvent(QPaintEvent* event)
{
    (void)event;
    QPainter painter(this);
    if (m_externalPaint)
    {
        painter.save();
        _drawBackground(painter);
        painter.restore();
        painter.save();
        _drawTimeAxis(painter);
        painter.restore();
    }
    else
    {
        m_background.paint(painter, *this, [this](QPainter& layer) { _drawBackground(layer); });
        m_timeAxis.paint(painter, *this, [this](QPainter& layer) { _drawTimeAxis(layer); },
                         QRect(0, std::max(0, height() / 2 - 3), width(), 20));
    }
    const qreal ratio = std::max(devicePixelRatioF(), std::abs(painter.deviceTransform().m11()));
    if (m_traceDirty || m_traceSize != size() || !qFuzzyCompare(m_traceRatio, ratio) || m_externalPaint)
    {
        _buildTrace(ratio);
        m_traceSize = size();
        m_traceRatio = ratio;
        m_traceDirty = m_externalPaint;
    }
    painter.translate(LEFT_MARGIN, height() / 2);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(palette().accent(), 1));
    painter.drawPath(m_trace);
}

void UGPlotter::_drawBackground(QPainter& painter)
{
    int w = width();
    int h = height();
    painter.fillRect(QRect(0, 0, w, h), (m_selected && !m_externalPaint) ? palette().base().color().lighter()
                                                                         : palette().base());
    QPoint top(LEFT_MARGIN, TOP_MARGIN);
    QPoint bottom(LEFT_MARGIN, h - TOP_MARGIN);
    QPoint origin(LEFT_MARGIN, h / 2);
    QPoint right(w - RIGHT_MARGIN, h / 2);

    float span       = w - RIGHT_MARGIN - LEFT_MARGIN;         // pixel count for the x axis
    float range      = ((float)h / 2.0f) - (float)TOP_MARGIN;  // pixel count for half of y axis

    // draw
    painter.drawLine(top, bottom - QPoint(0, 1));
    painter.drawLine(origin, right);
    painter.translate(origin);

    // vertical scale notches
    painter.drawLine(QPointF(-3.0f, range), QPointF(3.0f, range));
    painter.drawLine(QPointF(-3.0f, -range), QPointF(3.0f, -range));
    painter.drawLine(QPointF(-3.0f, range / 2.0f), QPointF(3.0f, range / 2.0f));
    painter.drawLine(QPointF(-3.0f, -range / 2.0f), QPointF(3.0f, -range / 2.0f));
    painter.drawLine(QPointF(-2.0f, range / 4.0f), QPointF(2.0f, range / 4.0f));
    painter.drawLine(QPointF(-2.0f, -range / 4.0f), QPointF(2.0f, -range / 4.0f));
    painter.drawLine(QPointF(-2.0f, (range / 4.0f) * 3.0f), QPointF(2.0f, (range / 4.0f) * 3.0f));
    painter.drawLine(QPointF(-2.0f, -(range / 4.0f) * 3.0f), QPointF(2.0f, -(range / 4.0f) * 3.0f));

    // lines
    painter.save();
    painter.setPen(QPen(UltraGui::faded(palette().text().color(), 0.2f), 1));
    painter.drawLine(QPointF(3.0f, range), QPointF(span, range));
    painter.drawLine(QPointF(3.0f, -range), QPointF(span, -range));
    painter.drawLine(QPointF(3.0f, range / 2.0f), QPointF(span, range / 2.0f));
    painter.drawLine(QPointF(3.0f, -range / 2.0f), QPointF(span, -range / 2.0f));
    painter.drawLine(QPointF(2.0f, range / 4.0f), QPointF(span, range / 4.0f));
    painter.drawLine(QPointF(2.0f, -range / 4.0f), QPointF(span, -range / 4.0f));
    painter.drawLine(QPointF(2.0f, (range / 4.0f) * 3.0f), QPointF(span, (range / 4.0f) * 3.0f));
    painter.drawLine(QPointF(2.0f, -(range / 4.0f) * 3.0f), QPointF(span, -(range / 4.0f) * 3.0f));
    painter.restore();

    // text
    painter.setPen(QPen(palette().text(), 1));
    auto f = painter.font();
    f.setPixelSize(14);
    f.setBold(true);
    painter.setFont(f);
    painter.drawText(QRectF(QPointF(0, -range), QPointF(span, -(range / 4.0f) * 3.0f)), m_name,
                     QTextOption(Qt::AlignCenter));

    f.setPixelSize(8);
    painter.setFont(f);

    painter.setPen(QPen(palette().text(), 1));
    _drawFloat(painter, -m_verticalScale, {-4.0f, range}, true);
    _drawFloat(painter, m_verticalScale, {-4.0f, -range}, true);
    _drawFloat(painter, -m_verticalScale / 2.0f, {-4.0f, range / 2.0f}, true);
    _drawFloat(painter, m_verticalScale / 2.0f, {-4.0f, -range / 2.0f}, true);
    _drawFloat(painter, -m_verticalScale / 4.0f, {-4.0f, range / 4.0f}, true);
    _drawFloat(painter, m_verticalScale / 4.0f, {-4.0f, -range / 4.0f}, true);
    _drawFloat(painter, -(m_verticalScale / 4.0f) * 3.0f, {-4.0f, (range / 4.0f) * 3.0f}, true);
    _drawFloat(painter, (m_verticalScale / 4.0f) * 3.0f, {-4.0f, -(range / 4.0f) * 3.0f}, true);

}

void UGPlotter::_drawTimeAxis(QPainter& painter)
{
    const float span = width() - RIGHT_MARGIN - LEFT_MARGIN;
    const float xSamplePix = (m_sample / m_horizontalRange) * span;
    const float xNotchPix = (m_notch / m_horizontalRange) * span;
    painter.translate(LEFT_MARGIN, height() / 2);
    // time scale notches
    {
        uint32_t biased       = m_sampleCount - m_cursor;
        float samplesPerNotch = m_notch / m_sample;
        float translated      = fmod((float)biased, samplesPerNotch);
        float n               = span - (translated * xSamplePix);
        float f               = ((float)biased - translated) * m_sample;

        painter.setPen(QPen(palette().text(), 1));

        while (std::isfinite(n) && xNotchPix > 0)
        {
            painter.drawLine(QPointF(n, -2), QPointF(n, 2));

            if (f > -0.001f) _drawFloat(painter, f, {n, 10.0f}, n + 50 > span + RIGHT_MARGIN);

            f -= m_notch;
            n -= xNotchPix;

            if (n <= 0.0f) break;
        }
    }

}

void UGPlotter::_buildTrace(qreal ratio)
{
    detail::PeakPath path(m_trace, ratio, !m_externalPaint);
    if (m_data.size() < 2 || m_cursor >= m_data.size()) return;
    const float span = width() - RIGHT_MARGIN - LEFT_MARGIN;
    const float xSamplePix = (m_sample / m_horizontalRange) * span;
    const float range = height() / 2.0f - TOP_MARGIN;
    const float yStep = range / m_verticalScale;
    if (!(xSamplePix > 0) || !std::isfinite(yStep)) return;
    QPointF p(m_plotFromLeft ? 0 : span, 0);
    for (qsizetype i = m_cursor; i < m_data.size(); ++i)
    {
        p.setY(-yStep * m_data.at(i));
        path.add(p);
        if (m_plotFromLeft ? p.x() > span : p.x() <= 1) break;
        p.rx() += m_plotFromLeft ? xSamplePix : -xSamplePix;
    }
}
//===============================================
void UGPlotter::_drawFloat(QPainter& painter, float number, const QPointF& pos, bool alignRight)
{
    painter.save();
    QRectF r(0, 0, 50.0f, 10.0f);

    r.moveCenter(pos);

    if (alignRight)
        r.moveRight(pos.x());
    else
        r.moveLeft(pos.x());

    auto f = painter.font();
    f.setPixelSize(8);
    painter.setFont(f);
    auto str = QString("%1").arg(number, 0, 'f', 2);

    // while (str.size() > 3)
    // {
    //     if (str[str.size() - 2] == '.') break;
    //     if (str[str.size() - 1] != '0') break;
    //     str.remove(str.size() - 1, 1);
    // }

    painter.drawText(r, str, QTextOption((alignRight ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter));
    painter.restore();
}
//===============================================
void UGPlotter::zoomIn_X()
{
    if ((m_horizontalRange - m_horizontalZoomStep) > 0) m_horizontalRange -= m_horizontalZoomStep;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
void UGPlotter::zoomOut_X()
{
    m_horizontalRange += m_horizontalZoomStep;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
void UGPlotter::zoomIn_Y()
{
    if ((m_verticalScale - m_verticalScaleZoomStep) > 0) m_verticalScale -= m_verticalScaleZoomStep;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
void UGPlotter::zoomOut_Y()
{
    m_verticalScale += m_verticalScaleZoomStep;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
void UGPlotter::scroll_L()
{
    if ((m_cursor + m_cursorStep) < (uint32_t)m_data.size()) m_cursor += m_cursorStep;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    update();
}
//===============================================
void UGPlotter::scroll_R()
{
    if (m_cursor > m_cursorStep)
        m_cursor -= m_cursorStep;
    else
        m_cursor = 0;

    m_traceDirty = true;
    m_timeAxis.invalidate();
    update();
}
//===============================================
void UGPlotter::resetCursor()
{
    m_cursor = 0;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    update();
}
//===============================================
UGPlotter::UGPlotter(QWidget* parent)
    : QWidget(parent),
      m_verticalScale(1.0f),
      m_verticalScaleZoomStep(0.5f),
      m_horizontalRange(10.0f),
      m_horizontalZoomStep(1.0f),
      m_notch(1.0f),
      m_sample(0.2f),
      m_cursor(0),
      m_cursorStep(10),
      m_sampleCount(0),
      m_plotFromLeft(false),
      m_name(),
      m_selected(false),
      m_paused(false),
      m_externalPaint(false)
{
    setAttribute(Qt::WA_OpaquePaintEvent, true);
}
//===============================================
void UGPlotter::setVerticalScale(float max, float step)
{
    m_verticalScaleZoomStep = step;
    m_verticalScale         = max;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
void UGPlotter::setHorizontalScale(float range, float sampleDuration, float step)
{
    m_horizontalRange    = range;
    m_sample             = sampleDuration;
    m_horizontalZoomStep = step;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
void UGPlotter::setNotchDuration(float duration)
{
    m_notch = duration;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
void UGPlotter::setHorizontalZoomStep(float step) { m_horizontalZoomStep = step; }
//===============================================
void UGPlotter::clear()
{
    m_data.clear();
    m_sampleCount = 0;
    m_cursor      = 0;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    update();
}
//===============================================
void UGPlotter::add(float value)
{
    if (m_paused) return;

    m_data.push_front(value);
    m_sampleCount++;

    if (m_data.size() == BUFFER_SIZE) m_data.pop_back();

    m_traceDirty = true;
    m_timeAxis.invalidate();
    update();
}
//===============================================
void UGPlotter::setName(const QString& name)
{
    if (m_name == name) return;
    m_name = name;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
QString UGPlotter::name() { return m_name; }
//===============================================
void UGPlotter::setSelected(bool selected)
{
    if (m_selected == selected) return;
    m_selected = selected;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    m_background.invalidate();
    update();
}
//===============================================
void UGPlotter::renderTo(QPaintDevice* device)
{
    m_externalPaint = true;
    render(device, QPoint(), QRegion(), RenderFlags());
    m_externalPaint = false;
}
//===============================================
void UGPlotter::renderTo(QPainter* painter)
{
    m_externalPaint = true;
    render(painter, QPoint(), QRegion(), RenderFlags());
    m_externalPaint = false;
}
//===============================================
void UGPlotter::setPaused(bool paused)
{
    m_paused = paused;
    if (!paused) m_cursor = 0;
    m_traceDirty = true;
    m_timeAxis.invalidate();
    update();
}
//===============================================
void UGPlotter::setScrollStep(float step) { m_cursorStep = ceil(step / m_sample); }
//===============================================
void UGPlotter::setScrollStep(uint32_t step) { m_cursorStep = step; }
//===============================================
gui::UGPlotter::~UGPlotter() {}
//===============================================
