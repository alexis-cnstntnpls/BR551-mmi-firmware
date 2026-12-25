// Demande de trames au microcontroleur. Son firmware (CMCU_G.bin) garde 8 identifiants "Catch CAN" : commande 0xFB +
// identifiant pour s'abonner, 0xFB + 0 pour tout effacer; chaque trame revient en message 0xFC, que mcusrv nous transmet.
// Sa file d'envoi n'a que 10 places, partagees avec la molette : on ne s'abonne donc qu'a une trame rapide et une lente
// a la fois, annulees des la premiere reception, et seulement quand la page Ma MINI est affichee. Rien n'est ecrit sur le bus CAN.
#pragma once
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>

struct CanPoll {
    struct Slot { const int *ids; int n, at, id; qint64 since; qint64 skip[4]; int limit, pause; };
    QMutex m; int fd; bool on; qint64 tried; Slot s[2];
    CanPoll() : fd(-1), on(false), tried(-60000) {
        static const int fast[] = { 0x0AA, 0x1A0 }, slow[] = { 0x1D0, 0x2CA, 0x330, 0x3B4 };
        memset(s, 0, sizeof s); s[0].ids = fast; s[0].n = 2; s[0].limit = 400; s[0].pause = 80; s[1].ids = slow; s[1].n = 4; s[1].limit = 1500; s[1].pause = 400;
    }
    // Port serie du microcontroleur : premier argument de mcusrv.
    static int port() {
        int found = -1; DIR *d = opendir("/proc"); if (!d) return -1;
        while (dirent *e = found < 0 ? readdir(d) : 0) {
            if (e->d_name[0] < '1' || e->d_name[0] > '9') continue;
            char p[300], b[256]; snprintf(p, sizeof p, "/proc/%s/cmdline", e->d_name);
            int f = open(p, O_RDONLY | O_CLOEXEC); if (f < 0) continue;
            int n = read(f, b, sizeof b - 1); close(f); if (n <= 0) continue;
            b[n] = 0; const int a = strlen(b); if (a < 6 || strcmp(b + a - 6, "mcusrv") || (a > 6 && b[a - 7] != '/') || a + 2 > n) continue;
            const char *arg = b + a + 1; if (arg[0] >= '0' && arg[0] <= '9' && !arg[1]) found = arg[0] - '0';
        }
        closedir(d); return found;
    }
    void send(uint id) {
        uchar b[13] = { 0xFF, 0x55, 0x0A, 0xFB, uchar(id >> 24), uchar(id >> 16), uchar(id >> 8), uchar(id), 0, 0, 0, 0, 0 };
        for (int i = 2; i < 12; i++) b[12] += b[i];
        if (fd >= 0 && write(fd, b, sizeof b) != sizeof b) { close(fd); fd = -1; }
    }
    void push() { send(0); for (int i = 0; i < 2; i++) if (s[i].id) send(s[i].id); }
    void tick(bool want, qint64 now) {
        QMutexLocker l(&m);
        if (!want) { if (on) { on = false; s[0].id = s[1].id = 0; push(); send(0x663); } return; }       // 0x663 : seul abonnement d'origine
        if (fd < 0) {
            if (now - tried < 5000) return;
            tried = now; const int n = port(); if (n < 0) return;
            char p[24]; snprintf(p, sizeof p, "/dev/ttyS%d", n); fd = open(p, O_WRONLY | O_NOCTTY | O_NONBLOCK | O_CLOEXEC); if (fd < 0) return;
        }
        bool change = !on; on = true;
        for (int i = 0; i < 2; i++) {
            Slot &q = s[i];
            if (q.id) { if (now - q.since < q.limit) continue; q.skip[q.at] = now + 4000; q.id = 0; change = true; }      // absente du bus : on y revient plus tard
            else if (now - q.since < q.pause) continue;
            for (int k = 0; k < q.n; k++) { q.at = (q.at + 1) % q.n; if (now >= q.skip[q.at]) { q.id = q.ids[q.at]; q.since = now; change = true; break; } }
        }
        if (change) push();
    }
    void got(int id, qint64 now) {
        QMutexLocker l(&m); if (!on) return;
        for (int i = 0; i < 2; i++) if (s[i].id == id) { s[i].id = 0; s[i].since = now; push(); return; }
    }
};
extern CanPoll canPoll;
