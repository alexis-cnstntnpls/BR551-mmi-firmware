// miniui : interface moderne posee sur le Launcher d'origine, sans modifier ses binaires.
//
// Chargee par LD_PRELOAD (voir launcher.sh). Elle
//   - couvre l'ecran d'accueil (HomeView) par un accueil, une page vehicule et des reglages;
//   - redessine les guides et radars de la camera de recul (ReverseTrackWidget);
//   - lit les trames CAN relayees par le MCU (KnobManager::updateUpMsg, type 0x1f).
// Tout le reste (CarPlay, telephone, camera...) reste le code d'origine, lance par son propre slot.
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>
#include <QtGui/QMouseEvent>
#include <QtCore/QDateTime>
#include <QtCore/QFile>
#include <QtCore/QLocale>
#include <QtCore/QSettings>
#include <QtCore/QTimer>
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
#include <unistd.h>
#include "car.h"
#include "glyphs.h"

extern "C" { __attribute__((visibility("hidden"))) void *__dso_handle = &__dso_handle; }   // lie sans crtbegin
CarData car;
static const int W = 1024, H = 600;                    // canevas d'origine (runtime.cfg)
static const char INI[] = "/media/flash/nvm/Sunplus/miniui.ini";
static const char FAIL[] = "/media/flash/nvm/miniui.fail";

template <class F> static F sym(const char *name, void *from = RTLD_DEFAULT) { return reinterpret_cast<F>(dlsym(from, name)); }

// ---------------------------------------------------------------- reglages
struct Accent { const char *name; QRgb color; };
static const Accent ACCENTS[] = { { "Orange", 0xffff8a1f }, { "Rouge", 0xffff4d4d }, { "Bleu", 0xff4da3ff },
                                  { "Vert", 0xff3ddc97 }, { "Jaune", 0xffffd23f }, { "Blanc", 0xffe8ecf1 } };
struct Backdrop { const char *name; QRgb top, bottom; };
static const Backdrop BACKDROPS[] = { { "Nuit", 0xff10141b, 0xff05070a }, { "Graphite", 0xff2a2e35, 0xff14161a },
                                      { "Vert anglais", 0xff0f3029, 0xff06120f }, { "Bleu profond", 0xff12294a, 0xff060d1a },
                                      { "Noir", 0xff000000, 0xff000000 } };
#define COUNT(a) int(sizeof(a) / sizeof((a)[0]))

struct Tile { const char *id, *label, *activity; bool shown; };   // activity vide : page interne
static const Tile TILES[] = {
    { "carplay", "CarPlay", "startcarplay", true },      { "androidauto", "Android Auto", "launchgoogleauto", true },
    { "music", "Musique", "btMusicMode", true },         { "phone", "Téléphone", "btphone", true },
    { "camera", "Caméra", "camera", true },              { "vehicle", "Véhicule", "", true },
    { "settings", "Réglages", "", true },                { "origin", "Écran MINI", "exit", true },
    { "usb", "USB", "usb", false },                      { "airplay", "AirPlay", "airplay", false },
    { "aux", "Entrée AUX", "auxin", false },             { "autolink", "Autolink", "launchautolink", false },
    { "youtube", "YouTube", "youtube", false },          { "hicar", "HiCar", "hicar", false },
    { "carlife", "CarLife", "launchcarlife", false },    { "iosmirror", "Recopie iPhone", "launchiosmirror", false },
};
static const Tile *tile(const QString &id) { for (int i = 0; i < COUNT(TILES); i++) if (id == TILES[i].id) return &TILES[i]; return 0; }

struct Config {
    int accent, backdrop, left, right, top, bottom, guide;
    bool clock24, animate, radar, track, full;
    QStringList order, shown;
    void load() {
        QSettings s(INI, QSettings::IniFormat);
        accent = qBound(0, s.value("accent", 0).toInt(), COUNT(ACCENTS) - 1);
        backdrop = qBound(0, s.value("fond", 0).toInt(), COUNT(BACKDROPS) - 1);
        clock24 = s.value("horloge24", true).toBool(); animate = s.value("animations", true).toBool();
        radar = s.value("recul/radar", true).toBool(); track = s.value("recul/trajectoire", true).toBool();
        full = s.value("recul/pleinecran", false).toBool();
        guide = qBound(-120, s.value("recul/hauteur", 0).toInt(), 120);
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
        s.setValue("recul/radar", radar); s.setValue("recul/trajectoire", track); s.setValue("recul/hauteur", guide); s.setValue("recul/pleinecran", full);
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
    static void set(const char *n, bool v) {
        typedef void (*Save)(const QString &, const QVariant &, const QString &);
        static Save save = sym<Save>("_ZN15DataSaveControl15saveSettingDataERK7QStringRK8QVariantS2_");
        if (save) save(key(n), v, QString());
    }
};
struct StockSwitch { const char *name, *label; };
static const StockSwitch SWITCHES[] = {
    { "MINIAdaptation", "Adaptation écran MINI" },        { "MiniTouchPad", "Pavé tactile MINI" },
    { "TurnOnFullScreen", "Recul en plein écran" },       { "TurnOnTrack", "Trajectoire d'origine" },
    { "TurnOnRadar", "Radars d'origine" },                { "CanDialog", "Alerte erreur CAN" },
    { "CPAutoNight", "CarPlay : mode nuit auto" },        { "EnableCPUpDownKey", "CarPlay : touches haut/bas" },
    { "CPVolFromKnob", "CarPlay : volume à la molette" }, { "MaxFps30", "CarPlay : limiter à 30 images/s" },
    { "AutoBacklight", "Rétroéclairage auto" },           { "Bongiovi", "Traitement audio Bongiovi" },
    { "SPHiCar", "Service HiCar" },                       { "SPCarlife", "Service CarLife" },
    { "SPIosMirror", "Service recopie iPhone" },          { "SPAutoLink", "Service Autolink" },
    { "SPAirPlay", "Service AirPlay" },                   { "YTshow", "YouTube" },
};

// ---------------------------------------------------------------- pages
class Shell : public QWidget {
public:
    enum Page { Home, Vehicle, CanLog, Settings, Tiles, Reverse, Margins, Hidden, About };
    Shell(QWidget *home) : QWidget(home), view(home), page(Home), focus(0), scroll(0), moving(false), marginsOk(true), stockNext(false), confirm(0), pressed(-1), slide(1) {
        setObjectName("miniui"); setAttribute(Qt::WA_OpaquePaintEvent);
        setGeometry(home->rect());
        marginsOk = applyMargins(size());
        tick.setInterval(250); connect(&tick, &QTimer::timeout, [this] { onTick(); }); tick.start();
        anim.setInterval(33); connect(&anim, &QTimer::timeout, [this] { slide += 0.2; if (slide >= 1) { slide = 1; anim.stop(); } update(); });
        show(); raise();
    }
    // La molette ne nous revient que si rien (dialogue, camera, menu) n'est affiche par-dessus.
    bool active() const { return isVisible() && QApplication::widgetAt(mapToGlobal(rect().center())) == this; }

    bool isStockNext() const { return stockNext; }

    bool key(int k, int state) {                        // codes de KnobManager::onKeyEvent; action au relachement
        if (k == 3 && page == Home) return false;
        if (k > 9 || k == 2 || k == 5) return false;
        if (state != 0) return true;
        switch (k) {
        case 0: move(-1); break;
        case 1: move(1); break;
        case 3: back(); break;
        case 4: activate(); break;
        case 6: page == Home ? move(-1) : adjust(-1); break;
        case 7: page == Home ? move(1) : adjust(1); break;
        case 8: move(page == Home ? -4 : -1); break;
        case 9: move(page == Home ? 4 : 1); break;
        }
        return true;
    }

protected:
    QWidget *view; Page page; int focus, scroll; bool moving, marginsOk, stockNext; int confirm; int pressed; QPoint pressAt; qreal slide;
    QTimer tick, anim; int old[4]; QString lastMinute; uint lastTotal;

    struct Row { QString label, value; };
    QList<Row> rows() const {
        QList<Row> r;
#define ROW(l, v) do { Row x; x.label = QString::fromUtf8(l); x.value = v; r << x; } while (0)
        const QString yes = "Oui", no = "Non";
        switch (page) {
        case Settings:
            ROW("Couleur d'accent", QString::fromUtf8(ACCENTS[cfg.accent].name));
            ROW("Fond", QString::fromUtf8(BACKDROPS[cfg.backdrop].name));
            ROW("Horloge 24 h", cfg.clock24 ? yes : no);
            ROW("Animations", cfg.animate ? yes : no);
            ROW("Tuiles de l'accueil", QString::fromUtf8("%1 affichées").arg(cfg.visible().size()));
            ROW("Scrap : marges de tout l'écran", QString("%1 / %2 / %3 / %4").arg(cfg.left).arg(cfg.top).arg(cfg.right).arg(cfg.bottom));
            ROW("Caméra de recul", QString());
            ROW("Fonctions cachées", QString());
            ROW("Réglages d'origine de la box", QString());
            ROW("À propos", QString());
            break;
        case Tiles:
            for (int i = 0; i < cfg.order.size(); i++)
                ROW(tile(cfg.order[i])->label, moving && i == focus ? QString::fromUtf8("▲ déplacer ▼") : cfg.shown.contains(cfg.order[i]) ? QString::fromUtf8("Affichée") : QString::fromUtf8("Masquée"));
            break;
        case Reverse:
            ROW("Trajectoire dynamique", cfg.track ? yes : no);
            ROW("Radars", cfg.radar ? yes : no);
            ROW("Hauteur des guides", QString::number(cfg.guide));
            ROW("Image en plein écran", cfg.full ? yes : no);
            break;
        case Margins:
            ROW("Gauche", QString::number(cfg.left)); ROW("Haut", QString::number(cfg.top));
            ROW("Droite", QString::number(cfg.right)); ROW("Bas", QString::number(cfg.bottom));
            ROW("Tout remettre à zéro", QString());
            ROW("Garder ces marges", confirm ? QString::fromUtf8("retour auto dans %1 s").arg((confirm + 3) / 4) : QString());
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

    int count() const { return page == Home ? cfg.visible().size() : page == Vehicle || page == CanLog || page == About ? 1 : rows().size(); }
    void open(Page p) { page = p; focus = scroll = 0; moving = false; slide = cfg.animate ? 0 : 1; if (cfg.animate) anim.start(); update(); }
    void back() {
        if (moving) { moving = false; cfg.save(); update(); return; }
        if (page == Margins) { if (confirm) revert(); open(Settings); focus = 5; return; }
        Page from = page;
        open(page == CanLog ? Vehicle : page == Tiles || page == Reverse || page == Hidden || page == About ? Settings : Home);
        if (from == Tiles) focus = 4; else if (from == Reverse) focus = 6; else if (from == Hidden) focus = 7; else if (from == About) focus = 9;
        else if (page == Home) focus = qMax(0, cfg.visible().indexOf(from == Settings ? "settings" : "vehicle"));
    }
    void move(int d) {
        if (page == Vehicle) { open(CanLog); return; }
        if (page == CanLog) { open(Vehicle); return; }
        int n = count(), f = focus + d;
        if (f < 0 || f >= n) { if (qAbs(d) > 1) return; f = qBound(0, f, n - 1); }
        if (moving && f != focus) cfg.order.move(focus, f);
        focus = f; reveal(); update();
    }
    void reveal() { if (page == Home) scroll = focus / 8 * 8; else { if (focus < scroll) scroll = focus; if (focus > scroll + 5) scroll = focus - 5; } }

    void activate() {
        if (page == Home) {
            const Tile *t = tile(cfg.visible().value(focus));
            if (!t) return;
            if (!qstrcmp(t->id, "vehicle")) open(Vehicle);
            else if (!qstrcmp(t->id, "settings")) open(Settings);
            else launch(t->activity);
            return;
        }
        if (page == Settings) switch (focus) {
            case 4: open(Tiles); return;
            case 5: old[0] = cfg.left; old[1] = cfg.top; old[2] = cfg.right; old[3] = cfg.bottom; open(Margins); return;
            case 6: open(Reverse); return;
            case 7: open(Hidden); return;
            case 8: launch("setup"); return;
            case 9: open(About); return;
        }
        if (page == Tiles) { // appui : afficher/masquer; gauche/droite : deplacer
            if (moving) { moving = false; cfg.save(); update(); return; }
            QString id = cfg.order.value(focus);
            if (cfg.shown.contains(id)) { if (id != "settings") cfg.shown.removeAll(id); } else cfg.shown << id;
            cfg.save(); update(); return;
        }
        if (page == Margins && focus == 4) { cfg.left = cfg.top = cfg.right = cfg.bottom = 0; confirm = 0; marginsOk = applyMargins(size()); cfg.save(); update(); return; }
        if (page == Margins && focus == 5) { confirm = 0; cfg.save(); back(); return; }
        if (page == Vehicle || page == CanLog) { move(1); return; }
        if (page == About) { stockNext = !stockNext; if (FILE *f = fopen(FAIL, "w")) { fputs(stockNext ? "3\n" : "0\n", f); fclose(f); } update(); return; }   // lu par launcher.sh
        adjust(1);
    }
    void adjust(int d) {
        switch (page) {
        case Settings:
            if (focus == 0) cfg.accent = (cfg.accent + d + COUNT(ACCENTS)) % COUNT(ACCENTS);
            else if (focus == 1) cfg.backdrop = (cfg.backdrop + d + COUNT(BACKDROPS)) % COUNT(BACKDROPS);
            else if (focus == 2) cfg.clock24 = !cfg.clock24;
            else if (focus == 3) cfg.animate = !cfg.animate;
            else return;
            break;
        case Tiles: moving = !moving; update(); return;
        case Reverse:
            if (focus == 0) cfg.track = !cfg.track; else if (focus == 1) cfg.radar = !cfg.radar;
            else if (focus == 3) cfg.full = !cfg.full;
            else { cfg.guide += 10 * d; if (cfg.guide > 120) cfg.guide = -120; if (cfg.guide < -120) cfg.guide = 120; }
            break;
        case Margins: {
            if (focus > 3) return;
            int *m[4] = { &cfg.left, &cfg.top, &cfg.right, &cfg.bottom };
            *m[focus] += 4 * d; if (*m[focus] > 148) *m[focus] = 0; if (*m[focus] < 0) *m[focus] = 0;
            marginsOk = applyMargins(size()); confirm = 60; update(); return; }      // enregistre seulement apres confirmation
        case Hidden: {
            int i = switches().value(focus, -1); if (i < 0) return;
            Stock::set(SWITCHES[i].name, !Stock::get(SWITCHES[i].name).toBool()); update(); return; }
        default: move(d); return;
        }
        cfg.save(); update();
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
        if ((page == Vehicle || page == CanLog) && total != lastTotal) { lastTotal = total; update(); }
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
        QRectF r = rect();                                  // pages dessinees en 1024x600, centrees si l'ecran a un autre format
        if (!marginsOk) r.adjust(cfg.left, cfg.top, -cfg.right, -cfg.bottom);
        qreal k = qMin(r.width() / W, r.height() / H);
        QTransform t; t.translate(r.center().x() - W * k / 2, r.center().y() - H * k / 2); t.scale(k, k);
        return t;
    }
    static QFont font(int px) { QFont f("Droid Sans"); f.setPixelSize(px); return f; }
    static void text(QPainter &p, const QRectF &r, int flags, const QString &s, int px, const QColor &c) {
        QFont f = font(px);
        while (px > 12 && QFontMetrics(f).width(s) > r.width()) f.setPixelSize(--px);       // jamais de texte rogne
        p.setFont(f); p.setPen(c); p.drawText(r, flags, s);
    }
    QRectF tileRect(int i) const { return QRectF(316 + (i % 4) * 172, 60 + (i / 4) * 244, 156, 228); }
    QRectF rowRect(int i) const { return QRectF(60, 112 + i * 76, W - 120, 66); }

    void paintEvent(QPaintEvent *) {
        QPainter p(this);
        QLinearGradient g(0, 0, 0, height());
        g.setColorAt(0, QColor(BACKDROPS[cfg.backdrop].top)); g.setColorAt(1, QColor(BACKDROPS[cfg.backdrop].bottom));
        p.fillRect(rect(), marginsOk ? QBrush(g) : QBrush(Qt::black));
        if (!marginsOk) p.fillRect(rect().adjusted(cfg.left, cfg.top, -cfg.right, -cfg.bottom), g);
        p.setTransform(fit());
        p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        qreal e = 1 - (1 - slide) * (1 - slide);
        p.translate((1 - e) * 60, 0);
        if (page == Home) paintHome(p); else if (page == Vehicle) paintVehicle(p); else if (page == CanLog) paintCan(p);
        else if (page == About) paintAbout(p); else paintRows(p);
    }
    void paintHome(QPainter &p) {
        QDateTime now = QDateTime::currentDateTime();
        QLocale fr(QLocale::French);
        text(p, QRectF(40, 150, 250, 110), Qt::AlignLeft | Qt::AlignVCenter, now.toString(cfg.clock24 ? "HH:mm" : "h:mm"), 96, Qt::white);
        text(p, QRectF(42, 262, 250, 34), Qt::AlignLeft | Qt::AlignVCenter, fr.toString(now.date(), "dddd d MMMM"), 26, QColor(255, 255, 255, 170));
        p.fillRect(QRectF(44, 318, 56, 4), cfg.color());
        double v;
        if (car.value(CarData::Outside, v)) text(p, QRectF(42, 340, 250, 34), Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8("%1 °C dehors").arg(v, 0, 'f', 1), 26, QColor(255, 255, 255, 170));
        QStringList ids = cfg.visible();
        for (int i = scroll; i < qMin(scroll + 8, ids.size()); i++) {
            const Tile *t = tile(ids[i]); QRectF r = tileRect(i - scroll); bool on = i == focus;
            p.setPen(on ? QPen(cfg.color(), 4) : QPen(QColor(255, 255, 255, 20), 1));
            p.setBrush(QColor(255, 255, 255, on ? 34 : 16)); p.drawRoundedRect(r, 24, 24);
            glyph(p, ids[i], QRectF(r.center().x() - 38, r.y() + 44, 76, 76), on ? cfg.color() : QColor(235, 238, 242));
            text(p, r.adjusted(10, 146, -10, -26), Qt::AlignCenter, QString::fromUtf8(t->label), 23, on ? Qt::white : QColor(255, 255, 255, 190));
        }
        int pages = (ids.size() + 7) / 8;
        p.setPen(Qt::NoPen);
        for (int i = 0; pages > 1 && i < pages; i++) { p.setBrush(i == scroll / 8 ? cfg.color() : QColor(255, 255, 255, 60)); p.drawEllipse(QPointF(652 + (i - (pages - 1) / 2.0) * 24, 568), 5, 5); }
    }
    void title(QPainter &p, const char *t, const QString &hint = QString()) {
        text(p, QRectF(60, 28, 560, 60), Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8(t), 38, Qt::white);
        text(p, QRectF(600, 28, W - 660, 60), Qt::AlignRight | Qt::AlignVCenter, hint, 21, QColor(255, 255, 255, 140));
    }
    void paintRows(QPainter &p) {
        switch (page) {
        case Settings: title(p, "Réglages"); break;
        case Tiles: title(p, "Tuiles de l'accueil", QString::fromUtf8("appui : afficher · gauche/droite : déplacer")); break;
        case Reverse: title(p, "Caméra de recul"); break;
        case Margins: title(p, "Scrap de tout l'écran", marginsOk ? QString() : QString::fromUtf8("limitées à cette interface")); break;
        default: title(p, "Fonctions cachées", QString::fromUtf8("effet après redémarrage de la box")); break;
        }
        QList<Row> r = rows();
        for (int i = scroll; i < qMin(scroll + 6, r.size()); i++) {
            QRectF b = rowRect(i - scroll); bool on = i == focus;
            p.setPen(on ? QPen(cfg.color(), 3) : QPen(Qt::NoPen)); p.setBrush(QColor(255, 255, 255, on ? 34 : 14)); p.drawRoundedRect(b, 16, 16);
            text(p, b.adjusted(26, 0, -330, 0), Qt::AlignLeft | Qt::AlignVCenter, r[i].label, 27, Qt::white);
            if (page == Settings && i == 0) { p.setPen(Qt::NoPen); p.setBrush(cfg.color()); p.drawEllipse(QPointF(b.right() - 36, b.center().y()), 11, 11); b.adjust(0, 0, -36, 0); }
            text(p, b.adjusted(b.width() - 330, 0, -26, 0), Qt::AlignRight | Qt::AlignVCenter, r[i].value.isEmpty() && page == Settings ? QString::fromUtf8("›") : r[i].value, 25, on ? cfg.color() : QColor(255, 255, 255, 170));
        }
        if (r.size() > 6) {
            qreal h = 446.0 * 6 / r.size(); p.setPen(Qt::NoPen); p.setBrush(QColor(255, 255, 255, 70));
            p.drawRoundedRect(QRectF(W - 40, 112 + (446 - h) * scroll / (r.size() - 6), 6, h), 3, 3);
        }
    }
    void gauge(QPainter &p, QPointF c, qreal r, CarData::Field k, double max, const char *unit) {
        double v = 0; bool ok = car.value(k, v);
        QRectF b(c.x() - r, c.y() - r, 2 * r, 2 * r);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 255, 255, 30), 18, Qt::SolidLine, Qt::RoundCap)); p.drawArc(b, 225 * 16, -270 * 16);
        if (ok && v > 0) { p.setPen(QPen(cfg.color(), 18, Qt::SolidLine, Qt::RoundCap)); p.drawArc(b, 225 * 16, -int(270 * 16 * qMin(1.0, v / max))); }
        text(p, b.adjusted(30, 20, -30, -20), Qt::AlignCenter, ok ? QString::number(qRound(v)) : QString::fromUtf8("–"), 66, ok ? Qt::white : QColor(255, 255, 255, 90));
        text(p, QRectF(b.x(), c.y() + 48, 2 * r, 30), Qt::AlignCenter, unit, 22, QColor(255, 255, 255, 150));
    }
    void paintVehicle(QPainter &p) {
        title(p, "Véhicule", QString::fromUtf8("tourner : trames CAN"));
        gauge(p, QPointF(210, 250), 130, CarData::Rpm, 7000, "tr/min");
        gauge(p, QPointF(514, 250), 130, CarData::Speed, 240, "km/h");
        static const struct { CarData::Field k; const char *label, *unit; int dec; } c[] = {
            { CarData::Coolant, "Eau moteur", "°C", 0 }, { CarData::Outside, "Extérieur", "°C", 1 }, { CarData::Fuel, "Carburant", "L", 0 },
            { CarData::Range, "Autonomie", "km", 0 }, { CarData::Battery, "Batterie", "V", 1 } };
        for (int i = 0; i < COUNT(c); i++) {
            QRectF b(704, 112 + i * 58, 260, 50); double v; bool ok = car.value(c[i].k, v);
            p.setPen(Qt::NoPen); p.setBrush(QColor(255, 255, 255, 14)); p.drawRoundedRect(b, 12, 12);
            text(p, b.adjusted(16, 0, -110, 0), Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8(c[i].label), 21, QColor(255, 255, 255, 170));
            text(p, b.adjusted(130, 0, -16, 0), Qt::AlignRight | Qt::AlignVCenter, ok ? QString::number(v, 'f', c[i].dec) + " " + QString::fromUtf8(c[i].unit) : QString::fromUtf8("–"), 23, Qt::white);
        }
        int ids; uint n; { QMutexLocker l(&car.lock); ids = car.frames.size(); n = car.total; }
        QString s = n ? QString::fromUtf8("%1 trames reçues, %2 identifiants. Conversions BMW série E, à confirmer sur ta R56.").arg(n).arg(ids)
                      : QString::fromUtf8("Aucune trame CAN reçue du boîtier pour l'instant.");
        text(p, QRectF(60, 470, W - 120, 40), Qt::AlignCenter, s, 22, QColor(255, 255, 255, 150));
    }
    void paintCan(QPainter &p) {
        QMutexLocker l(&car.lock);
        title(p, "Trames CAN", QString("%1").arg(car.total));
        if (car.frames.isEmpty()) text(p, QRectF(60, 250, W - 120, 60), Qt::AlignCenter, QString::fromUtf8("Rien reçu"), 28, QColor(255, 255, 255, 120));
        QMap<int, CanFrame>::const_iterator it = car.frames.constBegin();
        for (int i = 0; i < 28 && it != car.frames.constEnd(); ++i, ++it) {
            QString s; for (int j = 0; j < 8; j++) s += QString(" %1").arg(it->d[j], 2, 16, QChar('0')).toUpper();
            QRectF b(60 + (i / 14) * 460, 104 + (i % 14) * 32, 440, 30);
            text(p, b, Qt::AlignLeft | Qt::AlignVCenter, QString("%1").arg(it.key(), 3, 16, QChar('0')).toUpper(), 21, cfg.color());
            text(p, b.adjusted(56, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, s, 21, Qt::white);
        }
    }
    void paintAbout(QPainter &p) {
        title(p, "À propos");
        static const char *t[] = { "miniui, interface alternative pour BR551", "Base : firmware d'origine, applications inchangées",
                                   "En cas de plantage, l'interface d'origine reprend la main", "Appui : interface d'origine au prochain démarrage" };
        for (int i = 0; i < COUNT(t); i++) text(p, QRectF(60, 130 + i * 56, W - 120, 40), Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8(t[i]), 26, QColor(255, 255, 255, i ? 170 : 255));
        if (stockNext) text(p, QRectF(60, 400, W - 120, 50), Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8("✓ Prochain démarrage : interface d'origine"), 28, cfg.color());
    }

    // ---- tactile (dalle GT9xx ou evenements souris du MCU)
    int hit(const QPoint &pos) const {
        QPointF q = fit().inverted().map(QPointF(pos));
        if (page == Home) { for (int i = 0; i < 8 && scroll + i < count(); i++) if (tileRect(i).contains(q)) return scroll + i; }
        else for (int i = 0; i < 6 && scroll + i < count(); i++) if (rowRect(i).contains(q)) return scroll + i;
        return -1;
    }
    void mousePressEvent(QMouseEvent *e) { pressAt = e->pos(); pressed = hit(e->pos()); if (pressed >= 0) { focus = pressed; update(); } }
    void mouseReleaseEvent(QMouseEvent *e) {
        QPoint d = e->pos() - pressAt;
        if (page == Home && qAbs(d.x()) > 120) { int s = scroll + (d.x() < 0 ? 8 : -8); if (s >= 0 && s < count()) { focus = scroll = s; update(); } return; }
        if (page != Home && d.x() > 160) { back(); return; }                 // balayage vers la droite : retour
        if (page != Home && qAbs(d.y()) > 60) { int m = qMax(0, count() - 6); scroll = qBound(0, scroll - d.y() / 60, m); focus = qBound(scroll, focus, scroll + 5); update(); return; }
        if (page == Vehicle || page == CanLog) { move(1); return; }
        if (page == About) { activate(); return; }
        if (pressed >= 0 && hit(e->pos()) == pressed) activate();
        pressed = -1;
    }
};
static Shell *shell = 0;

// ---------------------------------------------------------------- camera de recul
// Champs de ReverseTrackWidget remplis par son change() : +0x18 angle volant 0..68 (34 = droit),
// +0x1c radars presents, +0x20 4 capteurs avant, +0x24 4 arriere; 0 = tout pres, 31 = rien detecte.
static QColor nearness(int v) { return v < 8 ? QColor(255, 70, 70) : v < 18 ? QColor(255, 190, 40) : QColor(60, 220, 140); }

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
    // En 1024 de large, ReverseBackgroundWidget n'ouvre sur la video qu'un trou de 800x480 et noircit la bande droite.
    QRect hole = w->rect();
    p.setCompositionMode(QPainter::CompositionMode_Source);
    if (cfg.full) p.fillRect(hole, Qt::transparent);
    else if (w->width() == 1024) { p.fillRect(QRect(0, 480, 1024, w->height() - 480), Qt::transparent); hole = QRect(0, 0, 800, 480); }
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    const QTransform video = QTransform::fromScale(hole.width() / qreal(W), hole.height() / qreal(H));
    p.setTransform(video);
    if (cfg.track) {
        qreal bend = qBound(-1.0, (angle - 34) / 34.0, 1.0);
        const int N = 24; QPointF at[2][N];                                  // couloir du vehicule, du pare-chocs vers l'horizon
        for (int i = 0; i < N; i++) {
            qreal a = i / qreal(N), y = 560 + cfg.guide - 300 * a, half = 330 * (1 - 0.62 * a), cx = 512 + bend * 260 * a * a;
            at[0][i] = QPointF(cx - half, y); at[1][i] = QPointF(cx + half, y);
        }
        const int zone[4] = { 0, 6, 13, N - 1 };                              // rouge, orange, vert
        const QColor color[3] = { QColor(255, 70, 70), QColor(255, 190, 40), QColor(60, 220, 140) };
        for (int pass = 0; pass < 2; pass++) for (int z = 2; z >= 0; z--) for (int s = 0; s < 2; s++) {
            QPainterPath l(at[s][zone[z]]);
            for (int i = zone[z] + 1; i <= zone[z + 1]; i++) l.lineTo(at[s][i]);
            l.lineTo(at[s][zone[z + 1]] + QPointF((at[1 - s][zone[z + 1]].x() - at[s][zone[z + 1]].x()) * .17, 0));
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(pass ? color[z] : QColor(0, 0, 0, 120), pass ? 7 : 13, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(l);
        }
    }
    if (cfg.radar && present) {
        p.setTransform(QTransform::fromScale(w->width() / qreal(W), w->height() / qreal(H)));
        const QPointF c(904, 170);                                            // vignette : voiture vue de dessus
        p.setPen(Qt::NoPen); p.setBrush(QColor(8, 10, 14, 190)); p.drawRoundedRect(QRectF(800, 24, 208, 292), 22, 22);
        p.setBrush(QColor(225, 230, 236)); p.drawRoundedRect(QRectF(c.x() - 27, c.y() - 56, 54, 112), 18, 18);
        p.setBrush(QColor(40, 46, 56)); p.drawRoundedRect(QRectF(c.x() - 20, c.y() - 30, 40, 20), 6, 6); p.drawRoundedRect(QRectF(c.x() - 18, c.y() + 26, 36, 14), 5, 5);
        for (int side = 0; side < 2; side++) for (int i = 0; i < 4; i++) {
            int v = (side ? rear : front)[i];
            QPointF o2(c.x(), c.y() + (side ? 34 : -34));
            for (int ring = 0; ring < 3; ring++) {
                bool lit = v < 31 && v >= ring * 10; if (v < 31 && ring == 0) lit = true;
                qreal r = 40 + ring * 15; QRectF b(o2.x() - r, o2.y() - r, 2 * r, 2 * r);
                int start = side ? 216 + i * 28 : 144 - (i + 1) * 28;         // de gauche a droite vus du dessus
                p.setBrush(Qt::NoBrush); p.setPen(QPen(lit ? nearness(v) : QColor(255, 255, 255, 34), 9, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(b, (side ? start : start) * 16 + 32, 24 * 16);
            }
        }
        int near = 31; for (int i = 0; i < 4; i++) near = qMin(near, rear[i]);
        if (near < 4) { p.setTransform(video); p.setPen(QPen(QColor(255, 70, 70), 12)); p.setBrush(Qt::NoBrush); p.drawRect(QRectF(6, 6, W - 12, H - 12)); }
    }
}

// ---------------------------------------------------------------- points d'accroche
#define HOOK(ret, name, args, mangled) extern "C" __attribute__((visibility("default"))) ret name args __asm__(mangled); ret name args
#define NEXT(type, mangled) static type next = sym<type>(mangled, RTLD_NEXT)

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
    car.feed(id, d1, d2);
    static const char *dirs[] = { "/media/sda1", "/media/sda", "/media/sdb1", "/media/sdb" };
    static QMutex m; QMutexLocker l(&m);
    static FILE *log = 0; static int tries = 0; static qint64 flushed = 0;
    if (!log && tries++ % 200 == 0) for (int i = 0; i < 4 && !log; i++) if (access(dirs[i], W_OK) == 0) log = fopen((QByteArray(dirs[i]) + "/can.log").constData(), "a");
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

HOOK(void, hook_track, (QWidget *self, QPaintEvent *), "_ZN18ReverseTrackWidget10paintEventEP11QPaintEvent") { paintReverse(self); }

struct Watcher : QObject {
    bool eventFilter(QObject *o, QEvent *e) {
        if (e->type() == QEvent::Show && o->isWidgetType() && !qstrcmp(o->metaObject()->className(), "HomeView") && (!shell || shell->parent() != o)) {
            Shell *mine = shell = new Shell(static_cast<QWidget *>(o));         // HomeView est recree a chaque retour
            QObject::connect(mine, &QObject::destroyed, [mine] { if (shell == mine) shell = 0; });
        }
        return false;
    }
};
static void start() {
    cfg.load();
    qApp->installEventFilter(new Watcher);
    QTimer *ok = new QTimer(qApp); ok->setSingleShot(true);
    QObject::connect(ok, &QTimer::timeout, [] { if (!shell || !shell->isStockNext()) unlink(FAIL); }); ok->start(20000);   // demarrage reussi
}
Q_COREAPP_STARTUP_FUNCTION(start)
__attribute__((constructor)) static void once() { unsetenv("LD_PRELOAD"); }    // pas dans les processus enfants
