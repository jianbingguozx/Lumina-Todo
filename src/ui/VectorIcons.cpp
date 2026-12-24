#include "VectorIcons.h"

#include <QLinearGradient>
#include <QPainterPath>
#include <QtMath>

namespace lumina {

namespace {
constexpr qreal kPi = 3.14159265358979323846;
constexpr qreal kHalfPi = 1.57079632679489661923;
} // namespace

void VectorIcons::paint(QPainter& p, IconKind kind, const QRectF& rect, const QColor& color, qreal strokeWidth) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    // Normalize into a 24x24 coordinate system centered in rect
    const qreal side = qMin(rect.width(), rect.height());
    const qreal scale = side / 24.0;
    p.translate(rect.center().x() - side * 0.5, rect.center().y() - side * 0.5);
    p.scale(scale, scale);

    QPen pen(color, strokeWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (kind) {
        case IconKind::Today:
        case IconKind::Sun: {
            p.drawEllipse(QPointF(12, 12), 4.2, 4.2);
            for (int i = 0; i < 8; ++i) {
                const qreal ang = i * kPi / 4.0;
                const QPointF p1(12 + 7.2 * qCos(ang), 12 + 7.2 * qSin(ang));
                const QPointF p2(12 + 9.4 * qCos(ang), 12 + 9.4 * qSin(ang));
                p.drawLine(p1, p2);
            }
            break;
        }
        case IconKind::Moon: {
            QPainterPath path;
            path.moveTo(19.2, 14.8);
            path.arcTo(QRectF(4.5, 4.5, 15.0, 15.0), -25, -245);
            path.cubicTo(8.5, 10.2, 13.8, 15.5, 19.2, 14.8);
            p.drawPath(path);
            break;
        }
        case IconKind::Inbox: {
            QPainterPath box;
            box.addRoundedRect(QRectF(3.5, 4.5, 17.0, 15.0), 3.0, 3.0);
            p.drawPath(box);
            QPainterPath tray;
            tray.moveTo(3.5, 13.5);
            tray.lineTo(8.2, 13.5);
            tray.lineTo(9.8, 15.8);
            tray.lineTo(14.2, 15.8);
            tray.lineTo(15.8, 13.5);
            tray.lineTo(20.5, 13.5);
            p.drawPath(tray);
            break;
        }
        case IconKind::Upcoming:
        case IconKind::Calendar: {
            p.drawRoundedRect(QRectF(3.5, 5.0, 17.0, 15.5), 2.8, 2.8);
            p.drawLine(QPointF(3.5, 9.8), QPointF(20.5, 9.8));
            p.drawLine(QPointF(8.0, 3.2), QPointF(8.0, 6.4));
            p.drawLine(QPointF(16.0, 3.2), QPointF(16.0, 6.4));
            if (kind == IconKind::Calendar) {
                p.setBrush(color);
                p.setPen(Qt::NoPen);
                p.drawEllipse(QPointF(8.2, 13.4), 1.15, 1.15);
                p.drawEllipse(QPointF(12.0, 13.4), 1.15, 1.15);
                p.drawEllipse(QPointF(15.8, 13.4), 1.15, 1.15);
                p.drawEllipse(QPointF(8.2, 16.9), 1.15, 1.15);
                p.drawEllipse(QPointF(12.0, 16.9), 1.15, 1.15);
            } else {
                p.drawLine(QPointF(7.5, 13.8), QPointF(16.5, 13.8));
                p.drawLine(QPointF(7.5, 17.0), QPointF(13.0, 17.0));
            }
            break;
        }
        case IconKind::Star:
        case IconKind::StarFilled: {
            QPolygonF poly;
            for (int i = 0; i < 10; ++i) {
                const qreal r = (i % 2 == 0) ? 9.0 : 4.1;
                const qreal ang = -kHalfPi + i * kPi / 5.0;
                poly << QPointF(12.0 + r * qCos(ang), 12.2 + r * qSin(ang));
            }
            if (kind == IconKind::StarFilled) {
                p.setBrush(color);
            }
            p.drawPolygon(poly);
            break;
        }
        case IconKind::AllTasks: {
            QPainterPath top;
            top.moveTo(12, 4.2);
            top.lineTo(20.2, 8.4);
            top.lineTo(12, 12.6);
            top.lineTo(3.8, 8.4);
            top.closeSubpath();
            p.drawPath(top);

            QPainterPath mid;
            mid.moveTo(4.2, 12.6);
            mid.lineTo(12, 16.5);
            mid.lineTo(19.8, 12.6);
            p.drawPath(mid);

            QPainterPath bot;
            bot.moveTo(4.2, 16.4);
            bot.lineTo(12, 20.3);
            bot.lineTo(19.8, 16.4);
            p.drawPath(bot);
            break;
        }
        case IconKind::Focus:
        case IconKind::Clock: {
            p.drawEllipse(QPointF(12, 12.5), 8.2, 8.2);
            p.drawLine(QPointF(12, 8.0), QPointF(12, 12.6));
            p.drawLine(QPointF(12, 12.6), QPointF(15.4, 14.5));
            if (kind == IconKind::Focus) {
                p.drawLine(QPointF(9.5, 2.6), QPointF(14.5, 2.6));
            }
            break;
        }
        case IconKind::Completed: {
            p.drawEllipse(QPointF(12, 12), 8.5, 8.5);
            QPainterPath chk;
            chk.moveTo(8.3, 12.2);
            chk.lineTo(10.9, 14.8);
            chk.lineTo(16.0, 9.4);
            p.drawPath(chk);
            break;
        }
        case IconKind::Check: {
            QPainterPath chk;
            chk.moveTo(5.5, 12.4);
            chk.lineTo(10.0, 16.9);
            chk.lineTo(18.8, 7.6);
            p.drawPath(chk);
            break;
        }
        case IconKind::Search: {
            p.drawEllipse(QPointF(10.8, 10.8), 6.2, 6.2);
            p.drawLine(QPointF(15.4, 15.4), QPointF(19.8, 19.8));
            break;
        }
        case IconKind::Plus: {
            p.drawLine(QPointF(12, 5.2), QPointF(12, 18.8));
            p.drawLine(QPointF(5.2, 12), QPointF(18.8, 12));
            break;
        }
        case IconKind::Close: {
            p.drawLine(QPointF(6.5, 6.5), QPointF(17.5, 17.5));
            p.drawLine(QPointF(17.5, 6.5), QPointF(6.5, 17.5));
            break;
        }
        case IconKind::Trash: {
            p.drawLine(QPointF(4.5, 6.8), QPointF(19.5, 6.8));
            p.drawRoundedRect(QRectF(9.2, 3.8, 5.6, 3.0), 1.2, 1.2);
            QPainterPath body;
            body.moveTo(6.5, 6.8);
            body.lineTo(7.5, 19.2);
            body.quadTo(7.6, 20.5, 9.0, 20.5);
            body.lineTo(15.0, 20.5);
            body.quadTo(16.4, 20.5, 16.5, 19.2);
            body.lineTo(17.5, 6.8);
            p.drawPath(body);
            p.drawLine(QPointF(10.2, 10.6), QPointF(10.2, 16.8));
            p.drawLine(QPointF(13.8, 10.6), QPointF(13.8, 16.8));
            break;
        }
        case IconKind::Flag: {
            p.drawLine(QPointF(6.0, 4.2), QPointF(6.0, 20.2));
            QPainterPath f;
            f.moveTo(6.0, 5.0);
            f.lineTo(18.2, 5.0);
            f.lineTo(15.6, 9.4);
            f.lineTo(18.2, 13.8);
            f.lineTo(6.0, 13.8);
            p.drawPath(f);
            break;
        }
        case IconKind::Repeat: {
            QPainterPath top;
            top.moveTo(17.5, 4.2);
            top.lineTo(20.2, 6.8);
            top.lineTo(17.5, 9.4);
            p.drawPath(top);
            QPainterPath arc1;
            arc1.moveTo(4.5, 11.2);
            arc1.lineTo(4.5, 9.2);
            arc1.quadTo(4.5, 6.8, 7.2, 6.8);
            arc1.lineTo(20.0, 6.8);
            p.drawPath(arc1);

            QPainterPath bot;
            bot.moveTo(6.5, 19.8);
            bot.lineTo(3.8, 17.2);
            bot.lineTo(6.5, 14.6);
            p.drawPath(bot);
            QPainterPath arc2;
            arc2.moveTo(19.5, 12.8);
            arc2.lineTo(19.5, 14.8);
            arc2.quadTo(19.5, 17.2, 16.8, 17.2);
            arc2.lineTo(4.0, 17.2);
            p.drawPath(arc2);
            break;
        }
        case IconKind::Bell: {
            QPainterPath b;
            b.moveTo(6.2, 15.5);
            b.lineTo(6.2, 10.5);
            b.arcTo(QRectF(6.2, 4.7, 11.6, 11.6), 180, -180);
            b.lineTo(17.8, 15.5);
            b.lineTo(19.6, 17.6);
            b.lineTo(4.4, 17.6);
            b.closeSubpath();
            p.drawPath(b);
            p.drawArc(QRectF(9.6, 17.6, 4.8, 3.0), 180 * 16, 180 * 16);
            break;
        }
        case IconKind::Tag: {
            QPainterPath tag;
            tag.moveTo(4.2, 4.2);
            tag.lineTo(11.6, 4.2);
            tag.lineTo(19.6, 12.2);
            tag.quadTo(20.6, 13.2, 19.6, 14.2);
            tag.lineTo(14.2, 19.6);
            tag.quadTo(13.2, 20.6, 12.2, 19.6);
            tag.lineTo(4.2, 11.6);
            tag.closeSubpath();
            p.drawPath(tag);
            p.setBrush(color);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(8.3, 8.3), 1.3, 1.3);
            break;
        }
        case IconKind::Subtask: {
            p.drawLine(QPointF(5.5, 6.5), QPointF(18.5, 6.5));
            p.drawLine(QPointF(9.5, 12.0), QPointF(18.5, 12.0));
            p.drawLine(QPointF(9.5, 17.5), QPointF(16.5, 17.5));
            p.setBrush(color);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(6.2, 12.0), 1.3, 1.3);
            p.drawEllipse(QPointF(6.2, 17.5), 1.3, 1.3);
            break;
        }
        case IconKind::Sort: {
            p.drawLine(QPointF(4.2, 7.0), QPointF(19.8, 7.0));
            p.drawLine(QPointF(6.8, 12.0), QPointF(17.2, 12.0));
            p.drawLine(QPointF(9.6, 17.0), QPointF(14.4, 17.0));
            break;
        }
        case IconKind::Inspector: {
            p.drawRoundedRect(QRectF(3.5, 4.5, 17.0, 15.0), 2.8, 2.8);
            p.drawLine(QPointF(14.2, 4.5), QPointF(14.2, 19.5));
            break;
        }
        case IconKind::Export: {
            p.drawLine(QPointF(12.0, 14.5), QPointF(12.0, 4.5));
            p.drawLine(QPointF(8.2, 8.2), QPointF(12.0, 4.5));
            p.drawLine(QPointF(15.8, 8.2), QPointF(12.0, 4.5));
            QPainterPath base;
            base.moveTo(4.8, 14.2);
            base.lineTo(4.8, 18.0);
            base.quadTo(4.8, 19.6, 6.4, 19.6);
            base.lineTo(17.6, 19.6);
            base.quadTo(19.2, 19.6, 19.2, 18.0);
            base.lineTo(19.2, 14.2);
            p.drawPath(base);
            break;
        }
        case IconKind::Import: {
            p.drawLine(QPointF(12.0, 4.5), QPointF(12.0, 14.5));
            p.drawLine(QPointF(8.2, 10.8), QPointF(12.0, 14.5));
            p.drawLine(QPointF(15.8, 10.8), QPointF(12.0, 14.5));
            QPainterPath base;
            base.moveTo(4.8, 14.2);
            base.lineTo(4.8, 18.0);
            base.quadTo(4.8, 19.6, 6.4, 19.6);
            base.lineTo(17.6, 19.6);
            base.quadTo(19.2, 19.6, 19.2, 18.0);
            base.lineTo(19.2, 14.2);
            p.drawPath(base);
            break;
        }
        case IconKind::Play: {
            QPolygonF tri;
            tri << QPointF(7.5, 5.4) << QPointF(18.8, 12.0) << QPointF(7.5, 18.6);
            p.setBrush(color);
            p.drawPolygon(tri);
            break;
        }
        case IconKind::Pause: {
            p.setBrush(color);
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(QRectF(6.5, 5.2, 3.8, 13.6), 1.4, 1.4);
            p.drawRoundedRect(QRectF(13.7, 5.2, 3.8, 13.6), 1.4, 1.4);
            break;
        }
        case IconKind::Reset: {
            p.drawArc(QRectF(4.8, 4.8, 14.4, 14.4), 45 * 16, 285 * 16);
            p.drawLine(QPointF(16.6, 4.4), QPointF(17.5, 8.2));
            p.drawLine(QPointF(17.5, 8.2), QPointF(13.6, 8.4));
            break;
        }
        case IconKind::ChevronLeft: {
            p.drawLine(QPointF(14.5, 6.2), QPointF(8.8, 12.0));
            p.drawLine(QPointF(8.8, 12.0), QPointF(14.5, 17.8));
            break;
        }
        case IconKind::ChevronRight: {
            p.drawLine(QPointF(9.5, 6.2), QPointF(15.2, 12.0));
            p.drawLine(QPointF(15.2, 12.0), QPointF(9.5, 17.8));
            break;
        }
        case IconKind::ChevronDown: {
            p.drawLine(QPointF(6.2, 9.5), QPointF(12.0, 15.2));
            p.drawLine(QPointF(12.0, 15.2), QPointF(17.8, 9.5));
            break;
        }
        case IconKind::Edit: {
            QPainterPath penPath;
            penPath.moveTo(15.5, 4.8);
            penPath.lineTo(19.2, 8.5);
            penPath.lineTo(9.2, 18.5);
            penPath.lineTo(4.8, 19.2);
            penPath.lineTo(5.5, 14.8);
            penPath.closeSubpath();
            p.drawPath(penPath);
            break;
        }
        case IconKind::More: {
            p.setBrush(color);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(6.2, 12.0), 1.6, 1.6);
            p.drawEllipse(QPointF(12.0, 12.0), 1.6, 1.6);
            p.drawEllipse(QPointF(17.8, 12.0), 1.6, 1.6);
            break;
        }
    }

    p.restore();
}

QPixmap VectorIcons::pixmap(IconKind kind, int logicalSize, const QColor& color, qreal strokeWidth, qreal dpr) {
    const int px = qRound(logicalSize * dpr);
    QPixmap pm(px, px);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    paint(p, kind, QRectF(0, 0, logicalSize, logicalSize), color, strokeWidth);
    return pm;
}

QIcon VectorIcons::icon(IconKind kind, int logicalSize, const QColor& color, qreal strokeWidth) {
    return QIcon(pixmap(kind, logicalSize, color, strokeWidth, 2.0));
}

QPixmap VectorIcons::appLogoPixmap(int size, qreal dpr) {
    const int px = qRound(size * dpr);
    QPixmap pm(px, px);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal s = static_cast<qreal>(size);
    const qreal margin = s * 0.04;
    const QRectF r(margin, margin, s - 2 * margin, s - 2 * margin);
    const qreal radius = s * 0.24;

    QLinearGradient grad(r.topLeft(), r.bottomRight());
    grad.setColorAt(0.0, QColor("#3B82F6"));
    grad.setColorAt(0.55, QColor("#4F46E5"));
    grad.setColorAt(1.0, QColor("#7C3AED"));

    p.setPen(Qt::NoPen);
    p.setBrush(grad);
    p.drawRoundedRect(r, radius, radius);

    // Subtle luminous sheen on top half
    QPainterPath clip;
    clip.addRoundedRect(r, radius, radius);
    p.setClipPath(clip);
    QLinearGradient sheen(r.topLeft(), QPointF(r.left(), r.center().y() + s * 0.06));
    sheen.setColorAt(0.0, QColor(255, 255, 255, 68));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.setBrush(sheen);
    p.drawEllipse(QRectF(r.left() - s * 0.12, r.top() - s * 0.22, s * 1.24, s * 0.72));
    p.setClipping(false);

    // Inner subtle ring
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255, 255, 255, 72), s * 0.055));
    p.drawEllipse(r.center(), s * 0.27, s * 0.27);

    // Crisp white checkmark
    QPainterPath chk;
    chk.moveTo(s * 0.35, s * 0.51);
    chk.lineTo(s * 0.46, s * 0.62);
    chk.lineTo(s * 0.67, s * 0.39);
    p.setPen(QPen(Qt::white, s * 0.085, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(chk);

    // Golden sparkle dot (represents "拾光" / Lumina)
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#FDE68A"));
    p.drawEllipse(QPointF(s * 0.75, s * 0.25), s * 0.048, s * 0.048);

    return pm;
}

QIcon VectorIcons::appIcon() {
    QIcon ic;
    ic.addPixmap(appLogoPixmap(32, 2.0));
    ic.addPixmap(appLogoPixmap(64, 2.0));
    ic.addPixmap(appLogoPixmap(128, 1.0));
    return ic;
}

} // namespace lumina
