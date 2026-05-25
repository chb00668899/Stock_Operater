#pragma once
#include "data/kline_bar.h"
#include "indicator/indicator_base.h"
#include "indicator/ma.h"
#include <QQuickPaintedItem>
#include <QPainter>
#include <QHoverEvent>
#include <memory>
#include <vector>

class KLinePainter : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QColor upColor READ upColor WRITE setUpColor)
    Q_PROPERTY(QColor downColor READ downColor WRITE setDownColor)
    Q_PROPERTY(double zoomLevel READ zoomLevel WRITE setZoomLevel NOTIFY zoomChanged)
    Q_PROPERTY(int scrollOffset READ scrollOffset WRITE setScrollOffset NOTIFY scrollChanged)
    Q_PROPERTY(bool crosshair READ crosshair WRITE setCrosshair NOTIFY crosshairChanged)
    Q_PROPERTY(QPointF crosshairPos READ crosshairPos WRITE setCrosshairPos NOTIFY crosshairChanged)

public:
    explicit KLinePainter(QQuickItem* parent = nullptr);

    void setData(const std::vector<KLineBar>& bars);
    void setMA(std::shared_ptr<MA> ma);
    void setSubIndicator(std::shared_ptr<TechnicalIndicator> indicator);
    void setShowVolume(bool v) { m_showVolume = v; update(); }
    void setShowIndicator(bool v) { m_showIndicator = v; update(); }
    void setBlindMode(bool v) { m_blindMode = v; update(); }
    void setTrainingStartBar(int i) { m_trainingStartBar = i; update(); }
    void addTradeMarker(int barIndex, bool isBuy);
    void clearTradeMarkers();

    QColor upColor() const { return m_upColor; }
    QColor downColor() const { return m_downColor; }
    void setUpColor(QColor c) { m_upColor = c; update(); }
    void setDownColor(QColor c) { m_downColor = c; update(); }

    double zoomLevel() const { return m_zoom; }
    void setZoomLevel(double z);
    int scrollOffset() const { return m_scrollOffset; }
    void setScrollOffset(int o);
    bool crosshair() const { return m_crosshair; }
    void setCrosshair(bool c);
    QPointF crosshairPos() const { return m_crosshairPos; }
    void setCrosshairPos(QPointF p);

    Q_INVOKABLE void setVisibleCount(int count);

    // Get current price at crosshair position
    Q_INVOKABLE double priceAtY(double y) const;

signals:
    void zoomChanged();
    void scrollChanged();
    void crosshairChanged();

protected:
    void paint(QPainter* painter) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void hoverMoveEvent(QHoverEvent* event) override;

private:
    std::vector<KLineBar> m_bars;
    std::shared_ptr<MA> m_ma;
    std::shared_ptr<TechnicalIndicator> m_subIndicator;
    bool m_showVolume = true;
    bool m_showIndicator = true;
    bool m_blindMode = true;
    int m_visibleCount = 0;
    QColor m_upColor{200, 50, 50};
    QColor m_downColor{50, 200, 50};
    double m_zoom = 1.0;
    int m_scrollOffset = 0;
    bool m_crosshair = false;
    QPointF m_crosshairPos;
    QPointF m_lastMousePos;
    std::vector<std::pair<int, bool>> m_tradeMarkers;
    int m_trainingStartBar = -1;
    bool m_autoScroll = true;
    bool m_dragging = false;
    QPointF m_dragStart;
    int m_dragStartOffset = 0;

    double m_priceMin = 0, m_priceMax = 100;
    double m_candleWidth = 6;
    double m_candleSpacing = 1;

    void paintCandles(QPainter* p, const QRect& rect);
    void paintTradeMarkers(QPainter* p, const QRect& rect);
    void paintMA(QPainter* p, const QRect& rect);
    void paintVolume(QPainter* p, const QRect& rect);
    void paintIndicator(QPainter* p, const QRect& rect);
    void paintIndicatorValues(QPainter* p, const QRect& rect);
    void paintPriceAxis(QPainter* p, const QRect& rect);
    void paintCrosshair(QPainter* p, const QRect& mainRect, const QRect& volRect, const QRect& indRect);
    void paintStartMarker(QPainter* p, const QRect& rect);
    void autoFitViewport(const QRect& rect);
    double toScreenY(double price, const QRect& rect) const;
    double fromScreenY(double screenY, const QRect& rect) const;
    int visibleStart() const;
    int visibleCount() const;
};
