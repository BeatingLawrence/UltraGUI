#ifndef ULTRAGUI_PEAKPATH_H
#define ULTRAGUI_PEAKPATH_H

#include <QPainterPath>
#include <algorithm>
#include <array>
#include <cmath>

namespace gui::detail
{
// Retain the first, minimum, maximum and last sample in each physical pixel
// column, in their original order. Never average away an isolated spike.
class PeakPath
{
    struct Sample { QPointF point; qint64 order; };
public:
    PeakPath(QPainterPath& path, qreal ratio, bool reduce = true)
        : m_path(path), m_ratio(ratio), m_reduce(reduce) { m_path.clear(); }
    ~PeakPath() { flush(); }

    void moveTo(QPointF point)
    {
        flush();
        m_segment = false;
        add(point);
    }

    void add(QPointF point)
    {
        if (!std::isfinite(point.x()) || !std::isfinite(point.y()))
        {
            flush();
            m_segment = false;
            return;
        }
        if (!m_reduce)
        {
            append(point);
            return;
        }
        const qint64 column = static_cast<qint64>(std::floor(point.x() * m_ratio));
        if (m_count && column != m_column) flush();
        const Sample sample{point, m_count++};
        if (m_count == 1)
        {
            m_column = column;
            m_first = m_min = m_max = sample;
        }
        if (point.y() < m_min.point.y()) m_min = sample;
        if (point.y() > m_max.point.y()) m_max = sample;
        m_last = sample;
    }

    void flush()
    {
        if (!m_count) return;
        std::array<Sample, 4> samples{m_first, m_min, m_max, m_last};
        std::sort(samples.begin(), samples.end(), [](const Sample& a, const Sample& b) { return a.order < b.order; });
        qint64 last = -1;
        for (const auto& sample : samples)
            if (sample.order != last)
            {
                append(sample.point);
                last = sample.order;
            }
        m_count = 0;
    }

private:
    void append(QPointF point)
    {
        if (m_segment) m_path.lineTo(point);
        else m_path.moveTo(point);
        m_segment = true;
    }
    QPainterPath& m_path;
    qreal m_ratio;
    bool m_reduce;
    bool m_segment = false;
    qint64 m_column = 0, m_count = 0;
    Sample m_first{}, m_min{}, m_max{}, m_last{};
};
}  // namespace gui::detail
#endif
