#include "kline_painter.h"
#include <QPainterPath>
#include <algorithm>
#include <cmath>

KLinePainter::KLinePainter(QQuickItem* parent)
    : QQuickPaintedItem(parent) {
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::AllButtons);
}

void KLinePainter::setData(const std::vector<KLineBar>& bars) {
    m_bars = bars;
    m_visibleCount = static_cast<int>(bars.size());
    update();
}

void KLinePainter::setMA(std::shared_ptr<MA> ma) {
    m_ma = ma;
    update();
}

void KLinePainter::setSubIndicator(std::shared_ptr<TechnicalIndicator> ind) {
    m_subIndicator = ind;
    update();
}

void KLinePainter::setShowVolume(bool visible) {
    m_showVolume = visible;
    update();
}

void KLinePainter::setShowIndicator(bool visible) {
    m_showIndicator = visible;
    update();
}

void KLinePainter::setBlindMode(bool blind) {
    m_blindMode = blind;
    update();
}

void KLinePainter::setVisibleCount(int count) {
    m_visibleCount = std::min(count, static_cast<int>(m_bars.size()));
    update();
}

void KLinePainter::paint(QPainter* p) {
    int w = static_cast<int>(width());
    int h = static_cast<int>(height());
    QRect fullRect(0, 0, w, h);
    p->fillRect(fullRect, QColor(18, 18, 22));

    if (m_bars.empty()) return;

    int mainH = static_cast<int>(h * 0.6);
    int volH = m_showVolume ? static_cast<int>(h * 0.2) : 0;
    int indH = m_showIndicator ? (h - mainH - volH) : 0;

    QRect mainRect(0, 0, w, mainH);
    autoFitViewport(mainRect);
    paintCandles(p, mainRect);
    paintMA(p, mainRect, m_priceMin, m_priceMax);

    if (m_showVolume)
        paintVolume(p, QRect(0, mainH, w, volH));

    if (m_showIndicator)
        paintIndicator(p, QRect(0, mainH + volH, w, indH));
}

void KLinePainter::autoFitViewport(const QRect& rect) {
    int count = std::max(1, m_visibleCount);
    int start = std::max(0, m_visibleCount - 200); // view last 200 bars

    m_priceMin = m_bars[start].low;
    m_priceMax = m_bars[start].high;
    for (int i = start; i < count; ++i) {
        m_priceMin = std::min(m_priceMin, m_bars[i].low);
        m_priceMax = std::max(m_priceMax, m_bars[i].high);
    }

    double padding = (m_priceMax - m_priceMin) * 0.05;
    if (padding < 0.01) padding = 1.0;
    m_priceMin -= padding;
    m_priceMax += padding;

    int visibleInView = std::min(count, 100);
    m_candleWidth = std::max(2.0,
        (rect.width() - 10.0) / static_cast<double>(visibleInView) - 1.0);
}

double KLinePainter::toScreenY(double price, double priceMin,
                                double priceMax,
                                double top, double bottom) const {
    if (priceMax <= priceMin) return (top + bottom) / 2.0;
    double ratio = (price - priceMin) / (priceMax - priceMin);
    return bottom - ratio * (bottom - top);
}

void KLinePainter::paintCandles(QPainter* p, const QRect& rect) {
    int count = m_visibleCount;
    if (count <= 0) return;

    double cw = m_candleWidth;
    double spacing = 1.0;
    double totalW = cw + spacing;

    // Only paint visible bars (viewport clipping)
    int firstVisible = std::max(0, count - 100);
    // Scroll to show latest bars
    double startX = rect.width() - 10.0 - (count - firstVisible) * totalW;

    for (int i = firstVisible; i < count; ++i) {
        double x = startX + (i - firstVisible) * totalW;
        if (x < -cw || x > rect.width()) continue;

        const auto& bar = m_bars[i];
        bool isUp = bar.close >= bar.open;
        QColor color = isUp ? m_upColor : m_downColor;

        double openY = toScreenY(bar.open, m_priceMin, m_priceMax,
                                  rect.top(), rect.bottom());
        double closeY = toScreenY(bar.close, m_priceMin, m_priceMax,
                                   rect.top(), rect.bottom());
        double highY = toScreenY(bar.high, m_priceMin, m_priceMax,
                                  rect.top(), rect.bottom());
        double lowY = toScreenY(bar.low, m_priceMin, m_priceMax,
                                 rect.top(), rect.bottom());

        // Wick
        p->setPen(QPen(color, 1));
        p->drawLine(QPointF(x + cw/2, highY), QPointF(x + cw/2, lowY));

        // Body
        double bodyTop = isUp ? closeY : openY;
        double bodyBottom = isUp ? openY : closeY;
        double bodyH = std::max(1.0, bodyBottom - bodyTop);

        p->setBrush(isUp ? color : color);
        p->setPen(isUp ? QPen(m_upColor.darker(120), 1)
                       : QPen(m_downColor.darker(120), 1));
        p->drawRect(QRectF(x, bodyTop, cw, bodyH));
    }
}

void KLinePainter::paintMA(QPainter* p, const QRect& rect,
                            double priceMin, double priceMax) {
    if (!m_ma || m_bars.empty()) return;

    auto output = m_ma->compute(m_bars);
    int count = m_visibleCount;
    if (count <= 0) return;

    // Match candle positioning
    int firstVisible = std::max(0, count - 100);
    double totalW = m_candleWidth + 1.0;
    double startX = rect.width() - 10.0 - (count - firstVisible) * totalW;

    for (const auto& line : output.lines) {
        QPen pen(line.color, static_cast<int>(line.lineWidth));
        p->setPen(pen);

        QPainterPath path;
        bool started = false;
        for (int i = firstVisible; i < count; ++i) {
            if (std::isnan(line.values[i])) continue;
            double x = startX + (i - firstVisible) * totalW + m_candleWidth / 2;
            double y = toScreenY(line.values[i], priceMin, priceMax,
                                 rect.top(), rect.bottom());
            if (!started) { path.moveTo(x, y); started = true; }
            else path.lineTo(x, y);
        }
        p->drawPath(path);
    }
}

void KLinePainter::paintVolume(QPainter* p, const QRect& rect) {
    if (m_bars.empty()) return;
    int count = m_visibleCount;
    if (count <= 0) return;

    double cw = m_candleWidth;
    double spacing = 1.0;
    double totalW = cw + spacing;

    int firstVisible = std::max(0, count - 100);
    double startX = rect.width() - 10.0 - (count - firstVisible) * totalW;

    // Find max volume in visible range
    double maxVol = 0.0;
    for (int i = firstVisible; i < count; ++i)
        maxVol = std::max(maxVol, m_bars[i].volume);
    if (maxVol <= 0.0) maxVol = 1.0;

    for (int i = firstVisible; i < count; ++i) {
        double x = startX + (i - firstVisible) * totalW;
        if (x < -cw || x > rect.width()) continue;

        const auto& bar = m_bars[i];
        bool isUp = bar.close >= bar.open;
        QColor color = isUp ? m_upColor : m_downColor;
        color.setAlpha(140);

        double volH = (bar.volume / maxVol) * rect.height() * 0.9;
        p->setBrush(color);
        p->setPen(Qt::NoPen);
        p->drawRect(QRectF(x, rect.bottom() - volH, cw, volH));
    }

    // Draw VOL5, VOL10 lines
    if (count > 10) {
        p->setPen(QPen(QColor(255, 255, 0, 120), 1));
        for (int i = firstVisible + 5; i < count; ++i) {
            double sum5 = 0;
            for (int t = i - 4; t <= i; ++t) sum5 += m_bars[t].volume;
            double avg5 = sum5 / 5.0;
            double x = startX + (i - firstVisible) * totalW + cw/2;
            double y = rect.bottom() - (avg5 / maxVol) * rect.height() * 0.9;
            if (i == firstVisible + 5) p->drawPoint(QPointF(x, y));
            else {
                double prevX = startX + (i - 1 - firstVisible) * totalW + cw/2;
                double sumPrev = 0;
                for (int t = i - 5; t <= i - 1; ++t) sumPrev += m_bars[t].volume;
                double prevY = rect.bottom() - ((sumPrev/5.0) / maxVol) * rect.height() * 0.9;
                p->drawLine(QPointF(prevX, prevY), QPointF(x, y));
            }
        }
    }
}

void KLinePainter::paintIndicator(QPainter* p, const QRect& rect) {
    if (!m_subIndicator || m_bars.empty()) return;
    int count = m_visibleCount;
    if (count <= 0) return;

    auto output = m_subIndicator->compute(m_bars);

    // Auto-fit Y range
    double yMin = output.yMin, yMax = output.yMax;
    if (yMin >= yMax) {
        yMin = 1e9; yMax = -1e9;
        for (const auto& line : output.lines) {
            int first = std::max(0, count - 100);
            for (int i = first; i < count; ++i) {
                if (!std::isnan(line.values[i])) {
                    yMin = std::min(yMin, line.values[i]);
                    yMax = std::max(yMax, line.values[i]);
                }
            }
        }
        if (yMin >= yMax) { yMin -= 1; yMax += 1; }
        double padding = (yMax - yMin) * 0.1;
        yMin -= padding; yMax += padding;
    }

    auto toY = [&](double v) {
        if (yMax <= yMin) return (rect.top() + rect.bottom()) / 2.0;
        return rect.bottom() - (v - yMin) / (yMax - yMin) * rect.height();
    };

    int firstVisible = std::max(0, count - 100);
    double totalW = m_candleWidth + 1.0;
    double startX = rect.width() - 10.0 - (count - firstVisible) * totalW;

    // Draw indicator lines
    for (const auto& line : output.lines) {
        p->setPen(QPen(line.color, line.lineWidth));
        QPainterPath path;
        bool started = false;
        for (int i = firstVisible; i < count; ++i) {
            if (std::isnan(line.values[i])) continue;
            double x = startX + (i - firstVisible) * totalW + m_candleWidth/2;
            double y = toY(line.values[i]);
            if (!started) { path.moveTo(x, y); started = true; }
            else path.lineTo(x, y);
        }
        p->drawPath(path);
    }

    // Draw MACD histogram
    if (!output.histogram.empty()) {
        double zeroY = toY(0.0);
        for (int i = firstVisible; i < count; ++i) {
            double v = output.histogram[i];
            if (std::isnan(v)) continue;
            double x = startX + (i - firstVisible) * totalW;
            double y = toY(v);
            p->setBrush(v >= 0 ? m_upColor : m_downColor);
            p->setPen(Qt::NoPen);
            p->drawRect(QRectF(x, std::min(zeroY, y), m_candleWidth * 0.6,
                               std::abs(y - zeroY)));
        }
    }

    // Draw zero line
    p->setPen(QPen(QColor(80, 80, 80), 1, Qt::DashLine));
    double zeroY = toY(0.0);
    p->drawLine(QPointF(startX, zeroY),
                QPointF(startX + (count - firstVisible) * totalW, zeroY));

    // Indicator name label
    p->setPen(QColor(180, 180, 180));
    p->drawText(rect.left() + 5, rect.top() + 12,
                m_subIndicator->name());
}
