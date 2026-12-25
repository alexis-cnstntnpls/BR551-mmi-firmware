// Pictogrammes vectoriels, dessines dans un carre de 100x100 : aucun fichier image a embarquer.
#pragma once
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

static void glyph(QPainter &p, const QString &id, const QRectF &r, const QColor &c) {
    p.save();
    p.translate(r.topLeft()); p.scale(r.width() / 100, r.height() / 100);
    QPen pen(c, r.width() > 60 ? 5.2 : 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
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
    } else if (id == "com") {                                        // combine dans une bulle
        p.drawArc(QRectF(10, 8, 80, 80), -62 * 16, 300 * 16); s.moveTo(69, 83); s.lineTo(80, 95); s.lineTo(84, 71); p.drawPath(s);
        QPainterPath h(QPointF(38, 30)); h.cubicTo(28, 34, 32, 50, 44, 60); h.cubicTo(54, 69, 66, 70, 69, 61); h.lineTo(60, 53); h.lineTo(53, 57); h.lineTo(43, 46); h.lineTo(47, 40); h.closeSubpath(); p.fillPath(h, c);
    } else if (id == "range") {                                      // pompe
        p.drawRoundedRect(QRectF(18, 12, 46, 74), 5, 5); p.drawRect(QRectF(29, 23, 24, 18)); p.drawLine(QPointF(10, 88), QPointF(72, 88));
        s.moveTo(66, 48); s.lineTo(76, 52); s.lineTo(76, 74); s.quadTo(84, 82, 90, 72); s.lineTo(90, 36); s.lineTo(76, 22); p.drawPath(s);
    } else if (id == "speed") {
        p.drawArc(QRectF(10, 14, 80, 80), -30 * 16, 240 * 16); p.drawLine(QPointF(50, 56), QPointF(34, 36)); p.setBrush(c); p.drawEllipse(QRectF(45, 51, 10, 10));
    } else if (id == "camera") {
        p.drawRoundedRect(QRectF(10, 28, 56, 46), 9, 9);
        s.moveTo(66, 46); s.lineTo(90, 32); s.lineTo(90, 70); s.lineTo(66, 56); p.drawPath(s);
    } else if (id == "vehicle") {                                    // citadine vue de face
        s.moveTo(18, 48); s.lineTo(28, 22); s.quadTo(50, 15, 72, 22); s.lineTo(82, 48); p.drawPath(s);
        p.drawRoundedRect(QRectF(10, 46, 80, 30), 10, 10);
        p.drawLine(QPointF(20, 77), QPointF(20, 86)); p.drawLine(QPointF(80, 77), QPointF(80, 86));
        p.setBrush(c); p.setPen(Qt::NoPen); p.drawEllipse(QRectF(19, 53, 15, 15)); p.drawEllipse(QRectF(66, 53, 15, 15)); p.drawRoundedRect(QRectF(41, 59, 18, 6), 3, 3);
    } else if (id == "home") {
        s.moveTo(8, 50); s.lineTo(50, 12); s.lineTo(92, 50); p.drawPath(s);
        QPainterPath h(QPointF(20, 44)); h.lineTo(20, 88); h.lineTo(80, 88); h.lineTo(80, 44); p.drawPath(h); p.drawRect(QRectF(41, 58, 18, 30));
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
