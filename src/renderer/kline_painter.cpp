#include "kline_painter.h"
#include <QPainterPath>
#include <QWheelEvent>
#include <QMouseEvent>
#include <algorithm>
#include <cmath>

KLinePainter::KLinePainter(QQuickItem* parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
    setAcceptHoverEvents(true);
    setFlag(ItemAcceptsInputMethod, true);
    setFocusPolicy(Qt::StrongFocus);
}

void KLinePainter::setZoomLevel(double z) {
    m_zoom = std::max(0.2, std::min(z, 10.0));
    m_candleWidth = 6.0 * m_zoom;
    emit zoomChanged();
    update();
}

void KLinePainter::setScrollOffset(int o) {
    m_scrollOffset = o;
    m_autoScroll = false;
    emit scrollChanged();
    update();
}

void KLinePainter::setCrosshair(bool c) {
    m_crosshair = c;
    emit crosshairChanged();
    update();
}

void KLinePainter::setCrosshairPos(QPointF p) {
    m_crosshairPos = p;
    emit crosshairChanged();
    update();
}

void KLinePainter::setData(const std::vector<KLineBar>& bars) {
    m_bars = bars;
    m_visibleCount = static_cast<int>(bars.size());
    m_scrollOffset = 0;
    m_autoScroll = true;
    update();
}

void KLinePainter::setMA(std::shared_ptr<MA> ma) { m_ma = ma; update(); }
void KLinePainter::setSubIndicator(std::shared_ptr<TechnicalIndicator> ind) { m_subIndicator = ind; update(); }
void KLinePainter::setVisibleCount(int c) { m_visibleCount = std::min(c, (int)m_bars.size()); update(); }

int KLinePainter::visibleStart() const {
    int count = visibleCount();
    if (m_autoScroll) {
        // Right-aligned: last bar at right edge
        return std::max(0, m_visibleCount - count);
    }
    int start = m_visibleCount - count + m_scrollOffset;
    if (start < 0) start = 0;
    if (start + count > m_visibleCount) start = m_visibleCount - count;
    if (start < 0) start = 0;
    return start;
}
int KLinePainter::visibleCount() const {
    int drawArea = static_cast<int>(width()) - 40;  // account for left price axis
    if (drawArea < 100) drawArea = 100;
    int maxFit = static_cast<int>(drawArea / (m_candleWidth + m_candleSpacing) + 1e-9);
    if (maxFit < 10) maxFit = 10;
    return std::min(m_visibleCount, maxFit);
}

void KLinePainter::wheelEvent(QWheelEvent* event) {
    double delta = event->angleDelta().y() / 120.0;
    setZoomLevel(m_zoom + delta * 0.15);
    event->accept();
}

void KLinePainter::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        setCrosshair(!m_crosshair);
        if (m_crosshair) setCrosshairPos(event->position());
    }
    event->accept();
}

void KLinePainter::mouseMoveEvent(QMouseEvent* event) {
    if (m_crosshair) {
        setCrosshairPos(event->position());
    } else if (m_dragging) {
        double dx = m_dragStart.x() - event->position().x();
        double step = std::max(1.0, m_candleWidth + m_candleSpacing);
        int barsMoved = (int)(dx / step);
        setScrollOffset(m_dragStartOffset + barsMoved);
    }
    m_lastMousePos = event->position();
    event->accept();
}

void KLinePainter::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && !m_crosshair) {
        // Start drag for panning
        m_dragging = true;
        m_dragStart = event->position();
        m_dragStartOffset = m_scrollOffset;
    }
    event->accept();
}

void KLinePainter::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && m_dragging) {
        m_dragging = false;
        // If dragged far enough, stay; otherwise it was a click
        double dx = event->position().x() - m_dragStart.x();
        if (std::abs(dx) < 3) {
            // It was just a click, not a drag - restore
            setScrollOffset(m_dragStartOffset);
            m_autoScroll = true;
        }
    }
    event->accept();
}

void KLinePainter::hoverMoveEvent(QHoverEvent* event) {
    if (m_crosshair) {
        setCrosshairPos(event->position());
    }
    m_lastMousePos = event->position();
}

double KLinePainter::toScreenY(double price, const QRect& rect) const {
    if (m_priceMax <= m_priceMin) return rect.center().y();
    return rect.bottom() - (price - m_priceMin) / (m_priceMax - m_priceMin) * rect.height();
}

double KLinePainter::fromScreenY(double screenY, const QRect& rect) const {
    if (rect.height() <= 0) return 0;
    return m_priceMin + (rect.bottom() - screenY) / rect.height() * (m_priceMax - m_priceMin);
}

double KLinePainter::priceAtY(double y) const {
    return fromScreenY(y, QRect(0, 0, (int)width(), (int)(height() * 0.6)));
}

void KLinePainter::autoFitViewport(const QRect& rect) {
    int start = visibleStart();
    int count = visibleStart() + visibleCount();
    if (start >= (int)m_bars.size() || count <= start) { m_priceMin = 0; m_priceMax = 100; return; }
    m_priceMin = m_bars[start].low;
    m_priceMax = m_bars[start].high;
    for (int i = start; i < std::min(count, (int)m_bars.size()); ++i) {
        m_priceMin = std::min(m_priceMin, m_bars[i].low);
        m_priceMax = std::max(m_priceMax, m_bars[i].high);
    }
    double pad = (m_priceMax - m_priceMin) * 0.05;
    if (pad < 0.01) pad = m_priceMax * 0.01;
    m_priceMin -= pad;
    m_priceMax += pad;
}

void KLinePainter::paint(QPainter* p) {
    int w = (int)width(), h = (int)height();
    p->fillRect(QRect(0, 0, w, h), QColor(26, 26, 32));

    if (m_bars.empty()) return;

    int mainH = (int)(h * 0.62);
    int volH = m_showVolume ? (int)(h * 0.20) : 0;
    int indH = m_showIndicator ? h - mainH - volH : 0;

    QRect mainRect(40, 0, w - 40, mainH);
    autoFitViewport(mainRect);
    paintCandles(p, mainRect);
    paintTradeMarkers(p, mainRect);
    paintMA(p, mainRect);
    paintPriceAxis(p, mainRect);
    paintStartMarker(p, mainRect);

    if (m_showVolume) paintVolume(p, QRect(40, mainH, w - 40, volH));
    if (m_showIndicator) paintIndicator(p, QRect(40, mainH + volH, w - 40, indH));

    // Divider lines between panels
    QPen divPen(QColor(60, 60, 75), 1, Qt::SolidLine);
    p->setPen(divPen);
    if (m_showVolume)
        p->drawLine(40, mainH, w, mainH);
    if (m_showIndicator)
        p->drawLine(40, mainH + volH, w, mainH + volH);

    if (m_crosshair) paintCrosshair(p, mainRect, QRect(40, mainH, w - 40, volH), QRect(40, mainH + volH, w - 40, indH));
}

void KLinePainter::paintCandles(QPainter* p, const QRect& rect) {
    int start = visibleStart();
    int count = std::min(visibleCount(), (int)m_bars.size() - start);
    double cw = m_candleWidth;
    double gap = m_candleSpacing;
    double step = cw + gap;

    for (int i = 0; i < count; ++i) {
        int idx = start + i;
        const auto& bar = m_bars[idx];
        double x = rect.left() + i * step + gap;
        if (x + cw > rect.right() + 0.5) break;

        bool up = bar.close >= bar.open;
        QColor color = up ? m_upColor : m_downColor;
        double oy = toScreenY(bar.open, rect);
        double cy = toScreenY(bar.close, rect);
        double hy = toScreenY(bar.high, rect);
        double ly = toScreenY(bar.low, rect);

        // Wick
        p->setPen(QPen(color, 1));
        p->drawLine(QPointF(x + cw / 2, hy), QPointF(x + cw / 2, ly));

        // Body
        double top = std::min(oy, cy), bot = std::max(oy, cy);
        double bh = std::max(1.0, bot - top);
        p->setBrush(color);
        p->setPen(Qt::NoPen);
        p->drawRect(QRectF(x, top, cw, bh));
    }
}

void KLinePainter::addTradeMarker(int barIndex, bool isBuy) {
    m_tradeMarkers.push_back({barIndex, isBuy});
    update();
}

void KLinePainter::clearTradeMarkers() {
    m_tradeMarkers.clear();
    update();
}

void KLinePainter::paintTradeMarkers(QPainter* p, const QRect& rect) {
    if (m_tradeMarkers.empty() || m_bars.empty()) return;
    int start = visibleStart();
    int count = std::min(visibleCount(), (int)m_bars.size() - start);
    double step = m_candleWidth + m_candleSpacing;

    for (const auto& marker : m_tradeMarkers) {
        int barIdx = marker.first;
        bool isBuy = marker.second;
        if (barIdx < start || barIdx >= start + count) continue;
        if (barIdx >= (int)m_bars.size()) continue;

        int i = barIdx - start;
        double cx = rect.left() + i * step + m_candleWidth / 2;
        const auto& bar = m_bars[barIdx];

        p->setPen(Qt::NoPen);
        if (isBuy) {
            // Up triangle AT the candle's LOW, red
            p->setBrush(QColor(255, 50, 50, 220));
            double py = toScreenY(bar.low, rect);
            double bx = cx - 5;
            double by = py + 8;
            QPolygonF tri;
            tri << QPointF(bx, by) << QPointF(bx + 10, by) << QPointF(cx, by - 7);
            p->drawPolygon(tri);
        } else {
            // Down triangle AT the candle's HIGH, green
            p->setBrush(QColor(50, 255, 50, 220));
            double py = toScreenY(bar.high, rect);
            double bx = cx - 5;
            double by = py - 8;
            QPolygonF tri;
            tri << QPointF(bx, by) << QPointF(bx + 10, by) << QPointF(cx, by + 7);
            p->drawPolygon(tri);
        }
    }
}

void KLinePainter::paintMA(QPainter* p, const QRect& rect) {
    if (!m_ma || m_bars.empty()) return;
    auto output = m_ma->compute(m_bars);
    int start = visibleStart();
    int count = std::min(visibleCount(), (int)m_bars.size() - start);
    double step = m_candleWidth + m_candleSpacing;

    QColor colors[] = {
        QColor(220, 220, 220), QColor(220, 220, 0), QColor(220, 0, 220),
        QColor(0, 220, 220), QColor(0, 120, 255), QColor(160, 160, 160),
        QColor(255, 160, 0)
    };

    p->setRenderHint(QPainter::Antialiasing, false);
    for (size_t li = 0; li < output.lines.size(); ++li) {
        const auto& line = output.lines[li];
        QPen pen(colors[li % 7], 1.0);
        pen.setStyle(Qt::SolidLine);
        p->setPen(pen);

        QVector<QPointF> points;
        for (int i = 0; i < count; ++i) {
            int idx = start + i;
            if (idx >= (int)line.values.size()) break;
            if (!std::isnan(line.values[idx])) {
                double x = rect.left() + i * step + m_candleWidth / 2;
                double y = toScreenY(line.values[idx], rect);
                points.append(QPointF(x, y));
            } else if (!points.isEmpty()) {
                if (points.size() >= 2) p->drawPolyline(points.data(), points.size());
                points.clear();
            }
        }
        if (points.size() >= 2) p->drawPolyline(points.data(), points.size());
    }
    p->setRenderHint(QPainter::Antialiasing, true);
}

void KLinePainter::paintVolume(QPainter* p, const QRect& rect) {
    if (m_bars.empty()) return;
    int start = visibleStart();
    int count = std::min(visibleCount(), (int)m_bars.size() - start);
    double cw = m_candleWidth, step = cw + m_candleSpacing;

    double maxVol = 0;
    for (int i = 0; i < count; ++i)
        maxVol = std::max(maxVol, m_bars[start + i].volume);
    if (maxVol <= 0) maxVol = 1;

    // Volume bars
    for (int i = 0; i < count; ++i) {
        int idx = start + i;
        const auto& bar = m_bars[idx];
        double x = rect.left() + i * step + m_candleSpacing;
        if (x + cw > rect.right() + 0.5) break;
        bool up = bar.close >= bar.open;
        QColor color = up ? m_upColor : m_downColor;
        color.setAlpha(120);
        double vh = (bar.volume / maxVol) * rect.height();
        p->setBrush(color);
        p->setPen(Qt::NoPen);
        p->drawRect(QRectF(x, rect.bottom() - vh, cw, vh));
    }

    // Volume MA5 (yellow) and MA20 (white)
    QColor ma5Color(200, 200, 0), ma20Color(200, 200, 200);
    double ma5_val = 0, ma20_val = 0;
    int endIdx = start + count - 1;
    if (endIdx >= 4) {
        double sum5 = 0;
        for (int t = endIdx - 4; t <= endIdx; ++t) sum5 += m_bars[t].volume;
        ma5_val = sum5 / 5.0;
    }
    if (endIdx >= 19) {
        double sum20 = 0;
        for (int t = endIdx - 19; t <= endIdx; ++t) sum20 += m_bars[t].volume;
        ma20_val = sum20 / 20.0;
    }

    // Draw volume MA line helper
    auto drawVMA = [&](int period, QColor color, double /*currentVal*/) {
        p->setPen(QPen(color, 1, Qt::SolidLine));
        QVector<QPointF> pts;
        for (int i = 0; i < count; ++i) {
            int idx = start + i;
            if (idx < period - 1) continue;
            double sum = 0;
            for (int t = idx - period + 1; t <= idx; ++t) sum += m_bars[t].volume;
            double avg = sum / period;
            double x = rect.left() + i * step + cw / 2;
            double y = rect.bottom() - (avg / maxVol) * rect.height();
            pts.append(QPointF(x, y));
        }
        if (pts.size() >= 2) p->drawPolyline(pts.data(), pts.size());
    };

    drawVMA(5, ma5Color, ma5_val);
    drawVMA(20, ma20Color, ma20_val);

    // Labels in top-left of volume panel
    p->setPen(QColor(200, 200, 200));
    QFont font;
    font.setPixelSize(10);
    p->setFont(font);
    p->drawText(static_cast<int>(rect.left() + 4), static_cast<int>(rect.top() + 12),
                QString("VOL5:%1 VOL20:%2").arg(ma5_val, 0, 'f', 0).arg(ma20_val, 0, 'f', 0));
}

void KLinePainter::paintIndicator(QPainter* p, const QRect& rect) {
    if (!m_subIndicator || m_bars.empty()) return;
    p->save();
    p->setClipRect(rect);
    p->setRenderHint(QPainter::Antialiasing, false);
    int start = visibleStart();
    int count = std::min(visibleCount(), (int)m_bars.size() - start);
    double step = m_candleWidth + m_candleSpacing;

    auto output = m_subIndicator->compute(m_bars);
    double yMin = output.yMin, yMax = output.yMax;
    bool rangeInitialized = yMin < yMax;
    if (!rangeInitialized) {
        yMin = 1e9;
        yMax = -1e9;
    }

    for (const auto& line : output.lines) {
        for (int i = 0; i < count; ++i) {
            int idx = start + i;
            if (idx < (int)line.values.size() && !std::isnan(line.values[idx])) {
                yMin = std::min(yMin, line.values[idx]);
                yMax = std::max(yMax, line.values[idx]);
            }
        }
    }

    for (int i = 0; i < count; ++i) {
        int idx = start + i;
        if (idx < (int)output.histogram.size() && !std::isnan(output.histogram[idx])) {
            yMin = std::min(yMin, output.histogram[idx]);
            yMax = std::max(yMax, output.histogram[idx]);
        }
    }

    if (yMin >= yMax) { yMin = -1; yMax = 1; }

    // When histogram crosses zero, make the Y range symmetric so the zero
    // line stays centered, preventing one polarity from dominating the view.
    if (!output.histogram.empty() && yMin < 0 && yMax > 0) {
        double m = std::max(std::abs(yMin), std::abs(yMax));
        yMin = -m;
        yMax = m;
    }

    double pad = (yMax - yMin) * 0.1;
    yMin -= pad;
    yMax += pad;

    auto toY = [&](double v) {
        return rect.bottom() - (v - yMin) / (yMax - yMin) * rect.height();
    };

    // Lines
    for (const auto& line : output.lines) {
        p->setPen(QPen(line.color, line.lineWidth, Qt::SolidLine));
        QVector<QPointF> pts;
        for (int i = 0; i < count; ++i) {
            int idx = start + i;
            if (idx >= (int)line.values.size()) break;
            if (!std::isnan(line.values[idx])) {
                double x = rect.left() + i * step + m_candleWidth / 2;
                double y = toY(line.values[idx]);
                pts.append(QPointF(x, y));
            } else if (!pts.isEmpty()) {
                if (pts.size() >= 2) p->drawPolyline(pts.data(), pts.size());
                pts.clear();
            }
        }
        if (pts.size() >= 2) p->drawPolyline(pts.data(), pts.size());
    }

    // Histogram
    if (!output.histogram.empty()) {
        double zeroY = toY(0);
        for (int i = 0; i < count; ++i) {
            int idx = start + i;
            if (idx >= (int)output.histogram.size()) break;
            double v = output.histogram[idx];
            if (std::isnan(v)) continue;
            double x = rect.left() + i * step + m_candleSpacing;
            double y = toY(v);
            p->setBrush(v >= 0 ? m_upColor : m_downColor);
            p->setPen(Qt::NoPen);
            p->drawRect(QRectF(x, std::min(zeroY, y), m_candleWidth * 0.6, std::abs(y - zeroY)));
        }
    }

    // Zero line + label
    p->setPen(QPen(QColor(70, 70, 70), 1, Qt::DashLine));
    double zy = toY(0);
    p->drawLine(QPointF(rect.left(), zy), QPointF(rect.right(), zy));
    QFont f;
    f.setPixelSize(10);
    p->setFont(f);
    p->setPen(QColor(160, 160, 160));
    p->drawText(static_cast<int>(rect.left() + 4), static_cast<int>(rect.top() + 12),
                m_subIndicator->name());
    p->setRenderHint(QPainter::Antialiasing, true);
    paintIndicatorValues(p, rect);
    p->restore();
}

void KLinePainter::paintIndicatorValues(QPainter* p, const QRect& rect) {
    if (!m_subIndicator || m_bars.empty()) return;
    auto output = m_subIndicator->compute(m_bars);
    int start = visibleStart();
    int count = std::min(visibleCount(), (int)m_bars.size() - start);
    int lastIdx = start + count - 1;
    if (lastIdx < 0 || lastIdx >= (int)m_bars.size()) return;

    QFont f;
    f.setPixelSize(10);
    f.setStyleHint(QFont::Monospace);
    p->setFont(f);
    p->setPen(QColor(170, 170, 170));

    QStringList parts;
    for (const auto& line : output.lines) {
        if (lastIdx < (int)line.values.size() && !std::isnan(line.values[lastIdx])) {
            parts.append(QString("%1:%2").arg(line.label).arg(line.values[lastIdx], 0, 'f', 2));
        }
    }
    p->drawText(static_cast<int>(rect.left() + 4), static_cast<int>(rect.top() + 22), parts.join("  "));
}

void KLinePainter::paintPriceAxis(QPainter* p, const QRect& rect) {
    // Left price axis
    p->setPen(QColor(120, 120, 120));
    QFont f;
    f.setPixelSize(9);
    p->setFont(f);
    int ticks = 5;
    for (int i = 0; i <= ticks; ++i) {
        double price = m_priceMin + (m_priceMax - m_priceMin) * (ticks - i) / ticks;
        double y = toScreenY(price, rect);
        p->drawText(2, static_cast<int>(y) + 4, QString::number(price, 'f', 2));
    }
    // Left border
    p->setPen(QPen(QColor(60, 60, 70), 1));
    p->drawLine(rect.left(), rect.top(), rect.left(), rect.bottom());
}

void KLinePainter::paintStartMarker(QPainter* p, const QRect& rect) {
    if (m_trainingStartBar < 0 || m_trainingStartBar >= (int)m_bars.size()) return;
    int start = visibleStart();
    int count = visibleCount();
    int idx = m_trainingStartBar;
    if (idx < start || idx >= start + count) return;

    double step = m_candleWidth + m_candleSpacing;
    double x = rect.left() + (idx - start) * step + m_candleWidth / 2;

    QPen pen(QColor(255, 200, 50, 180), 2, Qt::DashLine);
    p->setPen(pen);
    p->drawLine(QPointF(x, rect.top()), QPointF(x, rect.bottom()));

    // Small label
    QFont f; f.setPixelSize(9); p->setFont(f);
    p->setPen(QColor(255, 200, 50));
    p->drawText(QPointF(x + 3, rect.top() + 12), "START");
}

void KLinePainter::paintCrosshair(QPainter* p, const QRect& mainRect,
                                   const QRect& volRect, const QRect& indRect) {
    p->setPen(QPen(QColor(180, 180, 180, 120), 1, Qt::DashLine));
    double x = m_crosshairPos.x();
    double y = m_crosshairPos.y();

    // Vertical line through all panels
    p->drawLine(QPointF(x, mainRect.top()), QPointF(x, mainRect.bottom()));
    if (m_showVolume) p->drawLine(QPointF(x, volRect.top()), QPointF(x, volRect.bottom()));
    if (m_showIndicator) p->drawLine(QPointF(x, indRect.top()), QPointF(x, indRect.bottom()));

    // Horizontal line on main chart
    p->drawLine(QPointF(mainRect.left(), y), QPointF(mainRect.right(), y));

    // Price label at left intersection
    double price = fromScreenY(y, mainRect);
    QFont f;
    f.setPixelSize(11);
    f.setBold(true);
    p->setFont(f);
    QString priceStr = QString::number(price, 'f', 2);
    QFontMetrics fm(f);
    int tw = fm.horizontalAdvance(priceStr);
    p->setPen(Qt::NoPen);
    p->setBrush(QColor(40, 40, 50, 220));
    p->drawRoundedRect(QRectF(0, y - 8, tw + 8, 16), 3, 3);
    p->setPen(QColor(255, 255, 200));
    p->drawText(4, static_cast<int>(y) + 4, priceStr);
}
