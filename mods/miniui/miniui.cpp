// miniui : interface moderne posee sur le Launcher d'origine, sans modifier ses binaires.
//
// Chargee par LD_PRELOAD (voir launcher.sh). Elle
//   - couvre l'ecran d'accueil (HomeView) par un accueil, une page vehicule et des reglages;
//   - redessine les guides et radars de la camera de recul (ReverseTrackWidget);
//   - lit les trames CAN relayees par le MCU (KnobManager::updateUpMsg, type 0x1f).
// Tout le reste (CarPlay, telephone, camera...) reste le code d'origine, lance par son propre slot.
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>
#include <QtWidgets/QAbstractSlider>
#include <QtCore/QTranslator>
#include <QtCore/QLocale>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListView>
#include <QtWidgets/QAbstractItemView>
#include <QtWidgets/QStyleOptionViewItem>
#include <QtGui/QFontDatabase>
#include <QtGui/QImageReader>
#include <QtGui/QMouseEvent>
#include <QtCore/QDateTime>
#include <QtCore/QFile>
#include <QtCore/QLocale>
#include <QtCore/QSettings>
#include <QtCore/QTimer>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
#include <unistd.h>
#include "car.h"
#include "canpoll.h"
#include "glyphs.h"

extern "C" { __attribute__((visibility("hidden"))) void *__dso_handle = &__dso_handle; }   // lie sans crtbegin
CarData car;
CanPoll canPoll;
static const int W = 1024, H = 600;                    // canevas de dessin, mis a l'echelle de l'ecran (frame.h)
static const char INI[] = "/media/flash/nvm/Sunplus/miniui.ini";
static const char PHOTO[] = "/media/flash/nvm/Sunplus/voiture.png", PHOTO_STOCK[] = "/application/etc/miniui/voiture.png";
static const char *USB[] = { "/media/sda1", "/media/sda", "/media/sdb1", "/media/sdb" };
static const char FAIL[] = "/media/flash/nvm/miniui.fail";

template <class F> static F sym(const char *name, void *from = RTLD_DEFAULT) { return reinterpret_cast<F>(dlsym(from, name)); }

// ---------------------------------------------------------------- reglages
struct Accent { const char *name; QRgb color; };
static const Accent ACCENTS[] = { { "Jaune", 0xffffc93c }, { "Orange", 0xffff8a1f }, { "Rouge", 0xffff4d4d }, { "Bleu", 0xff4da3ff },
                                  { "Vert", 0xff3ddc97 }, { "Blanc", 0xffe8ecf1 } };
struct Backdrop { const char *name; QRgb dark, mid, light; };
static const Backdrop BACKDROPS[] = { { "Bleu MINI", 0xff0b4f80, 0xff13809f, 0xff38c2bc }, { "Vert anglais", 0xff07322b, 0xff17644f, 0xff56b58b },
                                      { "Rouge", 0xff4a0d1c, 0xff962638, 0xffe5693f }, { "Violet", 0xff25174f, 0xff56379c, 0xffb673d6 },
                                      { "Nuit", 0xff080b10, 0xff17202b, 0xff43596d } };
#define COUNT(a) int(sizeof(a) / sizeof((a)[0]))
#include "i18n.h"

struct Tile { const char *id, *label, *info, *activity; bool shown; };   // activity vide : page interne
static const Tile TILES[] = {
    { "vehicle", "Ma MINI", "", "", true },                        { "carplay", "CarPlay", "Sans fil", "startcarplay", true },
    { "music", "Musique", "Bluetooth", "btMusicMode", true },      { "phone", "Téléphone", "Bluetooth", "btphone", true },
    { "camera", "Caméra", "", "camera", true },                    { "androidauto", "Android Auto", "Sans fil", "launchgoogleauto", true },
    { "origin", "Écran MINI", "Système d'origine", "exit", true }, { "settings", "Réglages", "", "", true },
    { "airplay", "AirPlay", "Recopie d'écran", "airplay", false }, { "usb", "USB", "", "usb", false },
    { "autolink", "Autolink", "", "launchautolink", false },
};
// Raccourcis de la barre laterale (incliner la molette a gauche, ou toucher).
static const struct { const char *id, *label; } SIDE[] = { { "music", "Média" }, { "com", "Com" }, { "carplay", "CarPlay" }, { "vehicle", "MINI" }, { "settings", "Réglages" } };
static const Tile *tile(const QString &id) { for (int i = 0; i < COUNT(TILES); i++) if (id == TILES[i].id) return &TILES[i]; return 0; }

struct Config {
    int accent, backdrop, left, right, top, bottom, guide, dialW, dialH, safe;     // dialW, dialH : demi-axes du cadran; safe : marge a l'interieur
    bool clock24, animate, radar, front, track, full;
    QStringList order, shown;
    void load() {
        QSettings s(INI, QSettings::IniFormat);
        accent = qBound(0, s.value("accent", 0).toInt(), COUNT(ACCENTS) - 1);
        backdrop = qBound(0, s.value("fond", 0).toInt(), COUNT(BACKDROPS) - 1);
        clock24 = s.value("horloge24", true).toBool(); animate = s.value("animations", true).toBool();
        radar = s.value("recul/radar", true).toBool(); front = s.value("recul/avant", true).toBool(); track = s.value("recul/trajectoire", true).toBool();
        full = s.value("recul/pleinecran", false).toBool();
        guide = qBound(-120, s.value("recul/hauteur", 0).toInt(), 120);
        dialW = qBound(380, s.value("cadran/largeur", 466).toInt(), 640); dialH = qBound(360, s.value("cadran/hauteur", 496).toInt(), 640); safe = qBound(0, s.value("cadran/marge", 20).toInt(), 60);
        left = margin(s, "gauche"); right = margin(s, "droite"); top = margin(s, "haut"); bottom = margin(s, "bas");
        order = s.value("tuiles/ordre").toStringList(); shown = s.value("tuiles/visibles").toStringList();
        bool first = shown.isEmpty();
        for (int i = order.size() - 1; i >= 0; i--) if (!tile(order[i])) order.removeAt(i);
        order.removeDuplicates();
        for (int i = 0; i < COUNT(TILES); i++) {
            if (!order.contains(TILES[i].id)) order << TILES[i].id;
            if (first && TILES[i].shown) shown << TILES[i].id;
        }
        if (!shown.contains("settings")) shown << "settings";   // ne jamais s'enfermer dehors
    }
    static int margin(QSettings &s, const char *k) { return qBound(0, s.value(QString("marges/") + k, 0).toInt(), 150); }
    void save() const {
        QSettings s(INI, QSettings::IniFormat);
        s.setValue("accent", accent); s.setValue("fond", backdrop); s.setValue("horloge24", clock24); s.setValue("animations", animate);
        s.setValue("recul/radar", radar); s.setValue("recul/avant", front); s.setValue("recul/trajectoire", track); s.setValue("recul/hauteur", guide); s.setValue("recul/pleinecran", full);
        s.setValue("cadran/largeur", dialW); s.setValue("cadran/hauteur", dialH); s.setValue("cadran/marge", safe);
        s.setValue("marges/gauche", left); s.setValue("marges/droite", right); s.setValue("marges/haut", top); s.setValue("marges/bas", bottom);
        s.setValue("tuiles/ordre", order); s.setValue("tuiles/visibles", shown);
    }
    QColor color() const { return QColor(ACCENTS[accent].color); }
    QStringList visible() const { QStringList v; for (int i = 0; i < order.size(); i++) if (shown.contains(order[i])) v << order[i]; return v; }
} cfg;

// Marges de TOUTE l'interface : c'est le controleur d'affichage qui met la couche graphique a l'echelle.
// Renvoie faux si le materiel refuse; miniui applique alors les marges a ses seules pages.
static bool applyMargins(const QSize &screen) {
    typedef int (*Scale)(uint, uint, uint, uint, uint);
    static Scale f = 0;
    static bool scaled = false;
    if (!f) f = sym<Scale>("MID_DISP_Set_OSD_Window_Scaling");
    if (!f) if (void *lib = dlopen("libmid_disp.so", RTLD_NOW)) f = sym<Scale>("MID_DISP_Set_OSD_Window_Scaling", lib);
    bool wanted = cfg.left || cfg.right || cfg.top || cfg.bottom;
    if (!wanted && !scaled) return true;               // reglage d'usine : ne rien envoyer au materiel
    if (!f || f(0, cfg.left, cfg.top, screen.width() - cfg.left - cfg.right, screen.height() - cfg.top - cfg.bottom) != 0) return false;
    scaled = wanted;
    return true;
}

// Reglages d'origine, y compris ceux que ses menus cachent. Les cles sont lues dans libsysset a l'execution.
struct Stock {
    static QString key(const char *n) {
        QByteArray m = "setup" + QByteArray(n);
        QString *s = sym<QString *>(("_ZN15SetupStrIdConst" + QByteArray::number(m.size()) + m + "E").constData());
        return s ? *s : QString();
    }
    static QVariant get(const char *n) {
        typedef QVariant (*Def)(QString); typedef QVariant (*Read)(const QString &, const QVariant &, const QString &);
        static Def def = sym<Def>("_ZN11DataDefault10getDefaultE7QString");
        static Read read = sym<Read>("_ZN15DataSaveControl15readSettingDataERK7QStringRK8QVariantS2_");
        QString k = key(n);
        if (k.isEmpty() || !def || !read) return QVariant();
        QVariant d = def(k);
        return d.type() == QVariant::Bool ? QVariant(read(k, d, QString()).toBool()) : QVariant();   // interrupteurs seulement
    }
    static void set(const char *n, const QVariant &v) {
        typedef void (*Save)(const QString &, const QVariant &, const QString &);
        static Save save = sym<Save>("_ZN15DataSaveControl15saveSettingDataERK7QStringRK8QVariantS2_");
        if (save) save(key(n), v, QString());
    }
};
struct StockSwitch { const char *name, *label; };
static const StockSwitch SWITCHES[] = {
    { "MINIAdaptation", "Adaptation à l'écran MINI" }, { "MiniTouchPad", "Pavé tactile MINI" },
    { "CPVolFromKnob", "Touches de volume : son de la box" }, { "MaxFps30", "CarPlay : limiter à 30 images/s" },
    { "AutoBacklight", "Rétroéclairage automatique" }, { "CanDialog", "Alerte d'erreur CAN" },
};

#define HOOK(ret, name, args, mangled) extern "C" __attribute__((visibility("default"))) ret name args __asm__(mangled); ret name args
// L'original est dans une bibliotheque liee au Launcher (RTLD_NEXT) ou dans un module charge plus tard, hors portee globale.
static void *original(const char *name) {
    static const char *libs[] = { "libsetupviews.so.1", "libcomviews.so.1", "libcomwidgets.so.1", "libmediaviews.so.1", "libfileviews.so.1" };
    void *f = dlsym(RTLD_NEXT, name);
    for (int i = 0; !f && i < COUNT(libs); i++) if (void *h = dlopen(libs[i], RTLD_LAZY | RTLD_NOLOAD)) { f = dlsym(h, name); dlclose(h); }
    return f;
}
#define NEXT(type, mangled) static type next = reinterpret_cast<type>(original(mangled))

#include "skin.h"

// ---------------------------------------------------------------- pages
class Shell : public QWidget {
public:
    enum Page { Home, Vehicle, Settings, Dial, Tiles, Reverse, Margins, Hidden, About };
    Shell(QWidget *home) : QWidget(home), view(home), page(Home), focus(0), scroll(0), side(-1), pos(0), moving(false), marginsOk(true), stockNext(false), confirm(0), pressed(-1), slide(1) {
        setObjectName("miniui"); setAttribute(Qt::WA_OpaquePaintEvent);
        setGeometry(home->rect());
        marginsOk = applyMargins(size());
        tick.setInterval(250); connect(&tick, &QTimer::timeout, [this] { onTick(); }); tick.start();
        anim.setInterval(33); connect(&anim, &QTimer::timeout, [this] {
            slide = qMin(qreal(1), slide + qreal(0.2)); pos *= qreal(0.62); if (!cfg.animate || qAbs(pos) < 0.02) pos = 0;
            if (slide >= 1 && pos == 0) anim.stop();
            update();
        });
        show(); raise();
    }
    // La molette ne nous revient que si rien (dialogue, camera, menu) n'est affiche par-dessus.
    bool wantsCar() const { return isVisible() && page == Vehicle; }
    bool active() const { return isVisible() && QApplication::widgetAt(mapToGlobal(rect().center())) == this; }

    bool isStockNext() const { return stockNext; }

    bool key(int k, int state) {                        // codes de KnobManager::onKeyEvent; action au relachement
        if (k == 3 && page == Home && side < 0) return false;
        if (k > 9 || k == 2 || k == 5) return false;
        if (state != 0) return true;
        switch (k) {
        case 0: side >= 0 ? sideMove(-1) : move(-1); break;
        case 1: side >= 0 ? sideMove(1) : move(1); break;
        case 3: back(); break;
        case 4: activate(); break;
        case 6: if (page != Home) adjust(-1); else if (side < 0) { side = 2; update(); } break;
        case 7: if (page != Home) adjust(1); else if (side >= 0) { side = -1; update(); } else move(1); break;
        case 8: side >= 0 ? sideMove(-1) : move(-1); break;
        case 9: side >= 0 ? sideMove(1) : move(1); break;
        }
        return true;
    }

protected:
    QWidget *view; Page page; int focus, scroll, side; qreal pos; QImage homeBack, photo; QString notice; bool moving, marginsOk, stockNext; int confirm; int pressed; QPoint pressAt; qreal slide;
    QTimer tick, anim; int old[4]; QString lastMinute; uint lastTotal;

    struct Row { QString label, value; };
    QList<Row> rows() const {
        QList<Row> r;
#define ROW(l, v) do { Row x; x.label = T(l); x.value = v; r << x; } while (0)
        const QString yes = T("Oui"), no = T("Non");
        switch (page) {
        case Settings:
            ROW("Couleur d'accent", T(ACCENTS[cfg.accent].name));
            ROW("Fond", T(BACKDROPS[cfg.backdrop].name));
            ROW("Photo de la voiture", QFile::exists(PHOTO) ? T("la tienne") : T("intégrée, remplaçable par clé USB"));
            ROW("Horloge 24 h", cfg.clock24 ? yes : no);
            ROW("Animations", cfg.animate ? yes : no);
            ROW("Tuiles de l'accueil", T("%1 affichées").arg(cfg.visible().size()));
            ROW("Forme du cadran", QString("%1 / %2").arg(cfg.dialW).arg(cfg.dialH));
            ROW("Scrap : marges de tout l'écran", QString("%1 / %2 / %3 / %4").arg(cfg.left).arg(cfg.top).arg(cfg.right).arg(cfg.bottom));
            ROW("Caméra de recul", QString());
            ROW("Options cachées de la box", QString());
            ROW("Réglages d'origine de la box", QString());
            ROW("À propos", QString());
            break;
        case Tiles:
            for (int i = 0; i < cfg.order.size(); i++)
                ROW(tile(cfg.order[i])->label, moving && i == focus ? T("▲ déplacer ▼") : cfg.shown.contains(cfg.order[i]) ? T("Affichée") : T("Masquée"));
            break;
        case Dial:
            ROW("Largeur visible", QString::number(cfg.dialW)); ROW("Hauteur visible", QString::number(cfg.dialH)); ROW("Marge de sécurité", QString::number(cfg.safe)); ROW("Valeurs d'origine", QString());
            break;
        case Reverse:
            ROW("Trajectoire dynamique", cfg.track ? yes : no);
            ROW("Radars", cfg.radar ? yes : no);
            ROW("Radars avant", cfg.front ? yes : no);
            ROW("Hauteur des guides", QString::number(cfg.guide));
            ROW("Image en plein écran", cfg.full ? yes : no);
            break;
        case Margins:
            ROW("Gauche", QString::number(cfg.left)); ROW("Haut", QString::number(cfg.top));
            ROW("Droite", QString::number(cfg.right)); ROW("Bas", QString::number(cfg.bottom));
            ROW("Tout remettre à zéro", QString());
            ROW("Garder ces marges", confirm ? T("retour auto dans %1 s").arg((confirm + 3) / 4) : QString());
            break;
        case Hidden: {
            QList<int> v = switches();
            for (int i = 0; i < v.size(); i++) ROW(SWITCHES[v[i]].label, Stock::get(SWITCHES[v[i]].name).toBool() ? yes : no);
            break; }
        default: break;
        }
        return r;
    }
    static QList<int> switches() { QList<int> v; for (int i = 0; i < COUNT(SWITCHES); i++) if (Stock::get(SWITCHES[i].name).isValid()) v << i; return v; }

    int count() const { return page == Home ? cfg.visible().size() : page == Vehicle || page == About ? 1 : rows().size(); }
    void open(Page p) { page = p; focus = scroll = 0; moving = false; slide = cfg.animate ? 0 : 1; side = -1; pos = 0; homeBack = QImage(); photo = QImage(); notice.clear(); if (cfg.animate) anim.start(); update(); }
    void back() {
        if (side >= 0) { side = -1; update(); return; }
        if (moving) { moving = false; cfg.save(); update(); return; }
        if (page == Margins) { if (confirm) revert(); open(Settings); focus = 7; reveal(); return; }
        Page from = page;
        open(page == Tiles || page == Dial || page == Reverse || page == Hidden || page == About ? Settings : Home);
        if (from == Tiles) focus = 5; else if (from == Dial) focus = 6; else if (from == Reverse) focus = 8; else if (from == Hidden) focus = 9; else if (from == About) focus = 11;
        else if (page == Home) focus = qMax(0, cfg.visible().indexOf(from == Settings ? "settings" : "vehicle")); reveal();
    }
    void move(int d) {
        if (page == Vehicle) return;
        int n = count(), f = focus + d;
        if (page == Home) { focus = (f % n + n) % n; pos = cfg.animate ? pos + d : 0; if (cfg.animate) anim.start(); update(); return; }   // boucle
        if (f < 0 || f >= n) { if (qAbs(d) > 1) return; f = qBound(0, f, n - 1); }
        if (moving && f != focus) cfg.order.move(focus, f);
        focus = f; reveal(); update();
    }
    void sideMove(int d) { side = qBound(0, side + d, COUNT(SIDE) - 1); update(); }
    void reveal() { if (page != Home) { if (focus < scroll) scroll = focus; if (focus > scroll + 5) scroll = focus - 5; } }

    void activate() {
        if (page == Home) {
            const Tile *t = side >= 0 ? tile(side == 1 ? "phone" : SIDE[side].id) : tile(cfg.visible().value(focus));
            if (!t) return;
            if (!qstrcmp(t->id, "vehicle")) open(Vehicle);
            else if (!qstrcmp(t->id, "settings")) open(Settings);
            else launch(t->activity);
            return;
        }
        if (page == Settings) switch (focus) {
            case 5: open(Tiles); return;
            case 6: open(Dial); return;
            case 7: old[0] = cfg.left; old[1] = cfg.top; old[2] = cfg.right; old[3] = cfg.bottom; open(Margins); return;
            case 8: open(Reverse); return;
            case 9: open(Hidden); return;
            case 10: launch("setup"); return;
            case 11: open(About); return;
        }
        if (page == Tiles) { // appui : afficher/masquer; gauche/droite : deplacer
            if (moving) { moving = false; cfg.save(); update(); return; }
            QString id = cfg.order.value(focus);
            if (cfg.shown.contains(id)) { if (id != "settings") cfg.shown.removeAll(id); } else cfg.shown << id;
            cfg.save(); update(); return;
        }
        if (page == Margins && focus == 4) { cfg.left = cfg.top = cfg.right = cfg.bottom = 0; confirm = 0; marginsOk = applyMargins(size()); cfg.save(); update(); return; }
        if (page == Margins && focus == 5) { confirm = 0; cfg.save(); back(); return; }
        if (page == Vehicle) { back(); return; }
        if (page == About) { stockNext = !stockNext; if (FILE *f = fopen(FAIL, "w")) { fputs(stockNext ? "3\n" : "0\n", f); fclose(f); } update(); return; }   // lu par launcher.sh
        adjust(1);
    }
    void adjust(int d) {
        switch (page) {
        case Settings:
            if (focus == 0) cfg.accent = (cfg.accent + d + COUNT(ACCENTS)) % COUNT(ACCENTS);
            else if (focus == 1) cfg.backdrop = (cfg.backdrop + d + COUNT(BACKDROPS)) % COUNT(BACKDROPS);
            else if (focus == 2) { importPhoto(); update(); return; }
            else if (focus == 3) cfg.clock24 = !cfg.clock24;
            else if (focus == 4) cfg.animate = !cfg.animate;
            else return;
            break;
        case Tiles: moving = !moving; update(); return;
        case Dial:
            if (focus == 3) { cfg.dialW = 466; cfg.dialH = 496; cfg.safe = 20; }
            else if (focus == 2) { cfg.safe += 4 * d; if (cfg.safe > 60) cfg.safe = 0; if (cfg.safe < 0) cfg.safe = 60; }
            else { int &v = focus ? cfg.dialH : cfg.dialW; const int lo = focus ? 360 : 380; v += 6 * d; if (v > 640) v = lo; if (v < lo) v = 640; }
            break;
        case Reverse:
            if (focus == 0) cfg.track = !cfg.track; else if (focus == 1) cfg.radar = !cfg.radar; else if (focus == 2) cfg.front = !cfg.front;
            else if (focus == 4) cfg.full = !cfg.full;
            else { cfg.guide += 10 * d; if (cfg.guide > 120) cfg.guide = -120; if (cfg.guide < -120) cfg.guide = 120; }
            break;
        case Margins: {
            if (focus > 3) return;
            int *m[4] = { &cfg.left, &cfg.top, &cfg.right, &cfg.bottom };
            *m[focus] += 4 * d; if (*m[focus] > 148) *m[focus] = 0; if (*m[focus] < 0) *m[focus] = 0;
            marginsOk = applyMargins(size()); confirm = 60; update(); return; }      // enregistre seulement apres confirmation
        case Hidden: {
            int i = switches().value(focus, -1); if (i < 0) return;
            const bool on = !Stock::get(SWITCHES[i].name).toBool(); Stock::set(SWITCHES[i].name, on);
            // Comme le menu d'origine : cet interrupteur n'est qu'un raccourci vers les quatre marges de CarPlay.
            if (!strcmp(SWITCHES[i].name, "MINIAdaptation")) { Stock::set("CPLeftScrap", on ? 40 : 0); Stock::set("CPRightScrap", on ? 40 : 0); Stock::set("CPTopScrap", 0); Stock::set("CPBottomScrap", 0); }
            update(); return; }
        default: move(d); return;
        }
        homeBack = QImage(); cfg.save(); update();
    }
    void revert() { cfg.left = old[0]; cfg.top = old[1]; cfg.right = old[2]; cfg.bottom = old[3]; confirm = 0; marginsOk = applyMargins(size()); update(); }
    void launch(const char *activity) { QMetaObject::invokeMethod(view, "srcItemSelected", Qt::QueuedConnection, Q_ARG(QString, QString(activity))); }

    void onTick() {
        if (confirm && --confirm == 0) revert();
        if (confirm) update();
        if (size() != view->size()) setGeometry(view->rect());
        // Nos freres (dialogues d'origine) doivent rester au-dessus, l'ancien accueil en dessous.
        static int n = 0;
        if (!isVisible()) return;
        if (++n % 4 == 0) restack();
        uint total = car.total;
        if (page == Home && total != lastTotal && n % 8 == 0) { lastTotal = total; update(); }
        if ((page == Vehicle) && total != lastTotal) { lastTotal = total; update(); }
        QString m = QTime::currentTime().toString("hh:mm");
        if (page == Home && m != lastMinute) { lastMinute = m; update(); }
    }
    void restack() {
        const QObjectList &c = view->children();
        int me = c.indexOf(this);
        for (int i = me + 1; i < c.size(); i++) {
            QByteArray n = c[i]->metaObject()->className();
            if (n == "BaseBar" || n == "HomePoint" || n == "GpHomeWidgetAttribute") { raise(); break; }
        }
        for (int i = 0; i < c.size() && c.value(i); i++) {
            QWidget *w = qobject_cast<QWidget *>(c[i]);
            if (w && w != this && w->isVisible() && c.indexOf(w) < c.indexOf(this)) {
                QByteArray n = w->metaObject()->className();
                if (n == "ComDialog" || n == "TipDialog" || n == "ComLoading") { w->raise(); break; }
            }
        }
    }

    // ---- dessin. Si le materiel ne sait pas appliquer les marges, elles le sont ici.
    QTransform fit() const {
        QRectF r = rect();
        if (!marginsOk) r.adjust(cfg.left, cfg.top, -cfg.right, -cfg.bottom);
        if (dialScreen(size())) { QTransform t; t.translate(r.x(), r.y()); t.scale(r.width() / W, r.height() / H); return t; }
        qreal k = qMin(r.width() / W, r.height() / H);          // ecran large : pages centrees
        QTransform t; if (k != 1) { t.translate(r.center().x() - W * k / 2, r.center().y() - H * k / 2); t.scale(k, k); }
        return t;
    }
    static QFont font(int px) { QFont f("Mini UI"); f.setPixelSize(px + px / 12); return f; }
    static void text(QPainter &p, const QRectF &r, int flags, const QString &s, int px, const QColor &c, bool bold = false) {
        QFont f = font(px); f.setBold(bold);
        while (px > 12 && QFontMetrics(f).width(s) > r.width()) f.setPixelSize(--px);       // jamais de texte rogne
        p.setFont(f); p.setPen(c); p.drawText(r, flags, s);
    }
    QRectF rowRect(int i) const { return QRectF(LIST.x(), 98 + i * 74, LIST.width(), 64); }

    void paintEvent(QPaintEvent *) {
        QPainter p(this);
        if (dialScreen(size())) scr = size();
        if (marginsOk && scr == size()) { p.drawImage(0, 0, backdrop()); p.setTransform(fit()); }
        else { p.fillRect(rect(), marginsOk ? QColor(BACKDROPS[cfg.backdrop].dark).darker(page == Home ? 100 : 170) : QColor(Qt::black)); p.setTransform(fit()); p.setRenderHint(QPainter::SmoothPixmapTransform); p.drawImage(QRectF(0, 0, W, H), backdrop()); }
        p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        qreal e = 1 - (1 - slide) * (1 - slide);
        if (page != Home) p.translate((1 - e) * 60, 0);
        if (page == Home) paintHome(p); else if (page == Vehicle) paintVehicle(p);
        else if (page == About) paintAbout(p); else paintRows(p);
    }
    // Accueil a la maniere de l'iDrive 6 des MINI : barre laterale en arc, apercu choisi dans un grand cercle, ses
    // voisins de part et d'autre. Tout le decor fixe est dessine une fois en RGB opaque, puis simplement recopie.
    // QImage et jamais QPixmap : celle de la box a un champ de plus que Qt 5.3.2, toute instance deborderait.
    static QPointF hub() { return QPointF(584, 312); }
    enum { R = 178, SIDE_W = 118 };
    const QImage &backdrop() {
        if (page != Home) return plainBackdrop();
        QImage &pm = homeBack;
        if (pm.size() == scr) return pm;
        const Backdrop &b = BACKDROPS[cfg.backdrop];
        const QColor dark(b.dark), mid(b.mid), light(b.light);
        QImage im(scr, QImage::Format_RGB32); QPainter p(&im); p.scale(sx(), sy()); p.setRenderHint(QPainter::Antialiasing); p.setPen(Qt::NoPen);
        const QRectF all(0, 0, W, H);
        QLinearGradient g(0, 0, W * 0.8, H); g.setColorAt(0, dark); g.setColorAt(0.6, mid); g.setColorAt(1, dark.lighter(125)); p.fillRect(all, g);
        QRadialGradient glow(hub().x() - 60, H + 40, 560); QColor c = light; c.setAlpha(190); glow.setColorAt(0, c); c.setAlpha(0); glow.setColorAt(1, c); p.fillRect(all, glow);
        QPainterPath side; side.addRect(QRectF(0, 0, 400, H)); QPainterPath bulge; bulge.addEllipse(QPointF(W / 2, H / 2), cfg.dialW - cfg.safe - SIDE_W, cfg.dialH);
        QLinearGradient slate(0, 0, 0, H); slate.setColorAt(0, QColor(30, 50, 68, 235)); slate.setColorAt(1, QColor(38, 44, 58, 240)); p.fillPath(side.subtracted(bulge), slate);
        const QPointF o = hub(); const qreal rx = R * roundness(); QPainterPath ring, disc; ring.addEllipse(o, rx + 36, R + 38); disc.addEllipse(o, rx, R);
        QLinearGradient halo(o.x() - R, o.y() + R, o.x() + R, o.y() - R); c = light.lighter(118); c.setAlpha(165); halo.setColorAt(0, c); c.setAlpha(95); halo.setColorAt(1, c); p.fillPath(ring.subtracted(disc), halo);
        QLinearGradient in(0, o.y() - R, 0, o.y() + R); in.setColorAt(0, QColor((dark.red() + mid.red()) / 2, (dark.green() + mid.green()) / 2, (dark.blue() + mid.blue()) / 2)); in.setColorAt(0.5, mid); in.setColorAt(1, QColor::fromRgb((mid.red() + light.red()) / 2, (mid.green() + light.green()) / 2, (mid.blue() + light.blue()) / 2)); p.fillPath(disc, in);
        QPainterPath veil; veil.addEllipse(QPointF(o.x() + 40, o.y() - 104), 122, 130); p.fillPath(veil.intersected(ring), QColor(6, 40, 58, 78));
        QConicalGradient rim(o, 60); rim.setColorAt(0, light.lighter(135)); rim.setColorAt(0.35, light.lighter(170)); rim.setColorAt(0.7, light.lighter(150)); rim.setColorAt(1, light.lighter(135));
        p.setBrush(Qt::NoBrush); p.setPen(QPen(QBrush(rim), 5)); p.drawEllipse(o, rx + 1, R + 1);
        p.end();
        return pm = im;
    }
    static QImage loadPhoto(const QString &file, const QSize &box, Qt::AspectRatioMode mode) {
        QImageReader in(file); QSize s = in.size();
        if (!s.isValid()) return QImage();
        in.setScaledSize(s.scaled(box, mode));                                 // decodage reduit : une photo de 12 Mpx tient en memoire
        return in.read();
    }
    // Photo detouree (PNG transparent) : posee telle quelle. Photo ordinaire : recadree en rond.
    // Contours lisses : versions deja reduites avec moyenne de tous les pixels, le dernier ajustement restant faible.
    const QImage &shrunk(qreal px) {
        static QList<QImage> level; static qint64 of = 0;
        if (of != photo.cacheKey()) { of = photo.cacheKey(); level.clear(); level << photo.convertToFormat(QImage::Format_ARGB32_Premultiplied); }
        while (level.last().width() * 0.84 >= px && level.last().width() > 60) level << level[0].scaledToWidth(qRound(level.last().width() * 0.84), Qt::SmoothTransformation);
        int i = level.size() - 1; while (i > 0 && level[i].width() < px * 0.98) i--;
        return level[i];
    }
    void drawCar(QPainter &p, const QPointF &c, qreal w, bool center, qreal zoom = 1) {
        if (photo.isNull()) photo = loadPhoto(QFile::exists(PHOTO) ? PHOTO : PHOTO_STOCK, QSize(620, 620), Qt::KeepAspectRatio);
        if (photo.isNull()) return;
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        if (photo.hasAlphaChannel()) { qreal h = w * photo.height() / photo.width(); p.drawImage(QRectF(c.x() - w / 2, c.y() - h / 2, w, h), shrunk(w * p.worldTransform().m11())); return; }
        qreal d = (center ? 180 : 140) * zoom, k = qMin(photo.width(), photo.height());
        QPainterPath o; o.addEllipse(c, d / 2, d / 2); p.save(); p.setClipPath(o);
        p.drawImage(QRectF(c.x() - d / 2, c.y() - d / 2, d, d), photo, QRectF((photo.width() - k) / 2, (photo.height() - k) / 2, k, k)); p.restore();
        p.setBrush(Qt::NoBrush); p.setPen(QPen(QColor(255, 255, 255, 200), 3)); p.drawEllipse(c, d / 2, d / 2);
    }
    void importPhoto() {
        static const char *names[] = { "voiture.png", "voiture.jpg", "voiture.jpeg", "VOITURE.PNG", "VOITURE.JPG" };
        for (int i = 0; i < COUNT(USB); i++) for (int k = 0; k < COUNT(names); k++) {
            QImage im = loadPhoto(QString(USB[i]) + "/" + names[k], QSize(520, 520), Qt::KeepAspectRatio);
            if (im.isNull()) continue;
            notice = im.save(PHOTO, "PNG") ? T("photo importée") : T("enregistrement impossible");
            return;
        }
        notice = T("voiture.png ou .jpg introuvable sur la clé");
    }
    void reading(QStringList &out, CarData::Field f, int dec, const char *unit) {
        double v; if (car.value(f, v)) out << number(v, dec) + " " + QString::fromUtf8(unit);
    }
    // near : 1 au centre, 0 sur les cotes.
    void widget(QPainter &p, const Tile *t, qreal x, qreal near, qreal alpha) {
        p.save(); p.translate(x, 0); p.scale(roundness(), 1); p.translate(-x, 0); p.setOpacity(alpha);
        const bool on = near > 0.5; const QColor head = on ? cfg.color() : QColor(Qt::white);
        const qreal top = 172 - 6 * near, w = (x < W / 2 ? 164 : 160) + 110 * near;
        if (!on) { p.setPen(Qt::NoPen); p.setBrush(QColor(6, 62, 84, 95)); p.drawEllipse(QPointF(x, top), 28, 28); }
        glyph(p, t->id, QRectF(x - 17, top - 17, 34, 34), head);
        text(p, QRectF(x - w / 2, top + 22, w, 30), Qt::AlignCenter, upper(T(t->label)), 22, head, true);
        if (!qstrcmp(t->id, "vehicle")) {
            QStringList v;                                                      // jamais de valeur que la voiture n'envoie pas
            reading(v, CarData::Range, 0, "km"); reading(v, CarData::Speed, 0, "km/h");
            for (int i = 0; i < qMin(2, v.size()); i++) {
                const QString id = v[i].endsWith("km") ? "range" : "speed";
                glyph(p, id, QRectF(x - 76, 226 + 40 * i, 28, 28), Qt::white); text(p, QRectF(x - 36, 222 + 40 * i, 130, 36), Qt::AlignLeft | Qt::AlignVCenter, v[i], 27, Qt::white);
            }
            drawCar(p, QPointF(x, v.isEmpty() ? 336 : 376), 168 + 104 * near, on, v.isEmpty() ? 1.25 : 1);
        } else {
            const qreal d = 92 + 44 * near;
            for (int k = 7; k > 0; k -= 2) glyph(p, t->id, QRectF(x - d / 2 + k, 328 - d / 2 + k, d, d), QColor(4, 48, 66, 26));      // ombre portee
            glyph(p, t->id, QRectF(x - d / 2, 328 - d / 2, d, d), Qt::white);
            text(p, QRectF(x - w / 2, 408, w, 30), Qt::AlignCenter, T(t->info), 21, QColor(255, 255, 255, 200));
        }
        p.fillRect(QRectF(x - 32, 462 + 6 * near, 64, 3), QColor(255, 255, 255, 215));
        p.restore();
    }
    // Milieu de la bande, entre le bord utile du cadran et l'arc interieur; icone et texte centres ensemble sur ce point.
    static QPointF sidePos(int i) { const qreal y = H / 2 + (i - 2) * 94; return QPointF((leftAt(y) + leftAt(y, SIDE_W)) / 2, y); }
    void paintHome(QPainter &p) {
        for (int i = 0; i < COUNT(SIDE); i++) {
            QPointF c = sidePos(i); QColor k = side == i ? cfg.color() : QColor(255, 255, 255, 225);
            if (side == i) { p.setPen(Qt::NoPen); p.setBrush(QColor(255, 255, 255, 38)); p.drawEllipse(c, 45, 45); }
            glyph(p, SIDE[i].id, QRectF(c.x() - 17, c.y() - 30, 34, 34), k);
            text(p, QRectF(c.x() - 44, c.y() + 8, 88, 22), Qt::AlignCenter, upper(T(SIDE[i].label)), 15, k);
        }
        p.setBrush(Qt::NoBrush); p.setPen(QPen(QColor(255, 255, 255, side >= 0 ? 90 : 220), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const qreal ax = leftAt(H / 2, SIDE_W) + 8; QPainterPath arrow(QPointF(ax + 13, 287)); arrow.lineTo(ax, 300); arrow.lineTo(ax + 13, 313); p.drawPath(arrow);
        QStringList ids = cfg.visible(); const int n = ids.size();
        for (int k = -2; k <= 2; k++) {                                             // place -1, 0, 1; les autres entrent et sortent en fondu
            qreal at = k + pos, d = qAbs(at);
            if (d > 1.7 || (n < 5 && qAbs(k) > 1)) continue;
            qreal x = at < 0 ? hub().x() + at * 300 : hub().x() + at * 290;
            widget(p, tile(ids[((focus + k) % n + n) % n]), x, qMax(qreal(0), 1 - d), d <= 1 ? 1 : qMax(qreal(0), 1 - (d - 1) / qreal(0.7)));
        }
        QDateTime now = QDateTime::currentDateTime(); double v;
        QString s = uiLocale().toString(now.date(), lang == 10 ? QString::fromUtf8("M월 d일 ddd") : lang > 10 ? QString::fromUtf8("M月d日 ddd") : QString("ddd d MMM"));
        if (car.value(CarData::Outside, v)) s += QString::fromUtf8("    %1 °C").arg(number(v, 1));
        text(p, QRectF(400, 34, 362, 40), Qt::AlignRight | Qt::AlignVCenter, s, 23, QColor(255, 255, 255, 215));
        text(p, QRectF(772, 34, 88, 40), Qt::AlignRight | Qt::AlignVCenter, now.toString(cfg.clock24 ? "HH:mm" : "h:mm"), 28, Qt::white);
        p.setPen(Qt::NoPen);
        for (int i = 0; i < n; i++) { p.setBrush(i == focus ? QColor(Qt::white) : QColor(8, 62, 82, 220)); qreal r = i == focus ? 4.5 : 3.5; p.drawEllipse(QPointF(hub().x() + (i - (n - 1) / 2.0) * 16, 508), r, r); }
    }
    void title(QPainter &p, const char *t, const QString &hint = QString()) {
        glyph(p, "home", QRectF(162, 40, 32, 32), Qt::white);
        text(p, QRectF(208, 30, 440, 54), Qt::AlignLeft | Qt::AlignVCenter, upper(T(t)), 28, Qt::white, true);
        text(p, QRectF(230, 544, 564, 32), Qt::AlignCenter, hint, 21, QColor(255, 255, 255, 220));
        text(p, QRectF(756, 30, 110, 54), Qt::AlignRight | Qt::AlignVCenter, QTime::currentTime().toString(cfg.clock24 ? "HH:mm" : "h:mm"), 28, Qt::white, true);
        const qreal n = page == Vehicle || page == About ? 0 : rows().size();
        sideArc(p, 102, H - 66, true, n > 6 ? scroll / n : 0, n > 6 ? (scroll + 6) / n : 0);
    }
    void paintRows(QPainter &p) {
        switch (page) {
        case Settings: title(p, "Réglages", notice); break;
        case Tiles: title(p, "Tuiles de l'accueil", T("appui : afficher · gauche/droite : déplacer")); break;
        case Reverse: title(p, "Caméra de recul"); break;
        case Dial: title(p, "Forme du cadran");
            p.setBrush(Qt::NoBrush); p.setPen(QPen(cfg.color(), 5)); p.drawEllipse(QPointF(W / 2, H / 2), cfg.dialW - 3, cfg.dialH - 3);
            p.setPen(QPen(QColor(255, 255, 255, 120), 2, Qt::DashLine)); p.drawEllipse(QPointF(W / 2, H / 2), cfg.dialW - cfg.safe, cfg.dialH - cfg.safe);
            text(p, QRectF(206, 420, 640, 40), Qt::AlignLeft | Qt::AlignVCenter, T("Trait jaune : à caler au bord du compteur. Pointillés : limite des menus."), 25, Qt::white);
            break;
        case Margins: title(p, "Scrap de tout l'écran", marginsOk ? QString() : T("limitées à cette interface")); break;
        default: title(p, "Options cachées", T("effet après redémarrage de la box")); break;
        }
        QList<Row> r = rows();
        for (int i = scroll; i < qMin(scroll + 6, r.size()); i++) {
            QRectF b = rowRect(i - scroll); bool on = i == focus;
            if (on) p.fillRect(b.adjusted(0, 3, 0, -3), PALE);
            const QColor ink = on ? INK : QColor(Qt::white);
            const int room = r[i].value.isEmpty() ? 60 : qMin(330, QFontMetrics(font(25)).width(r[i].value) + 80);       // les langues longues prennent la place libre
            text(p, b.adjusted(26, 0, -room, 0), Qt::AlignLeft | Qt::AlignVCenter, r[i].label, 29, ink);
            if (page == Settings && i == 0) { p.setPen(Qt::NoPen); p.setBrush(cfg.color()); p.drawEllipse(QPointF(b.right() - 36, b.center().y()), 11, 11); b.adjust(0, 0, -36, 0); }
            text(p, b.adjusted(b.width() - 330, 0, -26, 0), Qt::AlignRight | Qt::AlignVCenter, r[i].value.isEmpty() && page == Settings ? QString::fromUtf8("›") : r[i].value, 25, ink);
        }
    }
    void gauge(QPainter &p, QPointF c, qreal r, CarData::Field k, double max, const char *unit) {
        double v = 0; bool ok = car.value(k, v);
        QRectF b(c.x() - r, c.y() - r, 2 * r, 2 * r);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 255, 255, 30), 18, Qt::SolidLine, Qt::RoundCap)); p.drawArc(b, 225 * 16, -270 * 16);
        if (ok && v > 0) { p.setPen(QPen(cfg.color(), 18, Qt::SolidLine, Qt::RoundCap)); p.drawArc(b, 225 * 16, -int(270 * 16 * qMin(1.0, v / max))); }
        text(p, b.adjusted(30, 20, -30, -20), Qt::AlignCenter, ok ? QString::number(qRound(v)) : QString::fromUtf8("–"), 66, ok ? Qt::white : QColor(255, 255, 255, 90));
        text(p, QRectF(b.x(), c.y() + 48, 2 * r, 30), Qt::AlignCenter, T(unit), 22, QColor(255, 255, 255, 150));
    }
    void paintVehicle(QPainter &p) {
        title(p, "Ma MINI");
        static const struct { CarData::Field k; const char *label, *unit; int dec; } c[] = {
            { CarData::Coolant, "Eau moteur", "°C", 0 }, { CarData::Outside, "Extérieur", "°C", 1 }, { CarData::Fuel, "Carburant", "L", 0 },
            { CarData::Range, "Autonomie", "km", 0 }, { CarData::Battery, "Batterie", "V", 1 } };
        double v; bool rpm = car.value(CarData::Rpm, v), speed = car.value(CarData::Speed, v); int rows = 0;
        for (int i = 0; i < COUNT(c); i++) rows += car.value(c[i].k, v);
        if (!rpm && !speed && !rows) {
            p.save(); p.translate(W / 2, 270); p.scale(roundness(), 1); drawCar(p, QPointF(0, 0), 460, true, 1.4); p.restore();
            text(p, QRectF(60, 440, W - 120, 40), Qt::AlignCenter, T("La voiture n'envoie aucune donnée exploitable à la box."), 25, Qt::white);
            return;
        }
        qreal left = rows ? 292 : 384;                                          // seulement ce qui arrive vraiment
        if (rpm) { gauge(p, QPointF(left, 290), 108, CarData::Rpm, 7000, "tr/min"); left += 256; }
        if (speed) gauge(p, QPointF(left, 290), 108, CarData::Speed, 240, "km/h");
        qreal x = rpm && speed ? 676 : rpm || speed ? 440 : 262;
        for (int i = 0, n = 0; i < COUNT(c); i++) {
            if (!car.value(c[i].k, v)) continue;
            QRectF b(x, 130 + n++ * 66, 900 - x > 500 ? 500 : 900 - x, 58);
            p.fillRect(QRectF(b.x(), b.bottom(), b.width(), 1), QColor(255, 255, 255, 40));
            text(p, b.adjusted(8, 0, -100, 0), Qt::AlignLeft | Qt::AlignVCenter, T(c[i].label), 22, QColor(255, 255, 255, 190));
            text(p, b.adjusted(122, 0, -8, 0), Qt::AlignRight | Qt::AlignVCenter, number(v, c[i].dec) + " " + QString::fromUtf8(c[i].unit), 25, Qt::white);
        }
        text(p, QRectF(180, 490, 664, 40), Qt::AlignCenter, T("Conversions BMW série E, à comparer au compteur."), 20, QColor(255, 255, 255, 150));
    }
    void paintAbout(QPainter &p) {
        title(p, "À propos");
        static const char *t[] = { "miniui, interface alternative pour BR551", "Base : firmware d'origine, applications inchangées",
                                   "En cas de plantage, l'interface d'origine reprend la main", "Appui : interface d'origine au prochain démarrage" };
        for (int i = 0; i < COUNT(t); i++) text(p, QRectF(190, 130 + i * 56, 690, 40), Qt::AlignLeft | Qt::AlignVCenter, T(t[i]), 26, QColor(255, 255, 255, i ? 170 : 255));
        if (stockNext) text(p, QRectF(190, 400, 690, 50), Qt::AlignLeft | Qt::AlignVCenter, T("✓ Prochain démarrage : interface d'origine"), 28, cfg.color());
    }

    // ---- tactile (dalle GT9xx ou evenements souris du MCU)
    int hit(const QPoint &pos) const {
        QPointF q = fit().inverted().map(QPointF(pos));
        if (page == Home) {                                          // 100+i : barre laterale; 0, 1, 2 : gauche, centre, droite
            if (q.x() < leftAt(q.y(), SIDE_W)) { for (int i = 0; i < COUNT(SIDE); i++) if (qAbs(q.y() - sidePos(i).y()) < 52) return 100 + i; return -1; }
            return q.x() < hub().x() - R - 20 ? 0 : q.x() > hub().x() + R + 20 ? 2 : 1;
        }
        else for (int i = 0; i < 6 && scroll + i < count(); i++) if (rowRect(i).contains(q)) return scroll + i;
        return -1;
    }
    void mousePressEvent(QMouseEvent *e) { pressAt = e->pos(); pressed = hit(e->pos()); if (pressed >= 0 && page != Home) { focus = pressed; update(); } }
    void mouseReleaseEvent(QMouseEvent *e) {
        QPoint d = e->pos() - pressAt;
        if (page == Home && qAbs(d.x()) > 60) { side = -1; move(d.x() < 0 ? 1 : -1); return; }
        if (page != Home && d.x() > 160) { back(); return; }                 // balayage vers la droite : retour
        if (page != Home && qAbs(d.y()) > 60) { int m = qMax(0, count() - 6); scroll = qBound(0, scroll - d.y() / 60, m); focus = qBound(scroll, focus, scroll + 5); update(); return; }
        if (page == Vehicle) { back(); return; }
        if (page == About) { activate(); return; }
        if (pressed >= 0 && hit(e->pos()) == pressed) {
            if (page != Home) { focus = pressed; activate(); }
            else if (pressed >= 100) { side = pressed - 100; activate(); side = -1; }
            else { side = -1; if (pressed == 1) activate(); else move(pressed - 1); }
        }
        pressed = -1;
    }
};
static Shell *shell = 0;

// ---------------------------------------------------------------- camera de recul
// Champs de ReverseTrackWidget remplis par son change() : +0x18 angle volant 0..68 (34 = droit),
// +0x1c radars presents, +0x20 4 capteurs avant, +0x24 4 arriere; 0 = tout pres, 31 = rien detecte.
static void paintReverse(QWidget *w) {
    const char *o = reinterpret_cast<const char *>(w);
    int angle = *reinterpret_cast<const int *>(o + 0x18);
    bool present = *reinterpret_cast<const int *>(o + 0x1c) != 0;
    // Echelle : 0..31 sur les BMW; sinon change() borne a 6/8/8/6 devant et 4/11/11/4 derriere.
    typedef bool (*IsBmw)(); static IsBmw isBmw = sym<IsBmw>("_ZN14spappframework11KnobManager7isHWBMWEv");
    static const int caps[8] = { 6, 8, 8, 6, 4, 11, 11, 4 };
    bool bmw = !isBmw || isBmw(); int near_[8];
    for (int i = 0; i < 8; i++) { int v = reinterpret_cast<const uchar *>(o + 0x20)[i]; near_[i] = qMin(31, bmw ? v : v * 31 / caps[i]); }
    const int *front = near_, *rear = near_ + 4;
    QPainter p(w); p.setRenderHint(QPainter::Antialiasing);
    const QRectF cam = cameraBox(); const QTransform screen = QTransform::fromScale(w->width() / qreal(W), w->height() / qreal(H));
    const QTransform video = QTransform::fromScale(cam.width() / W, cam.height() / H) * QTransform::fromTranslate(cam.x(), cam.y()) * screen;
    p.setTransform(video); QPainterPath clip; clip.addRect(QRectF(0, 0, W, H)); p.setClipPath(clip);
    if (cfg.track) {
        // Comme l'ID6 : gabarit fixe en vert, trajectoire selon le volant en rouge.
        const qreal bend = qBound(-1.0, (angle - 34) / 34.0, 1.0); const int N = 24;
        for (int curve = 0; curve < 2; curve++) {
            if (curve && qAbs(bend) < 0.05) break;
            for (int s = -1; s <= 1; s += 2) {
                QPainterPath l; QPointF q;
                for (int i = 0; i < N; i++) {
                    const qreal a = i / qreal(N), half = 340 * (1 - 0.64 * a);
                    q = QPointF(512 + s * half + (curve ? bend * 330 * a * a : 0), 566 + cfg.guide - 310 * a);
                    if (i) l.lineTo(q); else l.moveTo(q);
                    if (!curve && (i == 7 || i == 15)) { l.lineTo(q - QPointF(s * 34, 0)); l.moveTo(q); }
                }
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(QColor(0, 0, 0, 100), 11, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(l);
                p.setPen(QPen(curve ? QColor(214, 40, 52) : QColor(40, 190, 96), 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(l);
            }
        }
    }
    if (cfg.radar) {                                                            // voiture vue de dessus, a droite de l'image
        p.setClipping(false); p.setTransform(screen); p.translate(cfg.full ? 870 : 878, 300); p.scale(0.7 * roundness(), 0.7); const QPointF c(0, 0);
        static const QColor zone[4] = { QColor(132, 204, 70), QColor(250, 204, 48), QColor(247, 140, 40), QColor(226, 44, 48) };
        for (int side = cfg.front ? 0 : 1; side < 2 && present; side++)      // sans radars avant : arriere seul
        for (int i = 0; i < 4; i++) {
            const int v = (side ? rear : front)[i], level = v >= 31 ? 0 : 4 - v / 8;      // anneaux allumes, de l'exterieur vers la voiture
            const QPointF o2(c.x(), c.y() + (side ? 34 : -34));
            for (int ring = 0; ring < 4; ring++) {
                const qreal rad = 134 - ring * 19; const QRectF b(o2.x() - rad, o2.y() - rad, 2 * rad, 2 * rad);
                const int start = side ? 222 + i * 24 : 138 - (i + 1) * 24;                 // de gauche a droite vus du dessus
                p.setBrush(Qt::NoBrush); p.setPen(QPen(ring < level ? zone[ring] : QColor(150, 232, 236, 105), 16, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(b, start * 16, 24 * 16);
            }
        }
        p.setPen(Qt::NoPen); p.setBrush(QColor(0, 0, 0, 60)); p.drawRoundedRect(QRectF(c.x() - 41, c.y() - 80, 82, 166), 26, 26);
        QLinearGradient body(c.x() - 37, 0, c.x() + 37, 0); body.setColorAt(0, QColor(18, 20, 26)); body.setColorAt(0.5, QColor(66, 72, 84)); body.setColorAt(1, QColor(18, 20, 26));
        p.setBrush(body); p.drawRoundedRect(QRectF(c.x() - 37, c.y() - 82, 74, 164), 25, 25);
        p.setBrush(QColor(28, 34, 44)); p.drawRoundedRect(QRectF(c.x() - 31, c.y() - 40, 62, 112), 14, 14);
        p.setBrush(QColor(240, 243, 246)); p.drawRoundedRect(QRectF(c.x() - 26, c.y() - 18, 52, 76), 11, 11);
        p.setBrush(QColor(255, 246, 214)); p.drawEllipse(QPointF(c.x() - 25, c.y() - 68), 6, 8); p.drawEllipse(QPointF(c.x() + 25, c.y() - 68), 6, 8);
        p.setBrush(QColor(206, 34, 34)); p.drawRect(QRectF(c.x() - 34, c.y() + 68, 9, 8)); p.drawRect(QRectF(c.x() + 25, c.y() + 68, 9, 8));
    }
}

// ---------------------------------------------------------------- points d'accroche
#define M_KEY "_ZN14spappframework11KnobManager10onKeyEventEii"
typedef void (*Key)(void *, int, int);
HOOK(void, hook_key, (void *self, int key, int state), M_KEY) {
    NEXT(Key, M_KEY);
    if (shell && shell->active() && shell->key(key, state)) return;
    if (next) next(self, key, state);
}

// Retourne vrai si la trame est a nous seuls. L'original n'exploite que 0x663 et lance 4 shells par trame pour le log.
static bool canFrame(int type, int id, int bus, int d1, int d2) {
    if (type != 0x1f) return false;
    car.feed(id, d1, d2); canPoll.got(id, car.clock.elapsed());
    static QMutex m; QMutexLocker l(&m);
    static FILE *log = 0; static int tries = 0; static qint64 flushed = 0;
    if (!log && tries++ % 200 == 0) for (int i = 0; i < 4 && !log; i++) if (access(USB[i], W_OK) == 0) log = fopen((QByteArray(USB[i]) + "/can.log").constData(), "a");
    qint64 now = car.clock.elapsed();
    if (log) {
        bool ok = fprintf(log, "%lld %03X %d %08X%08X\n", (long long)now, id, bus, uint(d1), uint(d2)) > 0;
        if (now - flushed > 2000) { flushed = now; ok = fflush(log) == 0; }
        if (!ok) { fclose(log); log = 0; }                                     // cle retiree
    }
    return id != 0x663;
}
#define M_MSG "_ZN14spappframework11KnobManager11updateUpMsgEiiiii"
#define M_MSG8 "_ZThn8_N14spappframework11KnobManager11updateUpMsgEiiiii"
typedef void (*Msg)(void *, int, int, int, int, int);
HOOK(void, hook_msg, (void *self, int t, int a, int b, int c, int d), M_MSG) { NEXT(Msg, M_MSG); if (!canFrame(t, a, b, c, d) && next) next(self, t, a, b, c, d); }
HOOK(void, hook_msg8, (void *self, int t, int a, int b, int c, int d), M_MSG8) { NEXT(Msg, M_MSG8); if (!canFrame(t, a, b, c, d) && next) next(self, t, a, b, c, d); }

// CarPlay : nom de l'icone qui ramene au menu ("Car" ou "Home" selon la version). L'image est dans carplay_config.xml.
#define M_XML "_ZN12GPCustConfig13modifyXmlFileE7QStringS0_11QStringList"
typedef int (*Xml)(QString, QString, QStringList);
HOOK(int, hook_xml, (QString from, QString to, QStringList l), M_XML) {
    NEXT(Xml, M_XML); static const QString key = "property.oemIcon.oemIconLabel.value:";
    for (int i = 0; i < l.size(); i++) if (l[i].startsWith(key)) l[i] = key + "MINI";
    return next ? next(from, to, l) : 0;
}

// Langue choisie dans la box : SysLanguage charge ":/lang/lang_xx" puis installe son traducteur, le notre repasse devant.
#define M_LOAD "_ZN11QTranslator4loadERK7QStringS2_S2_S2_"
typedef bool (*Load)(QTranslator *, const QString &, const QString &, const QString &, const QString &);
HOOK(bool, hook_load, (QTranslator *self, const QString &f, const QString &a, const QString &b, const QString &c), M_LOAD) {
    NEXT(Load, M_LOAD); const int at = f.indexOf("lang_");
    if (at >= 0) { const QString code = f.mid(at + 5, 2); lang = 1; for (int i = 0; i < COUNT(LANGS); i++) if (code == LANGS[i]) lang = i; }
    return next && next(self, f, a, b, c);
}
#define M_INST "_ZN16QCoreApplication17installTranslatorEP11QTranslator"
typedef bool (*Inst)(QTranslator *);
HOOK(bool, hook_inst, (QTranslator *t), M_INST) {
    NEXT(Inst, M_INST); static French *ours = 0; if (!next) return false;
    const bool ok = next(t); if (ours) QCoreApplication::removeTranslator(ours); else ours = new French;
    next(ours); if (shell) shell->update(); return ok;
}

// Fond : bleu partout, sauf la fenetre de la camera. L'original y laisse du noir tant que l'image n'est pas prete (octet +24).
HOOK(void, hook_revbg, (QWidget *self, QPaintEvent *), "_ZN23ReverseBackgroundWidget10paintEventEP11QPaintEvent") {
    if (dialScreen(self->size())) scr = self->size();
    QPainter p(self); p.setRenderHint(QPainter::Antialiasing);
    const bool wait = reinterpret_cast<const char *>(self)[24]; const QRectF cam = cameraBox();
    if (cfg.full) { p.setCompositionMode(QPainter::CompositionMode_Source); p.fillRect(self->rect(), wait ? QColor(Qt::black) : QColor(Qt::transparent)); return; }
    p.drawImage(self->rect(), plainBackdrop());
    p.scale(self->width() / qreal(W), self->height() / qreal(H));
    p.setPen(QPen(QColor(134, 250, 246), 4)); p.setBrush(Qt::NoBrush); p.drawRoundedRect(cam.adjusted(-2, -2, 2, 2), 24, 24);
    p.setCompositionMode(QPainter::CompositionMode_Source); p.setPen(Qt::NoPen); p.setBrush(wait ? QColor(Qt::black) : QColor(Qt::transparent)); p.drawRoundedRect(cam, 22, 22);
}
// A chaque marche arriere, le firmware place l'image par cette fonction : on lui donne notre fenetre.
#define M_CAM "_ZN15CameraWindowMng12enterReverseE5QRect"
typedef int (*Cam)(QRect);
HOOK(int, hook_cam, (QRect r), M_CAM) {
    NEXT(Cam, M_CAM);
    const QRect ours = px(cameraBox()); if (!cfg.full && dialScreen(QSize(r.right() + 1, r.bottom() + 1))) r = QRect(ours.x() & ~1, ours.y() & ~1, ours.width() & ~7, ours.height() & ~1);
    return next ? next(r) : 0;
}

HOOK(void, hook_track, (QWidget *self, QPaintEvent *), "_ZN18ReverseTrackWidget10paintEventEP11QPaintEvent") { paintReverse(self); }

struct Watcher : QObject {
    Watcher() { startTimer(50); }
    void timerEvent(QTimerEvent *) { canPoll.tick(shell && shell->wantsCar(), car.clock.elapsed()); }
    bool eventFilter(QObject *o, QEvent *e) {
        if ((e->type() == QEvent::Show || e->type() == QEvent::Move || e->type() == QEvent::Resize) && o->isWidgetType()) {
            fitStock(static_cast<QWidget *>(o));
        }
        if (e->type() == QEvent::Show && o->isWidgetType() && !qstrcmp(o->metaObject()->className(), "HomeView") && (!shell || shell->parent() != o)) {
            Shell *mine = shell = new Shell(static_cast<QWidget *>(o));
            if (qApp->font().family() != "Mini UI") { QFont f = qApp->font(); f.setFamily("Mini UI"); QApplication::setFont(f); }         // HomeView est recree a chaque retour
            QObject::connect(mine, &QObject::destroyed, [mine] { if (shell == mine) shell = 0; });
        }
        return false;
    }
};
static void start() {
    cfg.load();
    QFontDatabase::addApplicationFont("/application/etc/miniui/Mukta-500.ttf"); QFontDatabase::addApplicationFont("/application/etc/miniui/Mukta-600.ttf");
    QFont::insertSubstitution("Mini UI", "Droid Sans Fallback");                 // chinois, coreen, russe
    qApp->installEventFilter(new Watcher);
    QTimer *clock = new QTimer(qApp);                                            // heure des en-tetes d'origine
    QObject::connect(clock, &QTimer::timeout, [] { static int last = -1; int m = QTime::currentTime().minute(); if (m == last) return; last = m;
        QWidgetList l = QApplication::allWidgets(); for (int i = 0; i < l.size(); i++) if (l[i]->isVisible() && l[i]->objectName() == "background") l[i]->update(); }); clock->start(2000);
    QTimer *ok = new QTimer(qApp); ok->setSingleShot(true);
    QObject::connect(ok, &QTimer::timeout, [] { if (!shell || !shell->isStockNext()) unlink(FAIL); }); ok->start(20000);   // demarrage reussi
}
Q_COREAPP_STARTUP_FUNCTION(start)
__attribute__((constructor)) static void once() { unsetenv("LD_PRELOAD"); }    // pas dans les processus enfants
