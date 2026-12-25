// Habillage iDrive 6 des ecrans d'origine : memes fonctions, memes textes, seuls les fonds et couleurs changent.
// Les ecrans video (CarPlay, Android Auto, AirPlay, camera, films) ne sont pas touches : leur fond doit rester transparent.
#pragma once
#include "frame.h"

static const QColor PALE(200, 224, 230, 225), INK(10, 34, 46);                    // bandeau de selection et son texte

// Sous-menus : bleu vif, reflet clair a bord net aux deux tiers.
static const QImage &plainBackdrop() {
    static QImage im; static int made = -1;
    if (made == cfg.backdrop && im.size() == scr) return im;
    made = cfg.backdrop;
    const Backdrop &b = BACKDROPS[cfg.backdrop]; const bool blue = cfg.backdrop == 0; const QRectF all(0, 0, W, H);
    const QColor edge = blue ? QColor(8, 74, 116) : QColor(b.dark).lighter(120), body = blue ? QColor(18, 122, 146) : QColor(b.mid), shine = blue ? QColor(62, 184, 192) : QColor(b.light);
    im = QImage(scr, QImage::Format_RGB32); QPainter p(&im); p.scale(sx(), sy());
    QLinearGradient g(0, 120, W, 0); g.setColorAt(0, edge); g.setColorAt(0.16, body); g.setColorAt(0.46, shine); g.setColorAt(0.58, shine); g.setColorAt(0.66, body); g.setColorAt(1, edge); p.fillRect(all, g);
    QLinearGradient v(0, 0, 0, H); v.setColorAt(0, QColor(6, 32, 66, 170)); v.setColorAt(0.4, QColor(6, 32, 66, 45)); v.setColorAt(1, QColor(6, 32, 66, 70)); p.fillRect(all, v);
    return im;
}
static void paintPlain(QPainter &p, QWidget *w) {
    const QImage &im = plainBackdrop(); const QPoint o = w->mapTo(w->window(), QPoint(0, 0));
    if (w->window()->size() == im.size()) p.drawImage(QPoint(0, 0), im, QRect(o, w->size())); else p.drawImage(w->rect(), im);
}
static void backBadge(QPainter &p, const QPointF &c, bool on) {
    p.setRenderHint(QPainter::Antialiasing); p.setPen(Qt::NoPen); p.setBrush(on ? PALE : QColor(44, 143, 166, 235)); p.drawEllipse(c, 21, 21);
    QPainterPath v(c + QPointF(4, -9)); v.lineTo(c + QPointF(-5, 0)); v.lineTo(c + QPointF(4, 9));
    p.setBrush(Qt::NoBrush); p.setPen(QPen(on ? INK : QColor(Qt::white), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(v);
}
static void sideArc(QPainter &p, qreal top, qreal bottom, bool back, qreal from, qreal to);
// Meme arc sur un ecran d'origine, coupe entre la barre laterale et la page.
static void stockArc(QPainter &p, QWidget *w) {
    const QPoint o = w->mapTo(w->window(), QPoint(0, 0)); p.save(); p.translate(-o); p.scale(sx(), sy()); sideArc(p, 96, H - 60, false, 0, 0); p.restore();
}
// Arc lumineux a gauche des listes, parallele au bord du cadran, avec sa pastille de retour. Coordonnees d'ecran.
static void sideArc(QPainter &p, qreal top, qreal bottom, bool back, qreal from = 0, qreal to = 0) {
    p.setRenderHint(QPainter::Antialiasing); p.setBrush(Qt::NoBrush);
    QPainterPath a; for (int i = 0; i <= 40; i++) { const qreal y = top + (bottom - top) * i / 40; const QPointF q(leftAt(y, 64), y); if (i) a.lineTo(q); else a.moveTo(q); }
    p.setPen(QPen(QColor(134, 250, 246), 5, Qt::SolidLine, Qt::RoundCap)); p.drawPath(a);
    if (to > from) {                                                            // second arc : partie visible de la liste
        QPainterPath in; for (int i = 0; i <= 12; i++) { QPointF q = a.pointAtPercent(from + (to - from) * i / 12) + QPointF(9, 0); if (i) in.lineTo(q); else in.moveTo(q); }
        p.setPen(QPen(Qt::white, 3, Qt::SolidLine, Qt::RoundCap)); p.drawPath(in);
    }
    if (!back) return;
    const QPointF c(leftAt(H / 2, 64) - 36, H / 2);
    backBadge(p, c, false);
}

static QString restyle(const QString &in, const QString &name) {
    QString s = in; const QString accent = cfg.color().name();
    static const char *black[] = { "background-color:black", "background-color: black", "background:black", "background: black" };
    for (int i = 0; i < COUNT(black); i++) s.replace(black[i], "background:transparent");
    s.replace("30pt", "22pt");
    const bool list = s.contains("::item:selected");                              // texte fonce sur bandeau pale; ailleurs, accent
    s.replace("color: red", "color: " + (list ? INK.name() : accent)); s.replace("color:red", "color:" + (list ? INK.name() : accent)); s.replace("color:rgb(255,0,0)", "color:" + accent);
    s.replace("rgb(0, 170, 255)", "rgba(214,233,247,205)"); s.replace("rgb(31, 137, 228)", "rgba(214,233,247,205)"); s.replace("rgb(118, 118, 118)", "rgba(16,44,76,120)"); s.replace("rgb(118,118,118)", "rgba(16,44,76,120)"); s.replace("rgb(37, 37, 36)", "rgba(16,44,76,120)");
    s.replace("color:rgb(65,212,235)", "color:white");
    if (!name.compare("title", Qt::CaseInsensitive) && !s.contains('{')) s += ";font-weight:bold;qproperty-alignment:'AlignLeft|AlignVCenter';";
    return s;
}
#define M_CSS "_ZN7QWidget13setStyleSheetERK7QString"
typedef void (*Css)(QWidget *, const QString &);
HOOK(void, hook_css, (QWidget *self, const QString &s), M_CSS) { NEXT(Css, M_CSS); if (next) next(self, s.isEmpty() ? s : restyle(s, self->objectName())); }

// Le rouge pur ne sert, dans ces ecrans, qu'a montrer la selection.
static bool inRow = false, inList = false;
#define M_PEN "_ZN8QPainter6setPenERK6QColor"
typedef void (*Pen)(QPainter *, const QColor &);
HOOK(void, hook_pen, (QPainter *self, const QColor &c), M_PEN) { NEXT(Pen, M_PEN); if (next) next(self, c.rgba() == 0xffff0000 ? inRow ? INK : cfg.color() : inRow && c.lightness() > 215 ? INK : c); }
#define M_PEN2 "_ZN8QPainter6setPenERK4QPen"
typedef void (*Pen2)(QPainter *, const QPen &);
HOOK(void, hook_pen2, (QPainter *self, const QPen &c), M_PEN2) {
    NEXT(Pen2, M_PEN2); if (!next) return;
    if (c.color().rgba() == 0xffff0000 || (inRow && c.color().lightness() > 215)) { QPen a(c); a.setColor(inRow ? INK : cfg.color()); next(self, a); } else next(self, c);
}

typedef void (*Paint)(QWidget *, QPaintEvent *);
#define M_BGI "_ZN17SpBackgroundImage10paintEventEP11QPaintEvent"
HOOK(void, hook_bgi, (QWidget *self, QPaintEvent *e), M_BGI) {
    NEXT(Paint, M_BGI);
    if (self->width() < 640 || self->height() < 400) { if (next) next(self, e); return; }
    QPainter p(self); paintPlain(p, self);
    const QString t = QTime::currentTime().toString(cfg.clock24 ? "HH:mm" : "h:mm"); QFont f("Mini UI"); f.setPixelSize(qRound(31 * sy()));
    p.setFont(f); p.setPen(QColor(Qt::white)); p.drawText(px(QRectF(740, 32, 126, 44)).translated(-self->mapTo(self->window(), QPoint(0, 0))), Qt::AlignRight | Qt::AlignVCenter, t);
    stockArc(p, self);
}
#define M_MASK "_ZN16SpMaskBackground10paintEventEP11QPaintEvent"
HOOK(void, hook_mask, (QWidget *self, QPaintEvent *e), M_MASK) {
    NEXT(Paint, M_MASK);
    const QString n = self->objectName();
    if (n == "barBackground") { QPainter p(self); paintPlain(p, self); stockArc(p, self); }
    else if (n.startsWith("line_") || ((n == "background" || n == "maskBackground") && self->width() >= 640)) { QPainter p(self); paintPlain(p, self); stockArc(p, self); }
    else if (n == "dialog") {
        QPainter p(self); p.setRenderHint(QPainter::Antialiasing); p.setPen(Qt::NoPen); p.setBrush(PALE); p.drawRoundedRect(self->rect(), 6, 6);
    } else if (self->height() > 2 && next) next(self, e);                      // les filets de 1 px sont des separateurs
}
#define M_ICON "_ZN12SpIconButton10paintEventEP11QPaintEvent"
HOOK(void, hook_icon, (QWidget *self, QPaintEvent *e), M_ICON) {
    NEXT(Paint, M_ICON);
    typedef QString (*Text)(const void *); typedef bool (*Down)(const void *);
    static Text label = sym<Text>("_ZNK12SpIconButton11displayTextEv"); static Down isDown = sym<Down>("_ZNK12SpIconButton6isDownEv"), checked = sym<Down>("_ZNK12SpIconButton9isCheckedEv"), checkedP = sym<Down>("_ZNK12SpIconButton11isChecked_PEv");
    const bool on = (isDown && isDown(self)) || (checked && checked(self)) || (checkedP && checkedP(self));
    const QString n = self->objectName();
    if (n == "homeBtn") {
        QPainter p(self); p.scale(sx(), sy()); backBadge(p, QPointF(self->width() / 2.0 / sx(), self->height() / 2.0 / sy()), on);
    } else if (n == "CpStateBtn") {                                              // dans le coin, sous le compteur : invisible de toute facon
    } else if (label && (n == "okButton" || n == "cancelButton" || n == "otherButton") && !label(self).isEmpty()) {
        QPainter p(self); QFont f("Mini UI"); f.setPixelSize(qMin(36, self->height() / 2));
        p.fillRect(self->rect(), on ? PALE : QColor(16, 44, 76, 110)); p.fillRect(QRect(0, self->height() - 2, self->width(), 2), QColor(255, 255, 255, 150));
        p.setFont(f); p.setPen(on ? INK : QColor(Qt::white)); p.drawText(self->rect(), Qt::AlignCenter, label(self));
    } else if (next) next(self, e);
}
// "< Retour" : la maison des en-tetes iDrive.
#define M_RET "_ZN14SpHorStrButton10paintEventEP11QPaintEvent"
HOOK(void, hook_ret, (QWidget *self, QPaintEvent *e), M_RET) {
    NEXT(Paint, M_RET);
    if (self->objectName().compare("returnBtn", Qt::CaseInsensitive)) { if (next) next(self, e); return; }
    QPainter p(self); glyph(p, "home", QRectF(self->width() - 46, (self->height() - 32) / 2.0, 32, 32), QColor(Qt::white));
}
#define OPAQUE_PAGE(fn, m) HOOK(void, fn, (QWidget *self, QPaintEvent *), m) { QPainter p(self); paintPlain(p, self); }
OPAQUE_PAGE(hook_tip, "_ZN9TipDialog10paintEventEP11QPaintEvent")
OPAQUE_PAGE(hook_phone, "_ZN9PhoneView10paintEventEP11QPaintEvent")
OPAQUE_PAGE(hook_media, "_ZN11MediaViewUI10paintEventEP11QPaintEvent")               // noir opaque a l'origine : les films ont leur propre vue

typedef void (*Item)(const void *, QPainter *, const QStyleOptionViewItem &, const QModelIndex &);
static QString rowText;                                                         // libelle entier de la ligne en cours
static int rowEnd = 0;                                                          // ou commence la commande posee sur la ligne
static int labelEnd(const QStyleOptionViewItem &o, const QModelIndex &i) {
    const QAbstractItemView *v = qobject_cast<const QAbstractItemView *>(o.widget); QWidget *w = v ? v->indexWidget(i) : 0; if (!w) return 0;
    int x = w->width(); const QList<QWidget *> c = w->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
    for (int k = 0; k < c.size(); k++) if (!c[k]->isHidden()) x = qMin(x, strstr(c[k]->metaObject()->className(), "OnoffBtn") ? c[k]->x() + c[k]->width() - 60 : c[k]->x());      // case a cocher : a droite de son cadre
    return o.rect.x() + x - 12;
}
#define LIST(fn, m) HOOK(void, fn, (const void *self, QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i), m) { \
    NEXT(Item, m); const bool on = o.state & QStyle::State_Selected; if (on) p->fillRect(o.rect.adjusted(0, 2, 0, -2), PALE); \
    inRow = on; inList = true; rowText = i.data(Qt::DisplayRole).toString(); rowEnd = labelEnd(o, i); if (next) next(self, p, o, i); inRow = inList = false; }
LIST(hook_l1, "_ZNK17SetupItemDelegate5paintEP8QPainterRK20QStyleOptionViewItemRK11QModelIndex")
LIST(hook_l2, "_ZNK15SPStyleDelegate5paintEP8QPainterRK20QStyleOptionViewItemRK11QModelIndex")
LIST(hook_l3, "_ZNK19ComListViewDelegate5paintEP8QPainterRK20QStyleOptionViewItemRK11QModelIndex")
LIST(hook_l4, "_ZNK13styleDelegate5paintEP8QPainterRK20QStyleOptionViewItemRK11QModelIndex")

#define M_TXT "_ZN6QLabel7setTextERK7QString"
typedef void (*Txt)(QWidget *, const QString &);
HOOK(void, hook_txt, (QWidget *self, const QString &t), M_TXT) { NEXT(Txt, M_TXT); if (next) next(self, !self->objectName().compare("title", Qt::CaseInsensitive) ? upper(t) : t); if (self->isVisible() && (self->objectName() == "message" || self->objectName() == "label_title")) fitText(static_cast<QLabel *>(self)); }

// Pas de separateurs entre les lignes dans l'ID6.
// Lignes de liste : un libelle trop long est reduit, puis coupe en deux lignes, au lieu de deborder sur ses voisines.
#define M_DT "_ZN8QPainter8drawTextERK5QRectiRK7QStringPS0_"
typedef void (*Dt)(QPainter *, const QRect &, int, const QString &, QRect *);
HOOK(void, hook_dt, (QPainter *self, const QRect &r0, int f, const QString &text, QRect *b), M_DT) {
    NEXT(Dt, M_DT); if (!next) return;
    QRect r = r0; if (inList && rowEnd > r.x() + 60 && r.right() > rowEnd) r.setRight(rowEnd);
    QString t = text; if (inList && t.contains('\n') && rowText.simplified().startsWith(t.simplified())) t = rowText.simplified();     // deja coupe, parfois tronque, par l'original
    const QFont was = self->font(); int s = was.pixelSize() > 0 ? was.pixelSize() : QFontInfo(was).pixelSize();
    if (!inList || r.width() < 40 || QFontMetrics(was).width(t) <= r.width()) { next(self, r, f, t, b); return; }
    QFont g = was; const int full = s;
    for (; s > full * 4 / 5; s--) { g.setPixelSize(s); if (QFontMetrics(g).width(t) <= r.width()) break; }
    if (QFontMetrics(g).width(t) > r.width()) for (s = full * 4 / 5; s > 13; s--) {
        g.setPixelSize(s); const QRect need = QFontMetrics(g).boundingRect(QRect(0, 0, r.width(), 1000), Qt::TextWordWrap, t); if (need.width() <= r.width() && need.height() <= r.height()) break;
    }
    self->setFont(g); next(self, r, f | Qt::TextWordWrap, t, b); self->setFont(was);
}
#define M_LINES "_ZN8QPainter9drawLinesEPK5QLinei"
typedef void (*Lines)(QPainter *, const QLine *, int);
HOOK(void, hook_lines, (QPainter *self, const QLine *l, int n), M_LINES) { NEXT(Lines, M_LINES); if (!inList && next) next(self, l, n); }

// Interrupteurs : case a cocher. Etat a l'octet +24, inactif a l'octet +25 (lus dans paintEvent et mouseReleaseEvent d'origine).
static void checkbox(QWidget *w, bool on, bool off) {
    QPainter p(w); p.setRenderHint(QPainter::Antialiasing); if (off) p.setOpacity(0.4);
    const QRectF b(w->width() - 46, (w->height() - 34) / 2.0, 34, 34);
    p.setPen(QPen(Qt::white, 3)); p.setBrush(QColor(8, 58, 82, 215)); p.drawRoundedRect(b, 5, 5);
    if (!on) return;
    QPainterPath v(QPointF(b.x() + 8, b.y() + 18)); v.lineTo(b.x() + 15, b.y() + 25); v.lineTo(b.x() + 27, b.y() + 10);
    p.setBrush(Qt::NoBrush); p.setPen(QPen(Qt::white, 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(v);
}
HOOK(void, hook_sw1, (QWidget *self, QPaintEvent *), "_ZN8OnoffBtn10paintEventEP11QPaintEvent") { const char *o = reinterpret_cast<const char *>(self); checkbox(self, o[24], o[25]); }
HOOK(void, hook_sw2, (QWidget *self, QPaintEvent *), "_ZN10smartPhone8OnoffBtn10paintEventEP11QPaintEvent") { const char *o = reinterpret_cast<const char *>(self); checkbox(self, o[24], o[25]); }
HOOK(void, hook_sw3, (QWidget *self, QPaintEvent *), "_ZN12SpLockButton10paintEventEP11QPaintEvent") {
    typedef bool (*Is)(const void *); static Is down = sym<Is>("_ZNK12SpLockButton6isDownEv"), dis = sym<Is>("_ZNK12SpLockButton12disableStateEv");
    checkbox(self, down && !down(self), dis && dis(self));                     // "enfonce" veut dire arrete
}
HOOK(void, hook_slide, (QAbstractSlider *self, QPaintEvent *), "_ZN6Slider10paintEventEP11QPaintEvent") {
    QPainter p(self); p.setRenderHint(QPainter::Antialiasing);
    const qreal y = self->height() / 2.0, l = 12, r = self->width() - 12, span = qMax(1, self->maximum() - self->minimum()), x = l + (r - l) * (self->value() - self->minimum()) / span;
    p.setPen(QPen(QColor(8, 58, 82, 200), 6, Qt::SolidLine, Qt::RoundCap)); p.drawLine(QPointF(l, y), QPointF(r, y));
    p.setPen(QPen(QColor(134, 250, 246), 6, Qt::SolidLine, Qt::RoundCap)); if (x > l) p.drawLine(QPointF(l, y), QPointF(x, y));
    p.setPen(QPen(QColor(8, 58, 82, 160), 1.5)); p.setBrush(Qt::white); p.drawEllipse(QPointF(x, y), 11, 11);
}
