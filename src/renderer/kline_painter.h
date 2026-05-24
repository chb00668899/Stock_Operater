#pragma once
#include "data/kline_bar.h"
#include "indicator/indicator_base.h"
#include "indicator/ma.h"
#include <QQuickPaintedItem>
#include <QPainter>
#include <memory>
#include <vector>

class KLinePainter : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QColor upColor READ upColor WRITE setUpColor)
    Q_PROPERTY(QColor downColor READ downColor WRITE setDownColor)

public:
    explicit KLinePainter(QQuickItem* parent = nullptr);

    void setData(const std::vector<KLineBar>& bars);
    void setMA(std::shared_ptr<MA> ma);
    void setSubIndicator(std::shared_ptr<TechnicalIndicator> indicator);
    void setShowVolume(bool visible);
    void setShowIndicator(bool visible);
    void setBlindMode(bool blind);

    QColor upColor() const { return m_upColor; }
    QColor downColor() const { return m_downColor; }
    void setUpColor(QColor c) { m_upColor = c; update(); }
    void setDownColor(QColor c) { m_downColor = c; update(); }

    Q_INVOKABLE void setVisibleCount(int count);

protected:
    void paint(QPainter* painter) override;

private:
    std::vector<KLineBar> m_bars;
    std::shared_ptr<MA> m_ma;
    std::shared_ptr<TechnicalIndicator> m_subIndicator;
    bool m_showVolume = true;
    bool m_showIndicator = true;
    bool m_blindMode = true;
    int m_visibleCount = 0;
    QColor m_upColor = QColor(255, 50, 50);
    QColor m_downColor = QColor(50, 200, 50);

    double m_priceMin = 0.0;
    double m_priceMax = 100.0;
    double m_candleWidth = 8.0;

    void paintCandles(QPainter* p, const QRect& rect);
    void paintMA(QPainter* p, const QRect& rect,
                  double priceMin, double priceMax);
    void paintVolume(QPainter* p, const QRect& rect);
    void paintIndicator(QPainter* p, const QRect& rect);
    void autoFitViewport(const QRect& rect);
    double toScreenY(double price, double priceMin, double priceMax,
                     double top, double bottom) const;
};
