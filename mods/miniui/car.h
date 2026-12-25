// Donnees du vehicule recues du boitier CAN (MCU). Alimente depuis le fil binder, lu par l'interface.
#pragma once
#include <QtCore/QMutex>
#include <QtCore/QMap>
#include <QtCore/QElapsedTimer>

struct CanFrame { uchar d[8]; uint count; qint64 at; };

struct CarData {
    QMutex lock;
    QMap<int, CanFrame> frames;      // derniere trame par identifiant
    uint total;
    QElapsedTimer clock;
    CarData() : total(0) { clock.start(); }

    enum Field { Rpm, Speed, Coolant, Outside, Fuel, Battery, Range, Steering, FieldCount };

    // d1/d2 : les 8 octets, poids fort d'abord, tels que mcusrv les transmet (ntohl).
    void feed(int id, int d1, int d2) {
        QMutexLocker l(&lock);
        CanFrame &f = frames[id];
        if (frames.size() > 256) { frames.clear(); return; }
        for (int i = 0; i < 4; i++) { f.d[i] = uint(d1) >> (24 - 8 * i); f.d[4 + i] = uint(d2) >> (24 - 8 * i); }
        f.count++; f.at = clock.elapsed(); total++;
    }

    // Formules publiques des K-CAN BMW serie E (E90/E60). A CONFIRMER sur une R56 avec le moniteur CAN.
    // Renvoie false si la trame n'est jamais arrivee, date de plus de 10 s, ou contient "invalide".
    bool value(Field k, double &v) {
        static const int ids[FieldCount] = { 0x0AA, 0x1B4, 0x1D0, 0x2CA, 0x349, 0x3B4, 0x330, 0x0C8 };
        QMutexLocker l(&lock);
        QMap<int, CanFrame>::const_iterator it = frames.constFind(ids[k]);
        if (it == frames.constEnd() || clock.elapsed() - it->at > 10000) return false;
        const uchar *d = it->d;
        switch (k) {
        case Rpm:      v = (d[5] * 256 + d[4]) / 4.0; return v < 9000;
        case Speed:    v = ((d[1] & 0x0F) * 256 + d[0]) / 16.0 * 1.609; return v < 300;
        case Coolant:  v = d[0] - 48; return d[0] != 0xFF;
        case Outside:  v = d[0] / 2.0 - 40; return d[0] != 0xFF;
        case Fuel:     v = d[3]; return d[3] < 80;
        case Battery:  v = ((d[1] & 0x0F) * 256 + d[0]) / 68.0; return v > 5 && v < 20;
        case Range:    v = (d[7] * 256 + d[6]) / 16.0; return v < 1500;
        case Steering: v = qint16(d[1] * 256 + d[0]) / 23.0; return qAbs(v) < 800;
        default: return false;
        }
    }
};
extern CarData car;
