#include "ProgressRing.h"

#include <QConicalGradient>
#include <QPainter>
#include <QPen>

namespace lumina {

ProgressRing::ProgressRing(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
}

void ProgressRing::setProgress(qreal value) {
    m_progress = qBound(0.0, value, 1.0);
    update();
}

void ProgressRing::setColors(const QColor& track, const QColor& arc, const QColor& text, const QColor& subtext) {
    m_trackColor = track;
    m_arcColor = arc;
    m_textColor = text;
    m_subtextColor = subtext.isValid() ? subtext : text;
    update();
}

void ProgressRing::setStrokeWidth(qreal width) {
    m_strokeWidth = width;
    update();
}

void ProgressRing::setCenterText(const QString& primary, const QString& secondary) {
    m_primaryText = primary;
    m_secondaryText = secondary;
    update();
}

void ProgressRing::setTextSizes(int primaryPx, int secondaryPx) {
    m_primaryPx = primaryPx;
    m_secondaryPx = secondaryPx;
    update();
}

void ProgressRing::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal side = qMin(width(), height());
    const qreal pad = m_strokeWidth * 0.5 + 2.0;
    const QRectF arcRect((width() - side) * 0.5 + pad,
                         (height() - side) * 0.5 + pad,
                         side - pad * 2.0,
                         side - pad * 2.0);

    // Track circle
    QPen trackPen(m_trackColor, m_strokeWidth, Qt::SolidLine, Qt::RoundCap);
    p.setPen(trackPen);
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(arcRect);

    // Progress arc
    if (m_progress > 0.001) {
        QPen arcPen(m_arcColor, m_strokeWidth, Qt::SolidLine, Qt::RoundCap);
        p.setPen(arcPen);
        const int startAngle = 90 * 16;
        const int spanAngle = -qRound(m_progress * 360.0 * 16.0);
        p.drawArc(arcRect, startAngle, spanAngle);
    }

    // Center text
    if (!m_primaryText.isEmpty()) {
        QFont pf = font();
        pf.setPixelSize(m_primaryPx);
        pf.setWeight(QFont::DemiBold);
        p.setFont(pf);
        p.setPen(m_textColor);

        if (m_secondaryText.isEmpty()) {
            p.drawText(rect(), Qt::AlignCenter, m_primaryText);
        } else {
            QRectF topRect = rect();
            topRect.setHeight(height() * 0.56);
            p.drawText(topRect, Qt::AlignHCenter | Qt::AlignBottom, m_primaryText);

            QFont sf = font();
            sf.setPixelSize(m_secondaryPx);
            sf.setWeight(QFont::Normal);
            p.setFont(sf);
            p.setPen(m_subtextColor);
            QRectF botRect = rect();
            botRect.setTop(height() * 0.59);
            p.drawText(botRect, Qt::AlignHCenter | Qt::AlignTop, m_secondaryText);
        }
    }
}

} // namespace lumina
