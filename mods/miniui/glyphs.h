// Pictogrammes vectoriels, dessines dans un carre de 100x100 : aucun fichier image a embarquer.
#pragma once
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

static void glyph(QPainter &p, const QString &id, const QRectF &r, const QColor &c) {
    p.save();
    p.translate(r.topLeft()); p.scale(r.width() / 100, r.height() / 100);
    QPen pen(c, 6.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen); p.setBrush(Qt::NoBrush);
    QPainterPath s;
    if (id == "carplay") {
        p.drawArc(QRectF(12, 12, 76, 76), 45 * 16, 270 * 16);
        s.moveTo(42, 32); s.lineTo(72, 50); s.lineTo(42, 68); s.closeSubpath(); p.fillPath(s, c); p.drawPath(s);
    } else if (id == "androidauto") {
        s.moveTo(50, 12); s.lineTo(86, 84); s.lineTo(50, 66); s.lineTo(14, 84); s.closeSubpath(); p.drawPath(s);
    } else if (id == "airplay") {
        s.moveTo(28, 68); s.lineTo(12, 68); s.lineTo(12, 18); s.lineTo(88, 18); s.lineTo(88, 68); s.lineTo(72, 68); p.drawPath(s);
        QPainterPath t; t.moveTo(50, 54); t.lineTo(72, 84); t.lineTo(28, 84); t.closeSubpath(); p.fillPath(t, c);
    } else if (id == "music") {
        s.moveTo(36, 74); s.lineTo(36, 22); s.lineTo(82, 14); s.lineTo(82, 66); p.drawPath(s);
        p.setBrush(c); p.drawEllipse(QRectF(16, 66, 20, 17)); p.drawEllipse(QRectF(62, 58, 20, 17));
    } else if (id == "phone") {
        s.moveTo(30, 14); s.lineTo(42, 34); s.lineTo(33, 43); s.cubicTo(38, 55, 46, 63, 57, 68); s.lineTo(67, 58);
        s.lineTo(86, 70); s.cubicTo(86, 82, 78, 88, 68, 87); s.cubicTo(38, 82, 18, 62, 13, 33); s.cubicTo(12, 22, 18, 14, 30, 14); p.drawPath(s);
    } else if (id == "camera") {
        p.drawRoundedRect(QRectF(10, 28, 56, 46), 9, 9);
        s.moveTo(66, 46); s.lineTo(90, 32); s.lineTo(90, 70); s.lineTo(66, 56); p.drawPath(s);
    } else if (id == "vehicle") {
        p.drawArc(QRectF(10, 16, 80, 80), -20 * 16, 220 * 16);
        p.drawLine(QPointF(50, 56), QPointF(70, 34)); p.setBrush(c); p.drawEllipse(QRectF(44, 50, 12, 12));
    } else if (id == "settings") {
        const int k[3] = { 66, 34, 56 };
        for (int i = 0; i < 3; i++) { int y = 24 + 26 * i; p.drawLine(12, y, 88, y); p.setBrush(c); p.drawEllipse(QRectF(k[i] - 8, y - 8, 16, 16)); }
    } else if (id == "usb") {
        p.drawRoundedRect(QRectF(28, 40, 44, 48), 9, 9); p.drawRect(QRectF(36, 12, 28, 28));
        p.drawLine(45, 24, 45, 27); p.drawLine(55, 24, 55, 27);
    } else if (id == "origin") {
        p.drawRoundedRect(QRectF(10, 20, 80, 54), 9, 9); p.drawLine(34, 88, 66, 88);
        s.moveTo(56, 34); s.lineTo(42, 47); s.lineTo(56, 60); p.drawPath(s);
    } else if (id == "youtube") {
        p.drawRoundedRect(QRectF(8, 22, 84, 56), 16, 16);
        s.moveTo(43, 38); s.lineTo(62, 50); s.lineTo(43, 62); s.closeSubpath(); p.fillPath(s, c);
    } else if (id == "aux") {
        p.drawEllipse(QRectF(16, 16, 68, 68)); p.setBrush(c); p.drawEllipse(QRectF(41, 41, 18, 18));
    } else {  // liaison telephone generique
        p.drawRoundedRect(QRectF(14, 12, 40, 76), 9, 9);
        p.drawArc(QRectF(44, 30, 30, 40), -70 * 16, 140 * 16); p.drawArc(QRectF(46, 18, 46, 64), -70 * 16, 140 * 16);
    }
    p.restore();
}
