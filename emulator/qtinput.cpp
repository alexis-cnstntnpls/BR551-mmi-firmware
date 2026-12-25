// Entrees de l'emulateur, a precharger avec hwshim. Lit des commandes dans le FIFO /tmp/in :
//   knob K        molette/touches : 0/1 rotation, 2 accueil, 3 retour, 4 appui, 5 menu, 6-9 gauche/droite/haut/bas
//   tap X Y       appui tactile          swipe X1 Y1 X2 Y2
//   open NOM      lance une application (startcarplay, setup, camera, btphone...)
//   recul A F R   affiche la vue recul : angle 0..68, capteurs avant et arriere (hex, 1 octet par capteur)
//   lang XX       change la langue comme le menu (English, French, German, Russian, Korean...)
//   tree          ecrit l'arbre des widgets dans /tmp/tree.txt
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>
#include <QtGui/QMouseEvent>
#include <QtCore/QSharedPointer>
#include <QtCore/QStringList>
#include <QtCore/QTimer>
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

extern "C" { __attribute__((visibility("hidden"))) void *__dso_handle = &__dso_handle; }

namespace spappframework { struct KnobManager { static QSharedPointer<KnobManager> self(); void onKeyEvent(int, int); }; }

static void mouse(QEvent::Type t, QPoint g) {
    static QWidget *grab = 0;
    if (t == QEvent::MouseButtonPress) grab = QApplication::widgetAt(g);
    if (!grab) return;
    QMouseEvent e(t, grab->mapFromGlobal(g), g, Qt::LeftButton, t == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(grab, &e);
}
static void dump(FILE *f, QWidget *w, int depth) {
    fprintf(f, "%*s%s '%s' %d,%d %dx%d%s\n", depth * 2, "", w->metaObject()->className(), qPrintable(w->objectName()), w->x(), w->y(), w->width(), w->height(), w->isVisible() ? "" : " (cache)");
    if (w->isVisible() && !w->styleSheet().isEmpty()) fprintf(f, "%*s  css: %s\n", depth * 2, "", qPrintable(w->styleSheet().simplified()));
    const QObjectList &c = w->children();
    for (int i = 0; i < c.size(); i++) if (c[i]->isWidgetType()) dump(f, static_cast<QWidget *>(c[i]), depth + 1);
}
static void run(const QByteArray &line) {
    QList<QByteArray> a = line.simplified().split(' ');
    if (a[0] == "knob" && a.size() > 1) { QSharedPointer<spappframework::KnobManager> k = spappframework::KnobManager::self(); k->onKeyEvent(a[1].toInt(), 1); k->onKeyEvent(a[1].toInt(), 0); }
    else if (a[0] == "tap" && a.size() > 2) { QPoint p(a[1].toInt(), a[2].toInt()); mouse(QEvent::MouseButtonPress, p); mouse(QEvent::MouseButtonRelease, p); }
    else if (a[0] == "swipe" && a.size() > 4) {
        QPoint p(a[1].toInt(), a[2].toInt()), q(a[3].toInt(), a[4].toInt());
        mouse(QEvent::MouseButtonPress, p); mouse(QEvent::MouseMove, (p + q) / 2); mouse(QEvent::MouseMove, q); mouse(QEvent::MouseButtonRelease, q);
    } else if (a[0] == "open" && a.size() > 1) {
        for (QWidget *w : QApplication::allWidgets()) if (!qstrcmp(w->metaObject()->className(), "HomeView")) { QMetaObject::invokeMethod(w, "srcItemSelected", Q_ARG(QString, QString(a[1]))); break; }
    } else if (a[0] == "lang" && a.size() > 1) {
        // valeur interne de la langue, sous le nom que lui donne le firmware (French, German, Chinese_Cs...)
        const QByteArray n = "setupLang" + a[1]; const QString *id = static_cast<const QString *>(dlsym(RTLD_DEFAULT, ("_ZN15SetupStrIdConst" + QByteArray::number(n.size()) + n + "E").constData())); if (!id) return;
        reinterpret_cast<void (*)(const QString &)>(dlsym(RTLD_DEFAULT, "_ZN11SysLanguage11exeLanguageERK7QString"))(*id);
    } else if (a[0] == "recul") {
        // Vraie vue du firmware (fond + trajectoire + radars), alimentee comme par le MCU.
        static QWidget *v = 0;
        if (a.size() < 4) { if (v) v->deleteLater(); v = 0; return; }      // la vue garde la molette tant qu'elle existe
        if (!v) {
            QWidget *top = 0; for (QWidget *w : QApplication::topLevelWidgets()) if (w->isVisible() && w->width() >= 640) top = w;
            v = static_cast<QWidget *>(calloc(1, 1024));
            reinterpret_cast<void (*)(void *, const QRect &, QWidget *)>(dlsym(RTLD_DEFAULT, "_ZN11ReverseViewC1ERK5QRectP7QWidget"))(v, top->rect(), top);
        }
        v->show(); v->raise();
        reinterpret_cast<void (*)(void *, int, int, int, int)>(dlsym(RTLD_DEFAULT, "_ZN11ReverseView10onMcuEventEiiii"))(v, 0, a[1].toInt(), a[2].toUInt(0, 16), a[3].toUInt(0, 16));
    } else if (a[0] == "tree") {
        FILE *f = fopen("/tmp/tree.txt", "w"); if (!f) return;
        for (QWidget *w : QApplication::topLevelWidgets()) dump(f, w, 0);
        fclose(f);
    }
}
static void start() {
    unlink("/tmp/in"); mkfifo("/tmp/in", 0666);
    static int fd = open("/tmp/in", O_RDWR | O_NONBLOCK);
    static QByteArray buf;
    QTimer *t = new QTimer(qApp); t->setInterval(50);
    QObject::connect(t, &QTimer::timeout, [] {
        char b[512]; int n = read(fd, b, sizeof b); if (n > 0) buf.append(b, n);
        for (int i; (i = buf.indexOf('\n')) >= 0;) { QByteArray l = buf.left(i); buf.remove(0, i + 1); if (!l.trimmed().isEmpty()) run(l); }
    });
    t->start();
}
Q_COREAPP_STARTUP_FUNCTION(start)
