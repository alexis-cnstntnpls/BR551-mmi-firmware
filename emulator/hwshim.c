/*
 * hwshim: LD_PRELOAD library that stands in for the BR551 hardware.
 *
 *  - /dev/fb0      -> a plain file ($HWSHIM_FB) holding one 32 bpp frame
 *  - /dev/binder   -> a tiny in-process driver; every remote service lookup
 *                     answers "not found", so clients see absent services
 *                     instead of aborting
 *  - other vendor nodes -> /dev/null
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

#define MAXFD 1024
enum { K_NONE, K_FB, K_BINDER, K_NULL };
static unsigned char kind[MAXFD];
static int W = 1024, H = 600, dbg;

/* atoi() would bind to a glibc 2.38 symbol. */
static int num(const char *s) { int n = 0; while (*s >= '0' && *s <= '9') n = n * 10 + *s++ - '0'; return n; }

static void __attribute__((constructor)) init(void)
{
    const char *e;
    if ((e = getenv("HWSHIM_W"))) W = num(e);
    if ((e = getenv("HWSHIM_H"))) H = num(e);
    dbg = getenv("HWSHIM_DEBUG") != NULL;
}
#define LOG(...) do { if (dbg) fprintf(stderr, "[hwshim] " __VA_ARGS__); } while (0)

static int mark(int fd, int k) { if (fd >= 0 && fd < MAXFD) kind[fd] = k; return fd; }

static int do_open(const char *p, int flags, mode_t mode)
{
    if (p && !strncmp(p, "/dev/", 5)) {
        if (!strcmp(p, "/dev/fb0") || !strcmp(p, "/dev/graphics/fb0")) {
            const char *f = getenv("HWSHIM_FB");
            int fd = syscall(SYS_openat, AT_FDCWD, f ? f : "/tmp/fb0.raw", O_RDWR | O_CREAT, 0666);
            if (fd >= 0) syscall(SYS_ftruncate, fd, W * H * 4);
            LOG("open fb -> %d\n", fd);
            return mark(fd, K_FB);
        }
        if (!strcmp(p, "/dev/binder"))
            return mark(syscall(SYS_eventfd2, 0, 0), K_BINDER);
        if (strcmp(p, "/dev/null") && strncmp(p, "/dev/shm", 8) &&
            strcmp(p, "/dev/urandom") && strcmp(p, "/dev/random") &&
            strcmp(p, "/dev/zero")) {
            int fd = syscall(SYS_openat, AT_FDCWD, p, flags, mode);
            if (fd < 0) {
                LOG("open %s -> null\n", p);
                fd = mark(syscall(SYS_openat, AT_FDCWD, "/dev/null", O_RDWR, 0), K_NULL);
            }
            return fd;
        }
    }
    LOG("open %s\n", p ? p : "(null)");
    return syscall(SYS_openat, AT_FDCWD, p, flags, mode);
}

#define VMODE mode_t m = 0; if (fl & (O_CREAT)) { va_list a; va_start(a, fl); m = va_arg(a, int); va_end(a); }
int open(const char *p, int fl, ...)   { VMODE return do_open(p, fl, m); }
int open64(const char *p, int fl, ...) { VMODE return do_open(p, fl | O_LARGEFILE, m); }

int close(int fd) { if (fd >= 0 && fd < MAXFD) kind[fd] = K_NONE; return syscall(SYS_close, fd); }

/* ---- binder ---------------------------------------------------------- */
#include "binder_abi.h"

/*
 * Every service lookup returns a live handle and every call on it succeeds
 * with an all-zero reply. MCU callbacks are remembered so that messages typed
 * into the control FIFO reach the UI exactly like real ones.
 */
#include <pthread.h>
#define FLAT_LOCAL  0x73622a85u
#define FLAT_HANDLE 0x73682a85u
struct flat { uint32_t type, flags, ptr, cookie; };
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static char svc[64][64]; static int nsvc = 1;          /* handle 0 = service manager */
static struct { uint32_t ptr, cookie; } cb[8]; static int ncb;
static struct { int msg[5], which; } evq[64]; static unsigned evr, evw;

static __thread uint32_t rq[16];
static __thread int rqn;
static __thread struct btd rpl[8]; static __thread int rpln;

static int s16(const uint32_t *w, char *out)           /* String16 -> ascii, returns words used */
{
    int n = w[0]; const uint16_t *c = (const uint16_t *)(w + 1);
    for (int i = 0; i < n && i < 63; i++) { out[i] = c[i]; out[i + 1] = 0; }
    return 1 + ((n + 1) * 2 + 3) / 4;
}

static int lookup(const char *n)
{
    pthread_mutex_lock(&mu);
    int i; for (i = 1; i < nsvc && strcmp(svc[i], n); i++) ;
    if (i == nsvc && nsvc < 63) { strcpy(svc[nsvc++], n); LOG("service %s = handle %d\n", n, i); }
    pthread_mutex_unlock(&mu);
    return i;
}

static void answer(const struct btd *t)
{
    const uint32_t *in = (const uint32_t *)(uintptr_t)t->data;
    uint32_t *out = calloc(1, 256);
    struct btd *r = &rpl[rpln++]; memset(r, 0, sizeof *r);
    r->data = (uint32_t)(uintptr_t)out; r->data_size = 128;
    r->offsets = r->data + 192;
    if (t->handle == 0 && (t->code == 1 || t->code == 2)) {
        char name[64] = ""; int skip = 1 + s16(in + 1, name);
        s16(in + skip, name);
        struct flat *f = (struct flat *)out;
        f->type = FLAT_HANDLE; f->ptr = lookup(name);
        r->data_size = 16; r->offsets_size = 4;
    } else if (t->handle && t->offsets_size) {
        const uint32_t *off = (const uint32_t *)(uintptr_t)t->offsets;
        const struct flat *f = (const void *)((const char *)in + off[0]);
        if (!strcmp(svc[t->handle], "com.sunplus.mcusrv.msg") && f->type == FLAT_LOCAL && ncb < 8) {
            cb[ncb].ptr = f->ptr; cb[ncb++].cookie = f->cookie;
            LOG("MCU callback registered\n");
        }
    }
}

static void binder_cmds(uint8_t *b, size_t n)
{
    size_t i = 0;
    while (i + 4 <= n) {
        uint32_t c; memcpy(&c, b + i, 4); i += 4;
        size_t sz = _IOC_SIZE(c);
        if (c == BC_TRANSACTION) {
            struct btd t; memcpy(&t, b + i, sizeof t);
            if (t.handle && !strcmp(svc[t.handle], "com.sunplus.mcusrv.msg") && t.code == 2) {
                const uint32_t *w = (const uint32_t *)(uintptr_t)t.data; char x[64];
                w += 1 + s16(w + 1, x);
                fprintf(stderr, "[mcu<-ui] cmd=%d val=%d\n", (int)w[0], (int)w[1]);
            } else LOG("call %s code=%u\n", svc[t.handle & 63], t.code);
            rq[rqn++] = BR_TRANSACTION_COMPLETE;
            if (!(t.flags & 1)) { answer(&t); rq[rqn++] = BR_REPLY; }
        } else if (c == BC_FREE_BUFFER) {
            uint32_t p; memcpy(&p, b + i, 4); free((void *)(uintptr_t)p);
        }
        i += sz;
    }
}

static int next_event(struct btd *t)                   /* called on idle pool threads */
{
    static const char iface[] = "com.sunplus.IMCUMsgCallback";
    int ok = 0;
    pthread_mutex_lock(&mu);
    if (evr != evw && ncb) {
        int *m = evq[evr % 64].msg, k = evq[evr % 64].which;
        uint32_t *w = calloc(1, 256), *d = w;
        *w++ = 0; *w++ = sizeof iface - 1;
        uint16_t *c = (uint16_t *)w;
        for (unsigned i = 0; i < sizeof iface; i++) c[i] = iface[i];
        w += (sizeof iface * 2 + 3) / 4;
        for (int i = 0; i < 5; i++) *w++ = m[i];
        memset(t, 0, sizeof *t);
        t->handle = cb[k].ptr; t->cookie = cb[k].cookie; t->code = 1; t->flags = 1;
        t->data = (uint32_t)(uintptr_t)d; t->data_size = (char *)w - (char *)d;
        t->offsets = t->data + 252;
        if (++evq[evr % 64].which >= ncb) evr++;
        ok = 1;
    }
    pthread_mutex_unlock(&mu);
    return ok;
}

static int binder_wr(struct bwr *w)
{
    if (w->write_size > w->write_consumed) {
        binder_cmds((uint8_t *)(uintptr_t)(w->write_buffer + w->write_consumed),
                    w->write_size - w->write_consumed);
        w->write_consumed = w->write_size;
    }
    if (w->read_size) {
        uint8_t *o = (uint8_t *)(uintptr_t)w->read_buffer; size_t n = 0;
        if (!rqn) {
            struct btd t; uint32_t c = BR_TRANSACTION;
            while (!next_event(&t)) usleep(15000);
            memcpy(o, &c, 4); memcpy(o + 4, &t, sizeof t);
            w->read_consumed = 4 + sizeof t;
            return 0;
        }
        for (int i = 0, k = 0; i < rqn; i++) {
            memcpy(o + n, &rq[i], 4); n += 4;
            if (rq[i] == BR_REPLY) { memcpy(o + n, &rpl[k++], sizeof rpl[0]); n += sizeof rpl[0]; }
        }
        rqn = rpln = 0; w->read_consumed = n;
    }
    return 0;
}

/* ---- control FIFO ----------------------------------------------------
 *   mcu TYPE A B C D      MCU message (KnobManager::updateUpMsg arguments)
 *   move|down|up X Y      touch / mouse
 *   key QTKEY             key press + release
 */
struct pt { double x, y; };
extern void mouse_ev(void *, const struct pt *, const struct pt *, int, int, int) __asm__(
    "_ZN22QWindowSystemInterface16handleMouseEventEP7QWindowRK7QPointFS4_6QFlagsIN2Qt11MouseButtonEES5_INS6_16KeyboardModifierEENS6_16MouseEventSourceE") __attribute__((weak));
extern void key_ev(void *, int, int, int, const void *, int, unsigned) __asm__(
    "_ZN22QWindowSystemInterface14handleKeyEventEP7QWindowN6QEvent4TypeEi6QFlagsIN2Qt16KeyboardModifierEERK7QStringbt") __attribute__((weak));
extern char qnull[] __asm__("_ZN10QArrayData11shared_nullE") __attribute__((weak));
extern int old_sscanf(const char *, const char *, ...) __asm__("__isoc99_sscanf"); /* glibc 2.30 name */

static void *control(void *path)
{
    char l[256];
    for (;;) {
        FILE *f = fopen(path, "r");
        while (f && fgets(l, sizeof l, f)) {
            int v[5]; struct pt p; const void *str = qnull;
            if (old_sscanf(l, "mcu %i %i %i %i %i", v, v + 1, v + 2, v + 3, v + 4) == 5) {
                pthread_mutex_lock(&mu);
                memcpy(evq[evw % 64].msg, v, sizeof v); evq[evw % 64].which = 0; evw++;
                pthread_mutex_unlock(&mu);
            } else if (old_sscanf(l, "key %i", v) == 1) {
                key_ev(NULL, 6, v[0], 0, &str, 0, 1); key_ev(NULL, 7, v[0], 0, &str, 0, 1);
            } else if (old_sscanf(l, "%*s %lf %lf", &p.x, &p.y) == 2)
                mouse_ev(NULL, &p, &p, l[0] == 'd' || l[0] == 'm', 0, 0);
        }
        if (f) fclose(f);
        usleep(20000);
    }
    return NULL;
}
static void __attribute__((constructor)) control_init(void)
{
    char *p = getenv("HWSHIM_CTL"); pthread_t t;
    if (p && mouse_ev) pthread_create(&t, NULL, control, p);
}

int ioctl(int fd, unsigned long req, ...)
{
    va_list a; va_start(a, req); void *p = va_arg(a, void *); va_end(a);
    int k = fd >= 0 && fd < MAXFD ? kind[fd] : K_NONE;
    if (k == K_BINDER) {
        if (_IOC_NR(req) == 9) { *(int32_t *)p = 7; return 0; }
        if (_IOC_NR(req) == 1) return binder_wr(p);
        return 0;
    }
    if (k == K_FB) {
        if (req == FBIOGET_VSCREENINFO) {
            struct fb_var_screeninfo *v = p; memset(v, 0, sizeof *v);
            v->xres = v->xres_virtual = W; v->yres = v->yres_virtual = H;
            v->bits_per_pixel = 32; v->width = W * 254 / 1000; v->height = H * 254 / 1000; /* 100 dpi, the DirectFB plugin default */
            v->blue.length = v->green.length = v->red.length = v->transp.length = 8;
            v->green.offset = 8; v->red.offset = 16; v->transp.offset = 24;
        } else if (req == FBIOGET_FSCREENINFO) {
            struct fb_fix_screeninfo *f = p; memset(f, 0, sizeof *f);
            strcpy(f->id, "hwshim"); f->line_length = W * 4; f->smem_len = W * H * 4;
            f->visual = FB_VISUAL_TRUECOLOR;
        }
        return 0;
    }
    if (k == K_NULL) { LOG("ioctl null fd=%d req=%lx\n", fd, req); return 0; }
    return syscall(SYS_ioctl, fd, req, p);
}

static void *do_mmap(void *a, size_t l, int pr, int fl, int fd, long pgoff)
{
    int k = fd >= 0 && fd < MAXFD ? kind[fd] : K_NONE;
    if (k == K_BINDER || k == K_NULL) { fl = MAP_PRIVATE | MAP_ANONYMOUS; fd = -1; pgoff = 0; pr |= PROT_WRITE; }
    return (void *)syscall(SYS_mmap2, a, l, pr, fl, fd, pgoff);
}
void *mmap(void *a, size_t l, int pr, int fl, int fd, off_t o) { return do_mmap(a, l, pr, fl, fd, (unsigned long)o >> 12); }
void *mmap64(void *a, size_t l, int pr, int fl, int fd, off64_t o) { return do_mmap(a, l, pr, fl, fd, o >> 12); }

/* the UI shells out to poke the MCU and write logs; do nothing */
int system(const char *c) { LOG("system: %s\n", c ? c : ""); return 0; }

/* ---- crash report: pc/lr/stack code pointers, decoded by symbolize.py -- */
#include <signal.h>
#include <ucontext.h>
static struct { uint32_t lo, hi, off; char path[96]; } map[600];
static int nmap;

static void hex(uint32_t v)
{
    for (int i = 0; i < nmap; i++)
        if (v >= map[i].lo && v < map[i].hi)
            fprintf(stderr, "[crash] %s +0x%x\n", map[i].path, v - map[i].lo + map[i].off);
}
static void on_crash(int s, siginfo_t *si, void *u)
{
    mcontext_t *m = &((ucontext_t *)u)->uc_mcontext;
    char line[512];
    FILE *f = fopen("/proc/self/maps", "r");
    while (f && fgets(line, sizeof line, f) && nmap < 600) {
        char perm[8], path[256] = "";
        unsigned lo, hi, off;
        if (old_sscanf(line, "%x-%x %7s %x %*s %*s %255s", &lo, &hi, perm, &off, path) < 4 || perm[2] != 'x') continue;
        map[nmap].lo = lo; map[nmap].hi = hi; map[nmap].off = off;
        strncpy(map[nmap++].path, path, 95);
    }
    fprintf(stderr, "[crash] signal %d addr %p\n", s, si->si_addr);
    fprintf(stderr, "[crash] r0-r7 %lx %lx %lx %lx %lx %lx %lx %lx sp %lx\n", m->arm_r0, m->arm_r1, m->arm_r2, m->arm_r3, m->arm_r4, m->arm_r5, m->arm_r6, m->arm_r7, m->arm_sp);
    hex(m->arm_pc); hex(m->arm_lr);
    uint32_t *sp = (uint32_t *)(uintptr_t)m->arm_sp;
    for (int i = 0; i < 400; i++) if (sp[i] & 1) hex(sp[i]);
    _exit(139);
}
/* Knob, touch and test commands: a separate library, because it needs Qt. */
static void __attribute__((constructor)) input_init(void)
{
    extern char *program_invocation_short_name;
    if (!strcmp(program_invocation_short_name, "Launcher")) dlopen("/tmp/qtinput.so", RTLD_NOW | RTLD_GLOBAL);
}

static void __attribute__((constructor)) trap_init(void)
{
    struct sigaction a; memset(&a, 0, sizeof a);
    a.sa_sigaction = on_crash; a.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &a, NULL); sigaction(SIGBUS, &a, NULL); sigaction(SIGABRT, &a, NULL); sigaction(SIGFPE, &a, NULL);
}

/* ---- vendor service facades ------------------------------------------
 * The UI reaches every daemon through a "GetInstance()" facade made of
 * virtual methods. Hand out one object whose methods all return 0.
 */
static int noop(void) { return 0; }
#define N8 noop, noop, noop, noop, noop, noop, noop, noop
#define N64 N8, N8, N8, N8, N8, N8, N8, N8
static int (*const noop_vtbl[])(void) = { N64, N64, N64, N64 };
static const void *noop_obj[64] = { noop_vtbl };
static int yes(void) { return 1; }                     /* CarPlay's methods return bool "ok" */
#define Y8 yes, yes, yes, yes, yes, yes, yes, yes
#define Y64 Y8, Y8, Y8, Y8, Y8, Y8, Y8, Y8
static int (*const yes_vtbl[])(void) = { Y64, Y64 };
static const void *yes_obj[64] = { yes_vtbl };
#define FACADE_OK(sym) const void *sym(void) { return yes_obj; }
#define FACADE(sym) const void *sym(void) { return noop_obj; }
FACADE(_ZN9spplfctrl17SPPlatformControl11GetInstanceEv)
FACADE(_ZN9spnetwork13SPWifiManager6createERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN9spnetwork16SPNetworkManager6createERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN6sp_usb12SPUsbManager6createERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN13spandroidauto20SPAndroidAutoManager6createENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN13speasyconnect20SPEasyConnectManager6createENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN9spairplay16SPAirPlayManager6createENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE_OK(_ZN9spcarplay16SPCarPlayManager6createERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN8dispctrl13SPDispControl11GetInstanceEv)
FACADE(_ZN9sp_device15SPDeviceManager6createERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN9sp_volume15SPVolumeManager6createERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN6spiap213SPiAP2Manager6createERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN18spaccessorymanager18SPAccessoryManager11GetInstanceEv)
FACADE(_ZN10spautolink17SPAutolinkManager11GetInstanceEPKc)
FACADE(_ZN4spbt11SPBlueTooth11GetInstanceEv)
FACADE(_ZN9spcarlife16SPCarlifeManager11GetInstanceEv)
FACADE(_ZN9spchannel16SPChannelManager11GetInstanceEv)
FACADE(_ZN12spdiscplayer12SPDiscPlayer11GetInstanceEv)
FACADE(_ZN12spfileplayer12SPFilePlayer11GetInstanceEv)
FACADE(_ZN5hicar7SPHiCar11getInstanceEv)
FACADE(_ZN11spiosmirror18SPiOSMirrorManager11GetInstanceENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE)
FACADE(_ZN10spusbaudio17SPUSBAudioManager11GetInstanceEv)
FACADE(_ZN7videoin16SPReverseControl11GetInstanceEv)
FACADE(_ZN7videoin19SPReverseAssistLine11GetInstanceEv)
FACADE(_ZN7videoin9SPVideoIn11GetInstanceEv)

/* and never destroy it */
int _ZN8dispctrl13SPDispControl15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN10spautolink17SPAutolinkManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN10spusbaudio17SPUSBAudioManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN11spiosmirror18SPiOSMirrorManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN12spdiscplayer12SPDiscPlayer15ReleaseInstanceEPPS0_(void *p) { return 0; }
int _ZN12spfileplayer12SPFilePlayer15ReleaseInstanceEPPS0_(void *p) { return 0; }
int _ZN18spaccessorymanager18SPAccessoryManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN4spbt11SPBlueTooth15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN4spbt22SPDashBlueToothManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN5hicar7SPHiCar15releaseInstanceEPS0_(void *p) { return 0; }
int _ZN6spiap213SPiAP2Manager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN7carlink9SPCarLink15releaseInstanceEPS0_(void *p) { return 0; }
int _ZN7videoin16SPReverseControl15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN7videoin19SPReverseAssistLine15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN7videoin9SPVideoIn15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN9spcarlife16SPCarlifeManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN9spcarplay16SPCarPlayManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN9spchannel16SPChannelManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN9spnetwork13SPWifiManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN9spnetwork16SPNetworkManager15ReleaseInstanceEPS0_(void *p) { return 0; }
int _ZN9spplfctrl17SPPlatformControl15ReleaseInstanceEPS0_(void *p) { return 0; }

/* factory settings normally live in memory shared with the eCos core */
int _ZN17VendorDataControl20readVendorDataStringEPcii(char *d, int len, int pos)
{ if (d && len > 0) d[0] = 0; return -1; }
int _ZN17VendorDataControl17readVendorDataIntEPiiii(int *d, int n, int pos, int x)
{ for (int i = 0; d && i < n; i++) d[i] = 0; return -1; }
int _ZN17VendorDataControl17saveVendorDataIntEPiiii(int *d, int n, int pos, int x) { return 0; }
int _ZN17VendorDataControl20saveVendorDataStringEPcii(char *d, int len, int pos) { return 0; }

/* ---- Android-style properties, private to the process ------------------ */
static struct { char k[64], v[92]; } prop[128]; static int nprop;
int property_set(const char *k, const char *v)
{
    int i; pthread_mutex_lock(&mu);
    for (i = 0; i < nprop && strcmp(prop[i].k, k); i++) ;
    if (i < 128) { if (i == nprop) nprop++; strncpy(prop[i].k, k, 63); strncpy(prop[i].v, v, 91); }
    pthread_mutex_unlock(&mu);
    return 0;
}
int property_get(const char *k, char *v, const char *def)
{
    const char *r = def ? def : ""; int i;
    if (!strncmp(k, "init.svc.", 9)) r = "running";
    pthread_mutex_lock(&mu);
    for (i = 0; i < nprop; i++) if (!strcmp(prop[i].k, k)) r = prop[i].v;
    strcpy(v, r);
    pthread_mutex_unlock(&mu);
    return strlen(v);
}
int __system_property_get(const char *k, char *v) { return property_get(k, v, ""); }
int __system_properties_init(void) { return 0; }

/* ---- panel geometry ---------------------------------------------------- */
int *_ZNK14DisplayControl10nativeSizeEv(int *size) { size[0] = W; size[1] = H; return size; }
int *_ZNK14DisplayControl11displayRectEv(int *r) { r[0] = r[1] = 0; r[2] = W - 1; r[3] = H - 1; return r; }
