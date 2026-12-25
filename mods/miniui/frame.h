// Le compteur rond de la MINI R56 masque les coins de l'ecran : tout doit tenir dans cette ellipse, moins une marge.
// Les pages sont pensees en 1024x600 puis mises a l'echelle : le chargeur de demarrage impose 800x480 sur les ecrans 6,5 pouces.
#pragma once
static QSize scr(800, 480);
static qreal sx() { return scr.width() / qreal(W); }
static qreal sy() { return scr.height() / qreal(H); }
static bool dialScreen(const QSize &s) { return s.height() > 0 && qAbs(s.width() * qreal(H) / (s.height() * W) - 1) < 0.08; }   // ni 1280x480, ni 1280x720
static QRect px(const QRectF &r) { return QRect(qRound(r.x() * sx()), qRound(r.y() * sy()), qRound(r.width() * sx()), qRound(r.height() * sy())); }

static qreal chord(qreal y, qreal inset = 0) {                                // demi-largeur utile a la hauteur y
    const qreal d = (y - H / 2) / (cfg.dialH - cfg.safe); return (cfg.dialW - cfg.safe - inset) * std::sqrt(qMax(qreal(0.02), 1 - d * d));
}
static qreal leftAt(qreal y, qreal inset = 0) { return qMax(qreal(0), W / 2 - chord(y, inset)); }
static qreal rightAt(qreal y) { return qMin(qreal(W), W / 2 + chord(y)); }
static qreal roundness() { return 0.944; }                                       // un cercle reste un cercle : dalle de 143,4 x 79,3 mm, donc pixels plus larges que hauts

static const QRectF LIST(190, 94, 696, 456);
static QRectF cameraBox() { return cfg.full ? QRectF(0, 0, W, H) : QRectF(36, 26, 758, 548); }         // image de recul

// Ecrans d'origine : ils supposent un rectangle entier. Chaque controle qui deborde est ramene, sans changer sa taille.
// Les lignes de liste suivent d'elles-memes la largeur de SetupListView.
static bool isClass(const QObject *o, const char *n) { return o && !qstrcmp(o->metaObject()->className(), n); }
static void place(QWidget *w, const QRect &r) { if (w->geometry() != r) w->setGeometry(r); }
static void fitText(QLabel *l) {                                               // reduit la police jusqu'a ce que chaque ligne tienne
    const QStringList t = l->text().split('\n'); QFont f = l->font(); int s = f.pixelSize() > 0 ? f.pixelSize() : QFontInfo(f).pixelSize(), was = s;
    for (; s > 16; s--) { f.setPixelSize(s); int w = 0; for (int i = 0; i < t.size(); i++) w = qMax(w, QFontMetrics(f).width(t[i])); if (w <= l->width() - 8) break; }
    if (s != was) l->setFont(f);
}
static void fitStock(QWidget *w) {
    QWidget *parent = w->parentWidget(), *top = w->window();
    if (!parent || !dialScreen(top->size()) || top->width() < 640) return;    // autre format d'ecran : ne rien toucher
    scr = top->size();
    const QString n = w->objectName(); const QRect list = px(LIST);
    if (isClass(w, "SetupListView")) {
        QListView *v = static_cast<QListView *>(w); const QPoint o = parent->mapTo(top, QPoint(0, 0)); place(w, list.translated(-o).adjusted(0, 0, 24, 0));
        v->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        // Les lignes font 80 de haut et 630 de large dans l'original : cinq lignes entieres, a la largeur visible.
        QAbstractItemModel *m = v->model(); const QSize row(list.width(), list.height() / 5); bool changed = false;
        if (m) { const bool was = m->blockSignals(true); for (int i = 0; i < m->rowCount(); i++) { const QModelIndex x = m->index(i, 0); if (m->data(x, Qt::SizeHintRole).toSize() != row) changed |= m->setData(x, row, Qt::SizeHintRole); } m->blockSignals(was); }
        if (changed) v->doItemsLayout();
        return;
    }
    if (n == "title" && qobject_cast<QLabel *>(w) && parent->findChild<QWidget *>("returnBtn", Qt::FindDirectChildrenOnly)) {
        place(w, px(QRectF(208, 30, 536, 54)).translated(-parent->mapTo(top, QPoint(0, 0)))); fitText(static_cast<QLabel *>(w)); return;
    }
    if (n == "returnBtn") { const QPoint c = px(QRectF(200, 57, 0, 0)).topLeft() - parent->mapTo(top, QPoint(0, 0)); w->move(c.x() - w->width(), c.y() - w->height() / 2); return; }
    if (n == "homeBtn" && isClass(parent, "SpMaskBackground")) {
        const QPoint c = px(QRectF(leftAt(H / 2, 64) - 36, H / 2, 0, 0)).topLeft(); place(w, QRect(c.x() - w->width() / 2, c.y() - w->height() / 2, w->width(), w->height())); return;
    }
    if (isClass(parent, "TipDialog")) {
        if (n == "okButton" || n == "cancelButton") {
            QWidget *other = parent->findChild<QWidget *>(n == "okButton" ? "cancelButton" : "okButton", Qt::FindDirectChildrenOnly); const bool alone = !other || other->isHidden();
            const QRect r = px(QRectF(alone ? 341 : n == "okButton" ? 156 : 526, 424, 342, 72)); if (w->size() != r.size()) w->setFixedSize(r.size()); if (w->pos() != r.topLeft()) w->move(r.topLeft());
            if (!alone && other->x() == px(QRectF(341, 0, 0, 0)).x()) fitStock(other);
        }
        else if (n == "label_title") { place(w, px(QRectF(110, 156, 804, 130))); fitText(static_cast<QLabel *>(w)); }
        else if (qobject_cast<QLabel *>(w) && w->y() > scr.height() / 2) { const int y = px(QRectF(0, 404, 0, 0)).y() - w->height(); if (w->y() != y) w->move(w->x(), y); }
        return;
    }
    if (n == "message" && qobject_cast<QLabel *>(w)) { fitText(static_cast<QLabel *>(w)); return; }
    if (isClass(parent, "SpLockButton")) { w->hide(); return; }                  // textes on/off, remplaces par la case a cocher
    // Page Bluetooth : lignes construites a la main sur toute la largeur.
    if (n.startsWith("BtSetupOperateWidget")) { const int x = list.x() - parent->mapTo(top, QPoint(0, 0)).x(); if (w->x() != x) w->move(x, w->y()); return; }
    if (parent->parentWidget() && parent->parentWidget()->objectName().startsWith("BtSetupOperateWidget")) {
        QVariant x0 = w->property("miniui_x"); if (!x0.isValid()) { x0 = w->x(); w->setProperty("miniui_x", x0); }
        const int x = x0.toInt() > parent->width() * 2 / 5 ? x0.toInt() - qMax(0, parent->width() - list.width()) : x0.toInt(); if (w->x() != x) w->move(x, w->y());
        return;
    }
    static const char *leaf[] = { "OnoffBtn", "smartPhone::OnoffBtn", "Slider", "SpSetupSlider", "SpIconButton", "SpHorStrButton", "SpMultipleButton", "PlayButton" };
    bool known = false; for (int i = 0; i < COUNT(leaf); i++) known |= isClass(w, leaf[i]);
    if (!known || w->width() > scr.width() * 2 / 5) return;
    for (QWidget *a = parent; a; a = a->parentWidget()) if (a->objectName() == "qt_scrollarea_viewport" || isClass(a, "HomeView") || isClass(a, "CarplayWidget") || isClass(a, "AndroidAutoWidget")) return;
    const QPoint o = w->mapTo(top, QPoint(0, 0)); const qreal a = o.y() / sy(), b = (o.y() + w->height()) / sy();
    const int l = qRound(qMax(leftAt(a), leftAt(b)) * sx()) + 6, r = qRound(qMin(rightAt(a), rightAt(b)) * sx()) - 6, dx = o.x() + w->width() > r ? r - o.x() - w->width() : o.x() < l ? l - o.x() : 0;
    if (dx && qAbs(dx) < scr.width() / 5) w->move(w->x() + dx, w->y());
}
