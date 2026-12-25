// Le compteur rond de la MINI R56 masque les coins de l'ecran : tout doit tenir dans cette ellipse (coordonnees 1024x600).
#pragma once
static qreal chord(qreal y, qreal inset = 0) {                                // demi-largeur visible a la hauteur y
    const qreal d = (y - H / 2) / cfg.dialH; return (cfg.dialW - inset) * std::sqrt(qMax(qreal(0.02), 1 - d * d));
}
static qreal leftAt(qreal y, qreal inset = 0) { return qMax(qreal(0), W / 2 - chord(y, inset)); }
static qreal rightAt(qreal y) { return qMin(qreal(W), W / 2 + chord(y)); }

// Les lignes de liste suivent d'elles-memes la largeur de SetupListView.
// Ecrans d'origine : ils supposent un rectangle entier. Chaque controle qui deborde est ramene, sans changer sa taille.
static const int LIST_L = 172, LIST_R = 896;
static bool isClass(const QObject *o, const char *n) { return o && !qstrcmp(o->metaObject()->className(), n); }
static void place(QWidget *w, const QRect &r) { if (w->geometry() != r) w->setGeometry(r); }
static void fitStock(QWidget *w) {
    QWidget *parent = w->parentWidget(), *top = w->window();
    if (!parent || top->width() != W || top->height() != H) return;            // autre format d'ecran : ne rien toucher
    const QString n = w->objectName();
    if (isClass(w, "SetupListView")) {
        const QPoint o = parent->mapTo(top, QPoint(0, 0)); place(w, QRect(LIST_L - o.x(), 92 - o.y(), LIST_R + 24 - LIST_L, 460)); return;
    }
    if (n == "homeBtn" && isClass(parent, "SpMaskBackground")) { place(w, QRect(qRound(leftAt(H / 2, 64)) - 36 - w->width() / 2, H / 2 - w->height() / 2, w->width(), w->height())); return; }
    if (isClass(parent, "TipDialog") && (n == "okButton" || n == "cancelButton")) { place(w, QRect(n == "okButton" ? 156 : 532, 430, 336, 68)); return; }
    if (isClass(parent, "SpLockButton")) { w->hide(); return; }                  // textes on/off, remplaces par la case a cocher
    // Page Bluetooth : lignes de 864 px construites a la main.
    if (n.startsWith("BtSetupOperateWidget")) { if (w->x() != 72) w->move(72, w->y()); return; }
    if (parent->parentWidget() && parent->parentWidget()->objectName().startsWith("BtSetupOperateWidget")) {
        QVariant x0 = w->property("miniui_x"); if (!x0.isValid()) { x0 = w->x(); w->setProperty("miniui_x", x0); }
        const int x = x0.toInt() > 380 ? x0.toInt() - 140 : x0.toInt(); if (w->x() != x) w->move(x, w->y());
        return;
    }
    static const char *leaf[] = { "OnoffBtn", "smartPhone::OnoffBtn", "Slider", "SpSetupSlider", "SpIconButton", "SpHorStrButton", "SpMultipleButton", "PlayButton" };
    bool known = false; for (int i = 0; i < COUNT(leaf); i++) known |= isClass(w, leaf[i]);
    if (!known || w->width() > 420) return;
    for (QWidget *a = parent; a; a = a->parentWidget()) if (a->objectName() == "qt_scrollarea_viewport" || isClass(a, "HomeView") || isClass(a, "CarplayWidget") || isClass(a, "AndroidAutoWidget")) return;
    const QPoint o = w->mapTo(top, QPoint(0, 0)); const qreal a = o.y(), b = o.y() + w->height();
    const int l = qRound(qMax(leftAt(a), leftAt(b))) + 14, r = qRound(qMin(rightAt(a), rightAt(b))) - 14, dx = o.x() + w->width() > r ? r - o.x() - w->width() : o.x() < l ? l - o.x() : 0;
    if (dx && qAbs(dx) < 200) w->move(w->x() + dx, w->y());
}
