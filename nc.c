
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <malloc.h>
#include <dos.h>
#include <i86.h>
#include <bios.h>
#include <io.h>
#include <conio.h>
#include <fcntl.h>
#include <direct.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <process.h>

static unsigned my_allocmem(unsigned paras, unsigned *seg)
{
    union REGS r;
    r.h.ah = 0x48;
    r.x.bx = paras;
    int86(0x21, &r, &r);
    if (r.x.cflag) { *seg = r.x.bx; return r.x.ax; }
    *seg = r.x.ax;
    return 0;
}

static void my_freemem(unsigned seg)
{
    union REGS r;
    struct SREGS sr;
    segread(&sr);
    sr.es = seg;
    r.h.ah = 0x49;
    int86x(0x21, &r, &r, &sr);
}

#define _dos_allocmem my_allocmem
#define _dos_freemem my_freemem

#define MAXF    1600
#define PROWS   17
#define PY      1
#define BROWS   (PROWS + 1)
#define PMAX    130

#define K_UP    0x4800
#define K_DOWN  0x5000
#define K_LEFT  0x4B00
#define K_RIGHT 0x4D00
#define K_PGUP  0x4900
#define K_PGDN  0x5100
#define K_HOME  0x4700
#define K_END   0x4F00
#define K_INS   0x5200
#define K_F3    0x3D00
#define K_F4    0x3E00
#define K_F5    0x3F00
#define K_F6    0x4000
#define K_F7    0x4100
#define K_F8    0x4200
#define K_F9    0x4300
#define K_F10   0x4400
#define K_AF1   0x6800
#define K_AF2   0x6900
#define K_TAB   0x0F09
#define K_ENTER 0x1C0D
#define K_CENT  0x1C0A
#define K_CTRLJ 0x240A
#define K_ESC   0x011B
#define K_BS    0x0E08
#define K_CTRLR 0x1312
#define K_CTRLO 0x180F
#define K_CTRLU 0x1615
#define K_F1    0x3B00
#define K_F2    0x3C00
#define K_SF7   0x5A00
#define K_DEL   0x5300
#define K_CINS  0x9200
#define K_CHOME 0x7700
#define K_CEND  0x7500
#define K_CPGUP 0x8400
#define K_CPGDN 0x7600
#define K_CLEFT 0x7300
#define K_CRIGHT 0x7400
#define K_CTRLC 0x2E03
#define K_CTRLX 0x2D18
#define K_CTRLV 0x2F16
#define K_CTRLY 0x1519
#define K_CTRLI 0x1709
#define K_AF7   0x6E00
#define K_AF6   0x6D00
#define K_CF1   0x5E00
#define K_CF2   0x5F00
#define K_CTRLA 0x1E01
#define K_CTF3  0x6000
#define K_CTF4  0x6100
#define K_CTF5  0x6200
#define K_CTF6  0x6300
#define K_CTRLF 0x2106
#define K_CTRLD 0x2004
#define K_ALTC  0x2E00
#define K_CTRLP 0x1910
#define K_CTRLK 0x250B

#define ATTR_ALL (_A_SUBDIR|_A_HIDDEN|_A_SYSTEM|_A_RDONLY|_A_ARCH)

typedef struct {
    char name[13];
    char lfn[24];
    unsigned char attr;
    unsigned char sel;
    long size;
    unsigned date, tim;
} FENT;

typedef struct {
    char path[80];
    FENT *f;
    int n, cap, cur, top, x, nsel, brief, sort;
} PANEL;

/* Area que se guarda en NC.COM cuando NC ejecuta un programa. NC.COM la devuelve
   cuando NC vuelve, asi los paneles quedan como estaban. El orden y el tamano
   tienen que coincidir con ncl.asm (256 bytes). */
typedef struct {
    char path[2][80];
    char cur[2][13];
    int top[2];
    int activo;
    int brief[2];
    int sort[2];
    int scheme, clock, confx;
    int imgdrv;
} STATE;

#pragma pack(1)
typedef struct {
    char sig[4];
    unsigned char run, err, have, pad;
    char prog[80];
    unsigned char tail[128];
    union { STATE s; char raw[256]; } u;
} LSHARE;
#pragma pack()

/* Cada A_xxx es un indice en la tabla de atributos del esquema activo.
   colc = Color 1, colc2 = Color 2 (estilo NC 5.51), colm = blanco y negro.
   Cada atributo es el byte de video: fondo en el nibble alto, letra en el bajo. */
enum { A_NORM, A_DIR, A_CUR, A_SEL, A_SELCUR, A_BORD, A_KEYN, A_KEYL,
       A_DLG, A_ERR, A_CMD, A_HEAD, A_SELD, A_HOT, A_SELHOT, A_INP, A_BTN, A_BTNF, A_ERSH, A_TXT, A_LCD, A_LCDD, A_LCDB, A_MBLUE, A_YEL, A_BTNH, A_CLOCK, A_FIND, A_LCDY };
static unsigned char colc[] = { 0x1B,0x1F,0x30,0x1E,0x3E,0x1B,0x07,0x30,0x30,0x4F,0x07,0x1E,0x0F,0x3E,0x0E,0x0F,0x70,0x2F,0x40,0x1F,0x0A,0x02,0x08,0x30,0x30,0x30,0x30,0x30,0x0E };
static unsigned char colm[] = { 0x07,0x0F,0x70,0x0F,0x70,0x07,0x07,0x70,0x70,0x70,0x07,0x0F,0x07,0x70,0x07,0x07,0x07,0x0F,0x70,0x07,0x0F,0x07,0x07,0x70,0x70,0x70,0x70,0x70,0x0F };
static unsigned char colc2[] = { 0x1F,0x1F,0x30,0x1E,0x3E,0x1F,0x0C,0x70,0x70,0x4F,0x07,0x1A,0x20,0x7C,0x2C,0x70,0x3E,0x2E,0x40,0x1F,0x0A,0x02,0x08,0x71,0x7E,0x30,0x30,0x3F,0x0E };
static unsigned char *col;
static int cscheme, mostrar_reloj = 1, confirmar_salida;
static unsigned injkey;

static PANEL paneles[2];
static int activo;
static char cmd[128];
static int cmdlen;
static unsigned short __far *vid;
static unsigned short __far *vreal;
static unsigned short *vbuf;
static int vbon, vdirty;
static unsigned short __far *usr;
static unsigned short __far *usrm;
static int mono;
static int ucx, ucy;
static LSHARE __far *lsh;
static char *iob;
static unsigned iobsz;
static char sp[PMAX], dp[PMAX];
static int ovall, abortf;
static int clockon, lastmin = -1;
static char qs[13];
static int qslen;
static char selm[41] = "*.*";
static STATE st;
static int ddvalid;
static char imgdrv;

static const char *mainkeys[10] = { "","Extras","View","Edit","Copy","Move","MkDir","Delete","Menu","Quit" };
static const char *altkeys[10] = { "DrvL","DrvR","","","","Rename","MkFile","","","" };
static int shownalt;
static const char *viewkeys[10] = { "","","Quit","Hex/Txt","","","Find","","","Quit" };

static int vfmt(char *o, const char *f, va_list ap)
{
    static const char hx[] = "0123456789ABCDEF";
    char *o0 = o, tmp[12], *p;
    int left, zero, w, prec, lng, n, neg, base;
    unsigned long v;
    long l;

    while (*f) {
        if (*f != '%') { *o++ = *f++; continue; }
        f++;
        left = zero = lng = neg = 0;
        w = 0; prec = -1; base = 10;
        if (*f == '-') { left = 1; f++; }
        if (*f == '0') { zero = 1; f++; }
        while (*f >= '0' && *f <= '9') w = w * 10 + *f++ - '0';
        if (*f == '.') {
            f++; prec = 0;
            while (*f >= '0' && *f <= '9') prec = prec * 10 + *f++ - '0';
        }
        if (*f == 'l') { lng = 1; f++; }
        p = tmp; n = 0;
        switch (*f++) {
        case 's':
            p = va_arg(ap, char *);
            n = strlen(p);
            if (prec >= 0 && n > prec) n = prec;
            break;
        case 'c':
            tmp[0] = (char)va_arg(ap, int);
            n = 1;
            break;
        case 'd':
            l = lng ? va_arg(ap, long) : (long)va_arg(ap, int);
            if (l < 0) { neg = 1; v = (unsigned long)(-l); } else v = (unsigned long)l;
            goto num;
        case 'u':
            v = lng ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned);
            goto num;
        case 'x':
        case 'X':
            base = 16;
            v = lng ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned);
        num:
            p = tmp + 11; *p = 0;
            do { *--p = hx[(int)(v % base)]; v /= base; } while (v);
            if (neg) *--p = '-';
            n = tmp + 11 - p;
            break;
        case '%':
            tmp[0] = '%'; n = 1;
            break;
        default:
            break;
        }
        w -= n;
        if (!left) while (w > 0) { *o++ = zero ? '0' : ' '; w--; }
        while (n--) *o++ = *p++;
        while (w > 0) { *o++ = ' '; w--; }
    }
    *o = 0;
    return o - o0;
}

static int fmt(char *o, const char *f, ...)
{
    va_list ap;
    int n;
    va_start(ap, f);
    n = vfmt(o, f, ap);
    va_end(ap);
    return n;
}

static void dputs(const char *s)
{
    write(1, s, strlen(s));
}

/* Errores criticos de DOS (INT 24h): se contestan 'fallar' para que un disquete
   sin disco no muestre el mensaje Abort/Retry/Fail sobre la pantalla de NC. */
static int __far hardh(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    (void)deverr; (void)errcode; (void)devhdr;
    return _HARDERR_FAIL;
}

static void __interrupt __far noint23(void)
{
}

static void drawclock(int force);
static void dibujar_teclas(const char **lab);
static void vbflush(void);

static unsigned lastraw;

static void drainkey(void)
{
    while (_bios_keybrd(_KEYBRD_READY) == lastraw) _bios_keybrd(_KEYBRD_READ);
}

static void cdplayer(void);
static void calcpop(void);
static int incd, incalc;

static unsigned short popbuf[56 * 21];
static unsigned long cdts_s[100];
static unsigned char cdtc_s[100];

static unsigned normkey(unsigned k)
{
    if ((k & 0xFF) == 0xE0 && (k >> 8)) k &= 0xFF00;
    else if ((k & 0xFF) == 0) k &= 0xFF00;
    if ((k >> 8) == 0xE0) k = 0x1C00 | (k & 0xFF);
    return k;
}

static int altarmed;

static unsigned getkey(void)
{
    unsigned k;
    unsigned __far *tick = (unsigned __far *)MK_FP(0x40, 0x6C);
    unsigned last = *tick;
    if (injkey) { k = injkey; injkey = 0; return k; }
    for (;;) {
        if (vbon && !_bios_keybrd(_KEYBRD_READY)) vbflush();
        while (!_bios_keybrd(_KEYBRD_READY)) {
            if (clockon && *tick - last >= 18) { last = *tick; drawclock(0); vbflush(); }
            {
                int al = (*(unsigned char __far *)MK_FP(0x40, 0x17) & 8) != 0;
                if (al != shownalt) { dibujar_teclas(al ? altkeys : mainkeys); vbflush(); }
            }
        }
        k = _bios_keybrd(_KEYBRD_READ);
        altarmed = 0;
        lastraw = k;
        k = normkey(k);

        if (k == K_CTRLP && !incd && !incalc) { cdplayer(); continue; }

        if ((k == K_ALTC || k == K_CTRLC) && !clockon && !incd) { calcpop(); continue; }
        return k;
    }
}

static int escpressed(void)
{
    if (_bios_keybrd(_KEYBRD_READY)) {
        if ((_bios_keybrd(_KEYBRD_READ) & 0xFF) == 27) return 1;
    }
    return 0;
}

static void scur(int x, int y)
{
    union REGS r;
    r.h.ah = 2; r.h.bh = 0; r.h.dh = y; r.h.dl = x;
    int86(0x10, &r, &r);
}

static void cshape(int on)
{
    union REGS r;
    r.h.ah = 1;
    r.x.cx = on ? (mono ? 0x0B0C : 0x0607) : 0x2000;
    int86(0x10, &r, &r);
}



static void vinit(void)
{
    union REGS r;
    r.h.ah = 0x0F;
    int86(0x10, &r, &r);
    if (r.h.al == 7) {
        mono = 1;
        vid = (unsigned short __far *)MK_FP(0xB000, 0);

        if (!usrm) usrm = (unsigned short __far *)_fmalloc(4000);
        usr = usrm;
    } else {
        mono = 0;
        vid = (unsigned short __far *)MK_FP(0xB800, 0);
        if (r.h.al != 2 && r.h.al != 3) {
            r.x.ax = 3;
            int86(0x10, &r, &r);
        }

        usr = (unsigned short __far *)MK_FP(0xB800, 0x1000);
    }
    col = mono ? colm : (cscheme == 1 ? colc2 : (cscheme == 2 ? colm : colc));
}

static void saveusr(void)
{
    union REGS r;
    int i;
    if (usr) for (i = 0; i < 2000; i++) usr[i] = vid[i];
    r.h.ah = 3; r.h.bh = 0;
    int86(0x10, &r, &r);
    ucx = r.h.dl; ucy = r.h.dh;
}

static void mostrar_pantalla_usuario(void)
{
    int i;
    unsigned short __far *rv = vbon ? vreal : vid;
    if (usr) for (i = 0; i < 2000; i++) rv[i] = usr[i];
    scur(ucx, ucy);
}

/* Buffer doble para el visor y el editor: se dibuja en RAM y despues se copia
   a video de una vez, para que no parpadee en la placa ISA. */
static void vbstart(void)
{
    if (vbon) return;
    vbuf = (unsigned short *)malloc(4000);
    if (!vbuf) return;
    vreal = vid;
    _fmemcpy((void __far *)vbuf, vreal, 4000);
    vid = (unsigned short __far *)vbuf;
    vbon = 1;
    vdirty = 0;
}

static void vbflush(void)
{
    unsigned st;
    if (!vbon || !vdirty) return;
    vdirty = 0;
    if (!mono) {
        st = 0x3DA;
        while (inp(st) & 8) ;
        while (!(inp(st) & 8)) ;
    }
    _fmemcpy(vreal, (void __far *)vbuf, 4000);
}

static void vbflushq(void)
{
    if (!vbon || !vdirty) return;
    vdirty = 0;
    _fmemcpy(vreal, (void __far *)vbuf, 4000);
}

static void vbstop(void)
{
    if (!vbon) return;
    vbflush();
    vid = vreal;
    free(vbuf);
    vbon = 0;
}

static void vput(int x, int y, int a, int c)
{
    vdirty = 1;
    vid[y * 80 + x] = ((unsigned)col[a] << 8) | (unsigned char)c;
}


static void hline(int x, int y, int w, int a, int c)
{
    unsigned short __far *p = vid + y * 80 + x;
    unsigned v = ((unsigned)col[a] << 8) | (unsigned char)c;
    vdirty = 1;
    while (w-- > 0) *p++ = v;
}

static void vputsn(int x, int y, int a, const char *s, int w)
{
    unsigned short __far *p = vid + y * 80 + x;
    unsigned at = (unsigned)col[a] << 8;
    vdirty = 1;
    while (w > 0 && *s) { *p++ = at | (unsigned char)*s++; w--; }
    while (w > 0) { *p++ = at | ' '; w--; }
}

static int tealtitle(const char *t)
{
    static const char *const l[] = { "Find files", "Found", "Searching", "System information", "Directory",
        "Calculating...", "Mass rename", "Preview", "Editor help", "CD Player", "Configuration", "Copy diskette", "Format diskette", "Label disk", "Calculator", "PicoGUS CD-Rom List", "Menu F2", NULL };
    int i;
    if (!t) return 0;
    for (i = 0; l[i]; i++) if (!strcmp(t, l[i])) return 1;
    return 0;
}

static void box(int x, int y, int w, int h, int a, const char *title)
{
    int i;
    char t[70];
    if (cscheme == 1 && !mono && a == A_DLG) {
        if (tealtitle(title)) { col[A_DLG] = 0x3F; col[A_YEL] = 0x3E; }
        else { col[A_DLG] = 0x70; col[A_YEL] = 0x7E; }
        if (col[A_DLG] == 0x3F) { col[A_BTN] = 0x7E; col[A_BTNH] = 0x70; col[A_ERSH] = 0x30; }
        else { col[A_BTN] = 0x3E; col[A_BTNH] = 0x30; col[A_ERSH] = 0x40; }
    }
    vput(x, y, a, 0xC9); hline(x + 1, y, w - 2, a, 0xCD); vput(x + w - 1, y, a, 0xBB);
    for (i = 1; i < h - 1; i++) {
        vput(x, y + i, a, 0xBA); hline(x + 1, y + i, w - 2, a, ' '); vput(x + w - 1, y + i, a, 0xBA);
    }
    vput(x, y + h - 1, a, 0xC8); hline(x + 1, y + h - 1, w - 2, a, 0xCD); vput(x + w - 1, y + h - 1, a, 0xBC);
    if (title && *title) {
        i = fmt(t, " %.60s ", title);
        vputsn(x + (w - i) / 2, y, a, t, i);
    }
    vdirty = 1;

    if (x + w + 2 <= 80 && y + h < 24) {
        unsigned short __far *p;
        unsigned sa = (unsigned)(mono ? 0x07 : 0x08) << 8;
        for (i = 1; i <= h; i++) {
            p = vid + (y + i) * 80 + x + w;
            p[0] = sa | (unsigned char)p[0];
            p[1] = sa | (unsigned char)p[1];
        }
        p = vid + (y + h) * 80 + x + 2;
        for (i = 0; i < w - 2; i++) p[i] = sa | (unsigned char)p[i];
    }
}

static void vputhot(int x, int y, int a, int ah, const char *s, int w)
{
    int i = 0;
    vputsn(x, y, a, s, w);
    while (s[i] == ' ') i++;
    if (s[i] && i < w) vput(x + i, y, ah, s[i]);
}

static void buttonx(int x, int y, const char *s, int focus, int sh)
{
    int l = strlen(s);
    vputsn(x, y, focus ? A_BTNF : A_BTN, s, l);
    if (cscheme == 1 && !mono) {
        const char *q = s;
        int hp;
        while (*q == ' ') q++;
        hp = q - s;
        if (strstr(s, "Cancel")) hp = strstr(s, "Cancel") - s + 1;
        else if (strstr(s, "Clear")) hp = strstr(s, "Clear") - s + 3;
        if (*q) vput(x + hp, y, focus ? A_SELD : A_BTNH, s[hp]);
    }
    if (cscheme == 1 && !mono && col[A_DLG] == 0x3F) sh = A_ERSH;
    vput(x + l, y, sh, 0xDC);
    hline(x + 1, y + 1, l, sh, 0xDF);
}
#define button(x, y, s, f) buttonx(x, y, s, f, A_DLG)

static void dibujar_teclas(const char **lab)
{
    int i;
    char n[4];
    shownalt = (lab == altkeys);
    for (i = 0; i < 10; i++) {
        if (cscheme == 1 && !mono) {
            fmt(n, "%d", i + 1);
            if (i) vput(i * 8 - 1, 24, A_KEYN, ' ');
            vputsn(i * 8, 24, A_KEYN, n, i < 9 ? 1 : 2);
            vputsn(i * 8 + (i < 9 ? 1 : 2), 24, A_MBLUE, lab[i], 6);
        } else {
            fmt(n, "%2d", i + 1);
            vputsn(i * 8, 24, A_KEYN, n, 2);
            vputsn(i * 8 + 2, 24, A_KEYL, lab[i], 6);
        }
    }
}

static void msgbox(const char *title, const char *text)
{
    box(10, 9, 60, 6, A_ERR, title);
    vputsn(12, 10, A_ERR, text, 56);
    buttonx(37, 12, "  Ok  ", 1, A_ERSH);
    cshape(0);
    getkey();
    cshape(1);
}

static int askkey(const char *title, const char *l1, const char *l2, const char *keys)
{
    const char *lb[4];
    int ks[4], n = 0, i, f = 0, x, tot = 0, c;
    unsigned k;
    (void)l2;
    for (i = 0; keys[i] && n < 3; i++, n++) {
        ks[n] = keys[i];
        lb[n] = keys[i] == 'Y' ? "  Yes   " : keys[i] == 'N' ? "   No   " : "  All   ";
    }
    ks[n] = 27; lb[n] = " Cancel "; n++;
    for (i = 0; i < n; i++) tot += strlen(lb[i]) + 2;
    cshape(0);
    for (;;) {
        box(10, 9, 60, 6, A_DLG, title);
        vputsn(12, 10, A_DLG, l1, 56);
        x = 10 + (60 - tot) / 2;
        for (i = 0; i < n; i++) {
            button(x, 12, lb[i], i == f);
            x += strlen(lb[i]) + 2;
        }
        k = getkey();
        c = k & 0xFF;
        if (c == 27) { c = 27; break; }
        if (c == 13) { c = ks[f]; break; }
        if (k == K_LEFT) f = (f + n - 1) % n;
        else if (k == K_RIGHT || c == 9) f = (f + 1) % n;
        else {
            c = toupper(c);
            if (c && strchr(keys, c)) break;
        }
    }
    cshape(1);
    return c;
}

static int confirm(const char *title, const char *text)
{
    return askkey(title, text, "", "YN") == 'Y';
}

static void status(const char *title, const char *text)
{
    box(10, 10, 60, 4, A_DLG, title);
    vputsn(12, 11, A_DLG, text, 56);
    vputsn(12, 12, A_DLG, "Esc = cancel", 56);
    vbflushq();
}

static int ibhome;
static int ibfresh;

static int inputbox(const char *title, const char *prompt, char *buf, int max)
{
    int l = strlen(buf), cp = ibhome ? 0 : l, off, c, fresh = ibfresh;
    unsigned k;
    ibfresh = 0; ibhome = 0;
    for (;;) {
        box(10, 9, 60, 7, A_DLG, title);
        vputsn(12, 10, A_DLG, prompt, 56);
        off = cp > 53 ? cp - 53 : 0;
        vput(12, 11, A_DLG, '[');
        vputsn(13, 11, fresh ? A_SELD : A_INP, buf + off, 54);
        vput(67, 11, A_DLG, ']');
        button(23, 13, "  Ok  ", 1);
        button(39, 13, " Cancel ", 0);
        scur(13 + cp - off, 11);
        k = getkey();
        c = k & 0xFF;
        if (fresh && c >= 32 && c != '\\') { l = cp = 0; buf[0] = 0; }
        if (c >= 32 || k == K_LEFT || k == K_RIGHT || k == K_HOME || k == K_END || k == K_DEL || c == 8) fresh = 0;
        if (k == K_LEFT) { if (cp) cp--; }
        else if (k == K_RIGHT) { if (cp < l) cp++; }
        else if (k == K_HOME) cp = 0;
        else if (k == K_END) cp = l;
        else if (k == K_DEL) {
            if (cp < l) { memmove(buf + cp, buf + cp + 1, l - cp); l--; }
        }
        else if (c == 13) return 1;
        else if (c == 27) return 0;
        else if (c == 8) {
            if (cp) { memmove(buf + cp - 1, buf + cp, l - cp + 1); cp--; l--; }
        }
        else if (c >= 32 && l < max) {
            memmove(buf + cp + 1, buf + cp, l - cp + 1);
            buf[cp++] = (char)c;
            l++;
        }
    }
}

static int inputbox2(const char *title, const char *lab1, char *b1, int m1, const char *lab2, char *b2, int m2)
{
    char *bf[2];
    int mx[2], ln[2], cp[2], fresh[2], f = 0, i, off, c;
    unsigned k;
    char *buf;
    bf[0] = b1; bf[1] = b2; mx[0] = m1; mx[1] = m2;
    for (i = 0; i < 2; i++) { ln[i] = strlen(bf[i]); cp[i] = 0; fresh[i] = 0; }
    for (;;) {
        box(10, 8, 60, 10, A_DLG, title);
        vputsn(12, 9, A_DLG, lab1, 56);
        vputsn(12, 12, A_DLG, lab2, 56);
        for (i = 0; i < 2; i++) {
            off = cp[i] > 53 ? cp[i] - 53 : 0;
            vput(12, 10 + i * 3, A_DLG, '[');
            vputsn(13, 10 + i * 3, A_INP, bf[i] + off, 54);
            vput(67, 10 + i * 3, A_DLG, ']');
        }
        button(23, 15, "  Ok  ", 1);
        button(39, 15, " Cancel ", 0);
        off = cp[f] > 53 ? cp[f] - 53 : 0;
        scur(13 + cp[f] - off, 10 + f * 3);
        k = getkey();
        c = k & 0xFF;
        buf = bf[f];
        if (k == K_LEFT) { if (cp[f]) cp[f]--; }
        else if (k == K_RIGHT) { if (cp[f] < ln[f]) cp[f]++; }
        else if (k == K_HOME) cp[f] = 0;
        else if (k == K_END) cp[f] = ln[f];
        else if (k == K_UP || k == K_DOWN || c == 9) f ^= 1;
        else if (k == K_DEL) {
            if (cp[f] < ln[f]) { memmove(buf + cp[f], buf + cp[f] + 1, ln[f] - cp[f]); ln[f]--; }
        }
        else if (c == 13) return 1;
        else if (c == 27) return 0;
        else if (c == 8) {
            if (cp[f]) { memmove(buf + cp[f] - 1, buf + cp[f], ln[f] - cp[f] + 1); cp[f]--; ln[f]--; }
        }
        else if (c >= 32 && ln[f] < mx[f]) {
            memmove(buf + cp[f] + 1, buf + cp[f], ln[f] - cp[f] + 1);
            buf[cp[f]++] = (char)c;
            ln[f]++;
        }
    }
}

static void mkpath(char *o, const char *dir, const char *name)
{
    int l;
    strcpy(o, dir);
    l = strlen(o);
    if (l && o[l - 1] != '\\') strcat(o, "\\");
    strcat(o, name);
}

static void absp(char *o, const char *base, const char *in)
{
    int l;
    if (in[0] && in[1] == ':') strcpy(o, in);
    else if (in[0] == '\\') { o[0] = base[0]; o[1] = ':'; strcpy(o + 2, in); }
    else mkpath(o, base, in);
    strupr(o);
    l = strlen(o);
    if (l == 2) strcat(o, "\\");
    else if (l > 3 && o[l - 1] == '\\') o[l - 1] = 0;
}

static int setdrv(int c)
{
    unsigned d = toupper(c) - 'A' + 1, n, cur;
    _dos_setdrive(d, &n);
    _dos_getdrive(&cur);
    return cur != d;
}

static void setcwd(const char *path)
{
    setdrv(path[0]);
    chdir(path);
}

static int isdir(const char *path)
{
    struct find_t ft;
    int l = strlen(path);
    if (l == 3 && path[1] == ':' && path[2] == '\\') return 1;
    if (_dos_findfirst(path, _A_SUBDIR | _A_HIDDEN | _A_SYSTEM, &ft)) return 0;
    return (ft.attrib & _A_SUBDIR) != 0;
}

static int exists(const char *path)
{
    struct find_t ft;
    return _dos_findfirst(path, _A_HIDDEN | _A_SYSTEM | _A_RDONLY, &ft) == 0;
}

static int isexec(const char *n)
{
    const char *e = strrchr(n, '.');
    if (!e) return 0;
    return !stricmp(e, ".EXE") || !stricmp(e, ".COM") || !stricmp(e, ".BAT");
}

static int wmatch(const char *p, const char *s)
{
    for (;;) {
        if (*p == '*') {
            p++;
            if (!*p) return 1;
            do { if (wmatch(p, s)) return 1; } while (*s++);
            return 0;
        }
        if (!*p) return !*s;
        if (!*s) return 0;
        if (*p != '?' && toupper(*p) != toupper(*s)) return 0;
        p++; s++;
    }
}

static int maskmatch(const char *mask, const char *name)
{
    char one[41], nm[14];
    int i;
    strcpy(nm, name);
    if (!strchr(nm, '.')) strcat(nm, ".");
    while (*mask) {
        while (*mask == ' ' || *mask == ',' || *mask == ';') mask++;
        i = 0;
        while (*mask && *mask != ' ' && *mask != ',' && *mask != ';' && i < 40) one[i++] = *mask++;
        one[i] = 0;
        if (i && wmatch(one, nm)) return 1;
    }
    return 0;
}

static int lfn_ok;
static int cmplfn;
static unsigned char wfd[320];
static int cursort;

static int cmpf(const void *a, const void *b)
{
    const FENT *x = (const FENT *)a, *y = (const FENT *)b;
    int dx = (x->attr & _A_SUBDIR) != 0, dy = (y->attr & _A_SUBDIR) != 0, r;
    const char *ex, *ey;
    if (x->name[0] == '.' && !strcmp(x->name, "..")) return -1;
    if (y->name[0] == '.' && !strcmp(y->name, "..")) return 1;
    if (dx != dy) return dy - dx;
    if (!dx) {
        if (cursort == 1) {
            ex = strrchr(x->name, '.'); ey = strrchr(y->name, '.');
            r = strcmp(ex ? ex + 1 : "", ey ? ey + 1 : "");
            if (r) return r;
        } else if (cursort == 2) {
            if (x->date != y->date) return y->date > x->date ? 1 : -1;
            if (x->tim != y->tim) return y->tim > x->tim ? 1 : -1;
        } else if (cursort == 3) {
            if (x->size != y->size) return y->size > x->size ? 1 : -1;
        }
    }
    if (cmplfn) return stricmp(x->lfn[0] ? x->lfn : x->name, y->lfn[0] ? y->lfn : y->name);
    return strcmp(x->name, y->name);
}

/* Nombres largos: se usa la API de nuestro kernel (INT 21h AH=71h). Se detecta con
   71A0h; si el kernel no la tiene, NC trabaja solo con nombres cortos 8.3.
   Las operaciones siempre usan el nombre corto; el largo (23 caracteres) es solo
   para mostrar y para buscar. */
static int lfn_detect(void)
{
    union REGS r;
    struct SREGS sr;
    static char root[] = "C:\\";
    static char fsn[16];
    segread(&sr);
    r.x.ax = 0x71A0;
    r.x.bx = 0;
    r.x.cx = 16;
    r.x.dx = FP_OFF(root);
    sr.ds = FP_SEG(root);
    r.x.di = FP_OFF(fsn);
    sr.es = FP_SEG(fsn);
    int86x(0x21, &r, &r, &sr);
    if (r.x.cflag || r.x.ax == 0x7100) return 0;
    return (r.x.bx & 0x4000) != 0;
}

static void lfn_names(PANEL *p)
{
    union REGS r;
    struct SREGS sr;
    char pat[90];
    const char *sh, *ln;
    unsigned h;
    int j = 0, k, idx;
    if (!p->n) return;
    mkpath(pat, p->path, "*.*");
    segread(&sr);
    r.x.ax = 0x714E;
    r.x.cx = ATTR_ALL;
    r.x.si = 1;
    r.x.dx = FP_OFF(pat);
    sr.ds = FP_SEG(pat);
    r.x.di = FP_OFF(wfd);
    sr.es = FP_SEG(wfd);
    int86x(0x21, &r, &r, &sr);
    if (r.x.cflag) return;
    h = r.x.ax;
    for (;;) {
        ln = (const char *)wfd + 0x2C;
        sh = (const char *)wfd + 0x130;
        if (!sh[0]) sh = ln;
        for (k = 0; k < p->n; k++) {
            idx = (j + k) % p->n;
            if (!stricmp(p->f[idx].name, sh)) {
                if (stricmp(sh, ln)) {
                    strncpy(p->f[idx].lfn, ln, 23);
                    p->f[idx].lfn[23] = 0;
                }
                j = idx + 1;
                break;
            }
        }
        r.x.ax = 0x714F;
        r.x.bx = h;
        r.x.si = 1;
        r.x.di = FP_OFF(wfd);
        sr.es = FP_SEG(wfd);
        int86x(0x21, &r, &r, &sr);
        if (r.x.cflag) break;
    }
    r.x.ax = 0x71A1;
    r.x.bx = h;
    int86x(0x21, &r, &r, &sr);
}

static char jpath[8][68];
static int njoin;

static unsigned char __far *getlol(void)
{
    union REGS r;
    struct SREGS s;
    segread(&s);
    r.h.ah = 0x52;
    intdosx(&r, &r, &s);
    return (unsigned char __far *)MK_FP(s.es, r.x.bx);
}

static void loadjoins(void)
{
    unsigned char __far *lol, __far *cds, __far *c;
    int d, n, esz = 0x58;
    njoin = 0;
    if (_osmajor < 3) return;
    if (_osmajor == 3) esz = 0x51;
    lol = getlol();
    n = lol[0x21];
    cds = *(unsigned char __far * __far *)(lol + 0x16);
    if (!cds || FP_OFF(cds) == 0xFFFF) return;
    for (d = 0; d < n && njoin < 8; d++) {
        c = cds + d * esz;
        if (*(unsigned __far *)(c + 0x43) & 0x2000) {
            _fstrncpy((char __far *)jpath[njoin], (char __far *)c, 67);
            jpath[njoin][67] = 0;
            njoin++;
        }
    }
}

static int isjoined(const char *dir, const char *name)
{
    char b[100];
    int i;
    if (!njoin) return 0;
    mkpath(b, dir, name);
    for (i = 0; i < njoin; i++)
        if (!stricmp(b, jpath[i])) return 1;
    return 0;
}

static int cargar_directorio(PANEL *p)
{
    struct find_t ft;
    char pat[90];
    unsigned rc;
    FENT *e;
    int Hay_up = 0;

    loadjoins();
    mkpath(pat, p->path, "*.*");
    rc = _dos_findfirst(pat, ATTR_ALL, &ft);
    if (rc && rc != 2 && rc != 0x12) return -1;
    free(p->f);
    p->f = NULL; p->cap = 0; p->n = 0; p->nsel = 0;
    while (!rc) {
        if (!strcmp(ft.name, "..")) Hay_up = 1;
        if (strcmp(ft.name, ".")) {
            if (p->n == p->cap) {
                if (p->cap >= MAXF) break;
                e = (FENT *)realloc(p->f, (p->cap + 64) * sizeof(FENT));
                if (!e) break;
                p->f = e;
                p->cap += 64;
            }
            e = &p->f[p->n++];
            strcpy(e->name, ft.name);
            e->lfn[0] = 0;
            if (!(ft.attrib & _A_SUBDIR)) strlwr(e->name);
            e->attr = ft.attrib;
            e->sel = 0;
            e->size = ft.size;
            e->date = ft.wr_date;
            e->tim = ft.wr_time;
        }
        rc = _dos_findnext(&ft);
    }
    if (!Hay_up && strlen(p->path) > 3)
    {
        if (p->n == p->cap) {
            e = (FENT *)realloc(p->f, (p->cap + 1) * sizeof(FENT));
            if (e) { p->f = e; p->cap++; }
        }
        if (p->n < p->cap)
        {
            e = &p->f[p->n++];
            strcpy(e->name, "..");
            e->lfn[0] = 0;
            e->attr = _A_SUBDIR;
            e->sel = 0;
            e->size = 0;
            e->date = 0;
            e->tim = 0;
        }
    }
    if (p->brief == 2 && lfn_ok) lfn_names(p);
    cursort = p->sort;
    cmplfn = p->brief == 2;
    if (p->n > 1 && p->sort != 4) qsort(p->f, p->n, sizeof(FENT), cmpf);
    return 0;
}

static void fixtop(PANEL *p);
static void findcur(PANEL *p, const char *nm);

static void reordenar(PANEL *p)
{
    char nm[13];
    nm[0] = 0;
    if (p->n) strcpy(nm, p->f[p->cur].name);
    cursort = p->sort;
    cmplfn = p->brief == 2;
    if (p->n > 1 && p->sort != 4) qsort(p->f, p->n, sizeof(FENT), cmpf);
    findcur(p, nm);
}

static void fixtop(PANEL *p)
{
    if (p->cur >= p->n) p->cur = p->n - 1;
    if (p->cur < 0) p->cur = 0;
    if (p->brief == 1) {
        if (p->cur < p->top) p->top = p->cur / BROWS * BROWS;
        if (p->cur >= p->top + 3 * BROWS) p->top = (p->cur / BROWS - 2) * BROWS;
        if (p->top < 0) p->top = 0;
        p->top = p->top / BROWS * BROWS;
        return;
    }
    if (p->top > p->cur) p->top = p->cur;
    if (p->cur >= p->top + PROWS) p->top = p->cur - PROWS + 1;
    if (p->top < 0) p->top = 0;
}

static void findcur(PANEL *p, const char *nm)
{
    int i;
    for (i = 0; i < p->n; i++)
        if (!stricmp(p->f[i].name, nm)) { p->cur = i; break; }
    fixtop(p);
}

static void recount(PANEL *p)
{
    int i;
    p->nsel = 0;
    for (i = 0; i < p->n; i++) if (p->f[i].sel) p->nsel++;
}

static void stripdir(char *path, char *nm)
{
    char *s = strrchr(path, '\\');
    if (nm) nm[0] = 0;
    if (!s) return;
    if (nm) { strncpy(nm, s + 1, 12); nm[12] = 0; }
    if (s - path == 2) s[1] = 0; else *s = 0;
}

static void recargar(int i)
{
    PANEL *p = &paneles[i];
    char nm[13];
    nm[0] = 0;
    if (p->n) strcpy(nm, p->f[p->cur].name);
    while (cargar_directorio(p)) {
        if (strlen(p->path) <= 3) { p->n = 0; break; }
        stripdir(p->path, NULL);
    }
    findcur(p, nm);
}

static int chpanel(PANEL *p, const char *np, const char *sel)
{
    char old[80];
    strcpy(old, p->path);
    strcpy(p->path, np);
    if (cargar_directorio(p)) {
        strcpy(p->path, old);
        cargar_directorio(p);
        fixtop(p);
        msgbox("Error", "Cannot read directory");
        return -1;
    }
    p->cur = 0; p->top = 0;
    if (sel) findcur(p, sel);
    return 0;
}

static void cdpanel(int i, const char *arg)
{
    PANEL *p = &paneles[i];
    char np[90];
    setcwd(p->path);
    if (arg[0] && arg[1] == ':') {
        if (setdrv(arg[0])) { msgbox("Error", "Invalid drive"); return; }
        arg += 2;
    }
    if (*arg && chdir(arg)) { msgbox("Error", "Directory not found"); return; }
    if (!getcwd(np, 80)) { msgbox("Error", "Drive not ready"); return; }
    chpanel(p, np, NULL);
}

static void dibujar_fila(PANEL *p, int i, int r)
{
    FENT *e;
    int k, a;
    char b[90], nm[13], sz[16];
        k = p->top + r;
        if (p->brief == 2) {
            if (k < p->n) {
                e = &p->f[k];
                if (!strcmp(e->name, "..")) strcpy(sz, "  UP-DIR");
                else if ((e->attr & _A_SUBDIR) && isjoined(p->path, e->name)) strcpy(sz, "  <JOIN>");
                else if (e->attr & _A_SUBDIR) strcpy(sz, "   <DIR>");
                else if (e->size < 100000000L) fmt(sz, "%9ld", e->size);
                else fmt(sz, "%7ldK", e->size >> 10);
                fmt(b, "%-28.28s%c%9s", e->lfn[0] ? e->lfn : e->name, 0xB3, sz);
                a = e->sel ? A_SEL : ((e->attr & _A_SUBDIR) ? A_DIR : A_NORM);
                if (i == activo && k == p->cur) a = e->sel ? A_SELCUR : A_CUR;
            } else {
                fmt(b, "%28s%c%9s", "", 0xB3, "");
                a = A_NORM;
            }
            vputsn(p->x + 1, PY + 2 + r, a, b, 38);
            return;
        }
        if (k < p->n) {
            e = &p->f[k];

            memset(nm, ' ', 12); nm[12] = 0;
            if (e->name[0] == '.') memcpy(nm, e->name, strlen(e->name));
            else {
                const char *s = e->name;
                int j = 0;
                while (*s && *s != '.' && j < 8) nm[j++] = *s++;
                if (*s == '.') { s++; j = 9; while (*s && j < 12) nm[j++] = *s++; }
            }
            if (!strcmp(e->name, "..")) fmt(sz, " %cUP--DIR%c", 0x10, 0x11);
            else if ((e->attr & _A_SUBDIR) && isjoined(p->path, e->name)) fmt(sz, " %c JOINED%c", 0x10, 0x11);
            else if (e->attr & _A_SUBDIR) fmt(sz, " %cSUB-DIR%c", 0x10, 0x11);
            else fmt(sz, "%10ld", e->size);
            fmt(b, "%s%c%s%c%02u-%02u-%02u%c%02u:%02u", nm, 0xB3, sz, 0xB3,
                e->date & 31, (e->date >> 5) & 15, ((e->date >> 9) + 80) % 100, 0xB3,
                e->tim >> 11, (e->tim >> 5) & 63);
            a = e->sel ? A_SEL : ((e->attr & _A_SUBDIR) ? A_DIR : A_NORM);
            if (i == activo && k == p->cur) a = e->sel ? A_SELCUR : A_CUR;
        } else {
            fmt(b, "%12s%c%10s%c%8s%c%5s", "", 0xB3, "", 0xB3, "", 0xB3, "");
            a = A_NORM;
        }
        vputsn(p->x + 1, PY + 2 + r, a, b, 38);
}

static void drawinfo(PANEL *p)
{
    FENT *e;
    int x = p->x, r = PY + 3 + PROWS, k;
    char b[90];
    unsigned long sb;
    if (p->nsel) {
        sb = 0;
        for (k = 0; k < p->n; k++) if (p->f[k].sel) sb += p->f[k].size;
        k = fmt(b, "%lu bytes in %d sel.", sb, p->nsel);
        if (k > 38) k = 38;
        vputsn(x + 1, r, A_SEL, "", 38);
        vputsn(x + 1 + (38 - k) / 2, r, A_SEL, b, k);
    } else if (p->n) {
        e = &p->f[p->cur];
        if (p->brief == 2) {
            if (e->attr & _A_SUBDIR) fmt(b, "%-23.23s <DIR>", e->lfn[0] ? e->lfn : e->name);
            else fmt(b, "%-23.23s %ld", e->lfn[0] ? e->lfn : e->name, e->size);
        }
        else if (p->brief == 1) {
            if (e->attr & _A_SUBDIR) fmt(b, "%-12s %10s %02u-%02u-%02u %02u:%02u", e->name, "<DIR>",
                e->date & 31, (e->date >> 5) & 15, ((e->date >> 9) + 80) % 100, e->tim >> 11, (e->tim >> 5) & 63);
            else fmt(b, "%-12s %10ld %02u-%02u-%02u %02u:%02u", e->name, e->size,
                e->date & 31, (e->date >> 5) & 15, ((e->date >> 9) + 80) % 100, e->tim >> 11, (e->tim >> 5) & 63);
        }
        else if (e->attr & _A_SUBDIR) fmt(b, "%-13s<DIR>", e->name);
        else fmt(b, "%-13s%ld", e->name, e->size);
        vputsn(x + 1, r, A_NORM, b, 38);
    } else vputsn(x + 1, r, A_NORM, "", 38);
}

static void dibujar_panel(int i)
{
    PANEL *p = &paneles[i];
    FENT *e;
    int x = p->x, r, k, a;
    char b[90], nm[13], sz[16];
    const char *t;
    unsigned long sb;

    vput(x, PY, A_BORD, 0xC9); hline(x + 1, PY, 38, A_BORD, 0xCD); vput(x + 39, PY, A_BORD, 0xBB);
    k = strlen(p->path);
    t = p->path;
    if (k > 34) { t += k - 34; k = 34; }
    fmt(b, " %s ", t);
    vputsn(x + (40 - (k + 2)) / 2, PY, i == activo ? A_CUR : A_BORD, b, k + 2);
    for (r = PY + 1; r < PY + PROWS + 4; r++) { vput(x, r, A_BORD, 0xBA); vput(x + 39, r, A_BORD, 0xBA); }

    if (p->brief == 0) {
        fmt(b, "   Name     %c  Bytes   %c  Date  %c Time", 0xB3, 0xB3, 0xB3);
        vputsn(x + 1, PY + 1, A_HEAD, b, 38);
    } else if (p->brief == 2) {
        fmt(b, "%-28s%c%9s", " Long name", 0xB3, "  Bytes");
        vputsn(x + 1, PY + 1, A_HEAD, b, 38);
    }

    for (r = 0; r < BROWS && p->brief == 1; r++) {
        int cl;
        for (cl = 0; cl < 3; cl++) {
            k = p->top + cl * BROWS + r;
            if (k < p->n) {
                e = &p->f[k];
                memset(nm, ' ', 12); nm[12] = 0;
                if (e->name[0] == '.') memcpy(nm, e->name, strlen(e->name));
                else {
                    const char *s2 = e->name;
                    int j = 0;
                    while (*s2 && *s2 != '.' && j < 8) nm[j++] = *s2++;
                    if (*s2 == '.') { s2++; j = 9; while (*s2 && j < 12) nm[j++] = *s2++; }
                }
                a = e->sel ? A_SEL : ((e->attr & _A_SUBDIR) ? A_DIR : A_NORM);
                if (i == activo && k == p->cur) a = e->sel ? A_SELCUR : A_CUR;
            } else { memset(nm, ' ', 12); nm[12] = 0; a = A_NORM; }
            vputsn(x + 1 + cl * 13, PY + 1 + r, a, nm, 12);
            if (cl < 2) vput(x + 13 + cl * 13, PY + 1 + r, A_NORM, 0xB3);
        }
    }
    for (r = 0; r < PROWS && p->brief != 1; r++) dibujar_fila(p, i, r);

    r = PY + 2 + PROWS;
    vput(x, r, A_BORD, 0xC7); hline(x + 1, r, 38, A_BORD, 0xC4); vput(x + 39, r, A_BORD, 0xB6);
    if (p->brief == 1) { vput(x + 13, r, A_BORD, 0xC1); vput(x + 26, r, A_BORD, 0xC1); }
    else if (p->brief == 2) { vput(x + 29, r, A_BORD, 0xC1); }
    else { vput(x + 13, r, A_BORD, 0xC1); vput(x + 24, r, A_BORD, 0xC1); vput(x + 33, r, A_BORD, 0xC1); }
    r++;

    drawinfo(p);
    r++;

    vput(x, r, A_BORD, 0xC8); hline(x + 1, r, 38, A_BORD, 0xCD); vput(x + 39, r, A_BORD, 0xBC);
}

static int dtop[2], dcur[2];
static int needfull = 1, moved;

static void fastdraw(void)
{
    PANEL *p = &paneles[activo];
    int i = activo, d = p->top - dtop[i], r, x = p->x + 1;
    int rows[3], nr = 0, j;

    if (p->brief == 1 || d > 1 || d < -1) dibujar_panel(i);
    else {
        if (d == 1) {
            for (r = 0; r < PROWS - 1; r++)
                _fmemmove(vid + (PY + 2 + r) * 80 + x, vid + (PY + 3 + r) * 80 + x, 76);
            rows[nr++] = PROWS - 1;
        } else if (d == -1) {
            for (r = PROWS - 1; r > 0; r--)
                _fmemmove(vid + (PY + 2 + r) * 80 + x, vid + (PY + 1 + r) * 80 + x, 76);
            rows[nr++] = 0;
        }
        rows[nr++] = dcur[i] - p->top;
        rows[nr++] = p->cur - p->top;
        for (j = 0; j < nr; j++)
            if (rows[j] >= 0 && rows[j] < PROWS) dibujar_fila(p, i, rows[j]);
        drawinfo(p);
        vdirty = 1;
    }
    dtop[i] = p->top; dcur[i] = p->cur;
}

static void markdrawn(void)
{
    dtop[0] = paneles[0].top; dcur[0] = paneles[0].cur;
    dtop[1] = paneles[1].top; dcur[1] = paneles[1].cur;
    needfull = 0; moved = 0;
}

static void drawcmd(void)
{
    char b[220];
    int l, o;
    l = fmt(b, "%s>%s", paneles[activo].path, cmd);
    o = l > 79 ? l - 79 : 0;
    vputsn(0, 23, A_CMD, b + o, 80);
    scur(l - o, 23);
}

#define NMENU 7
static const char *mtitle[NMENU] = { "Left", "Files", "Disk", "Commands", "Utils", "Options", "Right" };
static const int mpos[NMENU] = { 2, 10, 19, 27, 39, 48, 59 };

static void drawclock(int force)
{
    struct dostime_t t;
    char b[8];
    if (!mostrar_reloj) {
        if (force) vputsn(74, 0, A_KEYL, "      ", 6);
        return;
    }
    _dos_gettime(&t);
    if (!force && t.minute == lastmin) return;
    lastmin = t.minute;
    fmt(b, "%2d:%02d", t.hour, t.minute);
    vputsn(74, 0, A_CLOCK, b, 6);
}

static void drawmenu(void)
{
    int i;
    vputsn(0, 0, A_KEYL, "  Left    Files    Disk    Commands    Utils    Options    Right", 74);
    for (i = 0; i < NMENU; i++) vput(mpos[i], 0, A_HOT, mtitle[i][0]);
    drawclock(1);
}

static void drawall(void)
{
    if (cscheme == 1 && !mono) { col[A_DLG] = 0x70; col[A_YEL] = 0x7E; col[A_BTN] = 0x3E; col[A_BTNH] = 0x30; col[A_ERSH] = 0x40; }
    drawmenu();
    dibujar_panel(0);
    dibujar_panel(1);
    drawcmd();
    dibujar_teclas(mainkeys);
}

static void selmask(PANEL *p, const char *mask, int on)
{
    int i;
    for (i = 0; i < p->n; i++) {
        if (!strcmp(p->f[i].name, "..")) continue;
        if (maskmatch(mask, p->f[i].name)) p->f[i].sel = (unsigned char)on;
    }
    recount(p);
}

static void selonly(PANEL *p, int dirs)
{
    int i, d;
    for (i = 0; i < p->n; i++) {
        if (!strcmp(p->f[i].name, "..")) continue;
        d = (p->f[i].attr & _A_SUBDIR) != 0;
        p->f[i].sel = (unsigned char)(d == dirs);
    }
    recount(p);
}

static void doselect(int on)
{
    if (!inputbox(on ? "Select" : "Unselect", "Mask (e.g. *.* *.TXT):", selm, 40)) return;
    if (selm[0]) selmask(&paneles[activo], selm, on);
}

static void invertsel(PANEL *p)
{
    int i;
    for (i = 0; i < p->n; i++) {
        if (!strcmp(p->f[i].name, "..") || (p->f[i].attr & _A_SUBDIR)) continue;
        p->f[i].sel ^= 1;
    }
    recount(p);
}

static void doattr(void)
{
    static const unsigned fl[4] = { _A_RDONLY, _A_ARCH, _A_HIDDEN, _A_SYSTEM };
    static const char *nmz[4] = { "Read-only", "Archive", "Hidden", "System" };
    PANEL *p = &paneles[activo];
    FENT *e;
    unsigned at = 0, na, old;
    int on[4], f = 0, i, nf = 0, ok = 0;
    unsigned k;
    char path[100], b[40];

    if (!p->n) return;
    for (i = 0; i < p->n; i++) if (p->nsel ? p->f[i].sel : (i == p->cur)) {
        if (!strcmp(p->f[i].name, "..")) continue;
        if (!nf) at = p->f[i].attr;
        nf++;
    }
    if (!nf) return;
    for (i = 0; i < 4; i++) on[i] = (at & fl[i]) != 0;
    cshape(0);
    for (;;) {
        box(25, 7, 30, 11, A_DLG, "Attributes");
        if (nf > 1) fmt(b, "%d files", nf); else fmt(b, "%.12s", p->f[p->cur].name);
        vputsn(27, 8, A_DLG, b, 26);
        for (i = 0; i < 4; i++) {
            fmt(b, "[%c] %s", on[i] ? 'x' : ' ', nmz[i]);
            vputhot(28, 10 + i, i == f ? A_SELD : A_DLG, i == f ? A_SELHOT : A_HOT, b + 0, 22);
        }
        button(29, 15, "  Ok  ", 0);
        button(41, 15, " Cancel ", 0);
        k = getkey();
        if (k == K_ESC) break;
        if (k == K_ENTER) { ok = 1; break; }
        if (k == K_UP) f = f ? f - 1 : 3;
        else if (k == K_DOWN || k == K_TAB) f = (f + 1) & 3;
        else if ((k & 0xFF) == ' ') on[f] ^= 1;
        else {
            i = toupper(k & 0xFF);
            if (i == 'R') on[0] ^= 1;
            else if (i == 'A') on[1] ^= 1;
            else if (i == 'H') on[2] ^= 1;
            else if (i == 'S') on[3] ^= 1;
        }
    }
    cshape(1);
    if (!ok) return;
    na = 0;
    for (i = 0; i < 4; i++) if (on[i]) na |= fl[i];
    for (i = 0; i < p->n; i++) if (p->nsel ? p->f[i].sel : (i == p->cur)) {
        e = &p->f[i];
        if (!strcmp(e->name, "..")) continue;
        mkpath(path, p->path, e->name);
        if (_dos_getfileattr(path, &old)) continue;
        old = (old & ~0x27u) | na;
        if (e->attr & _A_SUBDIR) old &= ~(unsigned)_A_SUBDIR;
        _dos_setfileattr(path, old);
    }
    recargar(activo);
}

static void dirinfo(PANEL *p, FENT *e)
{
    static const unsigned fl[4] = { _A_RDONLY, _A_ARCH, _A_HIDDEN, _A_SYSTEM };
    static const char *nmz[4] = { "Read-only", "Archive", "Hidden", "System" };
    char (*q)[80];
    int nq = 1, qi = 0, i, f = 0, trunc = 0, stop = 0, on[5], ok = 0;
    unsigned long bytes = 0, nfile = 0;
    unsigned ndir = 0, at = 0, na, old, rc;
    struct find_t ft;
    char sp[100], fp[100], b[60];
    unsigned k;

    q = (char (*)[80])malloc(200 * 80);
    if (!q) { msgbox("Error", "Out of memory"); return; }
    mkpath(q[0], p->path, e->name);
    cshape(0);
    box(22, 9, 36, 5, A_DLG, "Calculating...");
    vputsn(24, 10, A_DLG, "Esc = stop", 32);
    while (qi < nq && !stop) {
        fmt(b, "%lu files, %u directories", nfile, ndir);
        vputsn(24, 11, A_DLG, b, 32);
        vbflushq();
        mkpath(sp, q[qi], "*.*");
        rc = _dos_findfirst(sp, ATTR_ALL, &ft);
        while (!rc) {
            if (ft.name[0] == '.' && (!ft.name[1] || (ft.name[1] == '.' && !ft.name[2]))) { }
            else if (ft.attrib & _A_SUBDIR) {
                ndir++;
                if (nq < 200 && strlen(q[qi]) + 14 < 80) mkpath(q[nq++], q[qi], ft.name);
                else trunc = 1;
            } else { nfile++; bytes += ft.size; }
            if (escpressed()) { stop = 1; break; }
            rc = _dos_findnext(&ft);
        }
        qi++;
    }
    if (_dos_getfileattr(q[0], &at)) at = 0;
    for (i = 0; i < 4; i++) on[i] = (at & fl[i]) != 0;
    on[4] = 0;
    for (;;) {
        box(18, 4, 44, 17, A_DLG, "Directory");
        fmt(b, "%.12s", e->name);
        vputsn(20, 5, A_DLG, b, 40);
        fmt(b, "Total size  : %lu bytes", bytes);
        vputsn(20, 7, A_DLG, b, 40);
        fmt(b, "Files       : %lu", nfile);
        vputsn(20, 8, A_DLG, b, 40);
        fmt(b, "Directories : %u", ndir);
        vputsn(20, 9, A_DLG, b, 40);
        vputsn(20, 10, A_DLG, stop || trunc ? "(count is incomplete)" : "", 40);
        for (i = 0; i < 4; i++) {
            fmt(b, "[%c] %s", on[i] ? 'x' : ' ', nmz[i]);
            vputsn(22, 12 + i, i == f ? A_SELD : A_DLG, b, 20);
        }
        fmt(b, "[%c] Apply to contents too", on[4] ? 'x' : ' ');
        vputsn(22, 16, 4 == f ? A_SELD : A_DLG, b, 36);
        button(24, 18, "  Ok  ", 0);
        button(40, 18, " Cancel ", 0);
        vputsn(20, 20, A_DLG, "Space = mark   Enter = apply   Esc = exit", 40);
        k = getkey();
        if (k == K_ESC) break;
        if (k == K_ENTER) { ok = 1; break; }
        if (k == K_UP) f = f ? f - 1 : 4;
        else if (k == K_DOWN || k == K_TAB) f = (f + 1) % 5;
        else if ((k & 0xFF) == ' ') on[f] ^= 1;
        else {
            i = toupper(k & 0xFF);
            if (i == 'R') on[0] ^= 1;
            else if (i == 'A') on[1] ^= 1;
            else if (i == 'H') on[2] ^= 1;
            else if (i == 'S') on[3] ^= 1;
        }
    }
    cshape(1);
    if (ok) {
        na = 0;
        for (i = 0; i < 4; i++) if (on[i]) na |= fl[i];
        for (i = 0; i < (on[4] ? nq : 1); i++) {
            if (_dos_getfileattr(q[i], &old) == 0)
                _dos_setfileattr(q[i], (old & ~0x27u & ~(unsigned)_A_SUBDIR) | na);
            if (i == 0 && !on[4]) break;
            mkpath(sp, q[i], "*.*");
            rc = _dos_findfirst(sp, ATTR_ALL, &ft);
            while (!rc) {
                if (!(ft.attrib & _A_SUBDIR)) {
                    mkpath(fp, q[i], ft.name);
                    _dos_setfileattr(fp, (ft.attrib & ~0x27u) | na);
                }
                rc = _dos_findnext(&ft);
            }
        }
        recargar(activo);
    }
    free(q);
}

static void savestate(void)
{
    int i;
    memset(&st, 0, sizeof st);
    for (i = 0; i < 2; i++) {
        strcpy(st.path[i], paneles[i].path);
        if (paneles[i].n) strcpy(st.cur[i], paneles[i].f[paneles[i].cur].name);
        st.top[i] = paneles[i].top;
        st.brief[i] = paneles[i].brief;
        st.sort[i] = paneles[i].sort;
    }
    st.activo = activo;
    st.scheme = cscheme;
    st.clock = mostrar_reloj;
    st.confx = confirmar_salida;
    st.imgdrv = imgdrv;
    _fmemcpy(&lsh->u.s, &st, sizeof st);
    lsh->have = 1;
}

static unsigned hexval(const char *s)
{
    unsigned v = 0;
    int i, c;
    for (i = 0; i < 4; i++) {
        c = toupper(s[i]);
        if (c >= '0' && c <= '9') c -= '0';
        else if (c >= 'A' && c <= 'F') c -= 'A' - 10;
        else return 0;
        v = v * 16 + c;
    }
    return v;
}

static void findloader(int argc, char **argv)
{
    int i;
    LSHARE __far *l;
    for (i = 1; i < argc; i++) {
        if (strnicmp(argv[i], "/L:", 3) || strlen(argv[i]) != 12) continue;
        l = (LSHARE __far *)MK_FP(hexval(argv[i] + 3), hexval(argv[i] + 8));
        if (!_fmemcmp(l->sig, "NCL1", 4)) lsh = l;
    }
}

static int quiet;

static void runcmd(const char *c, int direct)
{
    PANEL *p = &paneles[activo];
    char b[260];
    const char *cs;
    int l;

    if (lsh) {
        mkpath(b, p->path, c);
        if (direct && strlen(b) < 80) {
            _fstrcpy(lsh->prog, b);
            b[0] = 0;
        } else {
            cs = getenv("COMSPEC");
            if (!cs || strlen(cs) >= 80) cs = "C:\\COMMAND.COM";
            _fstrcpy(lsh->prog, cs);
            fmt(b, " /C %.120s", c);
        }
        l = strlen(b);
        lsh->tail[0] = (unsigned char)l;
        _fmemcpy(lsh->tail + 1, b, l);
        lsh->tail[l + 1] = 13;
        savestate();
        lsh->err = 0;
    }
    setcwd(p->path);
    if (!quiet) {
        mostrar_pantalla_usuario();
        cshape(1);
        if (ucx) dputs("\r\n");
        dputs(p->path);
        dputs(">");
        dputs(c);
        dputs("\r\n");
    }
    if (lsh) { lsh->run = 1; exit(1); }

    ddvalid = 0;
    _nheapshrink();
    vbstop();
    system(c);
    vinit();
    saveusr();
    vbstart();
    cshape(1);
    recargar(0);
    recargar(1);
}

static char extdir[80];
static char extbuf[1024];

static int extlookup(const char *name, char *out)
{
    char path[100], *p, *q, *eol;
    const char *e = strrchr(name, '.'), *s;
    int fd, n, l, o;

    if (!e || !e[1]) return 0;
    e++;
    l = strlen(e);
    fmt(path, "%sNC.EXT", extdir);
    fd = open(path, O_RDONLY | O_BINARY);
    if (fd < 0) fd = open("NC.EXT", O_RDONLY | O_BINARY);
    if (fd < 0) return 0;
    n = read(fd, extbuf, sizeof(extbuf) - 1);
    close(fd);
    if (n <= 0) return 0;
    extbuf[n] = 0;
    for (p = extbuf; *p; p = eol) {
        eol = p;
        while (*eol && *eol != '\n') eol++;
        if (*eol) *eol++ = 0;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == ';' || !*p) continue;
        q = strchr(p, '=');
        if (!q || q - p != l || strnicmp(p, e, l)) continue;
        q++;
        while (*q == ' ') q++;
        o = 0;
        while (*q && *q != '\r' && o < 110) {
            if (*q == '%' && (q[1] == 'f' || q[1] == 'd' || q[1] == 'x')) {
                s = q[1] == 'f' ? name : q[1] == 'd' ? extdir :
#ifdef _X286
                    "286";
#else
                    "86";
#endif
                while (*s && o < 110) out[o++] = *s++;
                q += 2;
            } else out[o++] = *q++;
        }
        while (o && out[o - 1] == ' ') o--;
        out[o] = 0;
        return o > 0;
    }
    return 0;
}

static void saveini(void)
{
    char path[100], b[80];
    int fd, l;
    fmt(path, "%sNC.INI", extdir);
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE);
    if (fd < 0) return;
    l = fmt(b, "B0=%d\r\nB1=%d\r\nS0=%d\r\nS1=%d\r\nC=%d\r\nK=%d\r\nX=%d\r\n", paneles[0].brief, paneles[1].brief, paneles[0].sort, paneles[1].sort, cscheme, mostrar_reloj, confirmar_salida);
    write(fd, b, l);
    close(fd);
}

static void loadini(void)
{
    char path[100], *p;
    int fd, n, v;
    fmt(path, "%sNC.INI", extdir);
    fd = open(path, O_RDONLY | O_BINARY);
    if (fd < 0) return;
    n = read(fd, extbuf, sizeof(extbuf) - 1);
    close(fd);
    if (n <= 0) return;
    extbuf[n] = 0;
    for (p = extbuf; *p; p++) {
        if ((p == extbuf || p[-1] == '\n') && (p[0] == 'B' || p[0] == 'S') && (p[1] == '0' || p[1] == '1') && p[2] == '=') {
            v = atoi(p + 3);
            if (p[0] == 'B') paneles[p[1] - '0'].brief = v < 0 || v > 2 ? 0 : v;
            else paneles[p[1] - '0'].sort = v < 0 || v > 4 ? 0 : v;
        }
        if ((p == extbuf || p[-1] == '\n') && p[1] == '=') {
            if (p[0] == 'C') { v = atoi(p + 2); cscheme = v < 0 || v > 2 ? 0 : v; }
            else if (p[0] == 'K') mostrar_reloj = atoi(p + 2) != 0;
            else if (p[0] == 'X') confirmar_salida = atoi(p + 2) != 0;
        }
    }
    col = mono ? colm : (cscheme == 1 ? colc2 : (cscheme == 2 ? colm : colc));
}

static void panelmode(int side, int mode)
{
    PANEL *p = &paneles[side];
    if (mode == 2 && !lfn_ok) mode = 0;
    p->brief = mode;
    recargar(side);
    fixtop(p);
    saveini();
}

static void nextmode(int side)
{
    PANEL *p = &paneles[side];
    p->brief++;
    if (p->brief == 2 && !lfn_ok) p->brief = 0;
    if (p->brief > 2) p->brief = 0;
    if (p->brief == 2 || p->brief == 0) recargar(side);
    fixtop(p);
    saveini();
}

static void quit(void)
{
    if (confirmar_salida && !confirm("Quit", "Quit Noname Commander ?")) return;
    setcwd(paneles[activo].path);
    mostrar_pantalla_usuario();
    cshape(1);
    exit(0);
}

static void execline(char *c)
{
    char *a;
    while (*c == ' ') c++;
    if (!*c) return;
    if (c[1] == ':' && c[2] == 0) cdpanel(activo, c);
    else if (toupper(c[0]) == 'C' && toupper(c[1]) == 'D' &&
             (c[2] == ' ' || c[2] == '\\' || c[2] == '.' || c[2] == 0)) {
        a = c + 2;
        while (*a == ' ') a++;
        if (*a) cdpanel(activo, a);
    } else runcmd(c, 0);
    cmd[0] = 0; cmdlen = 0;
}

static unsigned cbseg, cbsz;
static int pg_on, pg_last, pg_del, pg_force;
static unsigned pg_t0;
static const char *pg_title, *pg_verb;
static char pg_name[90], pg_dest[90];

static unsigned pg_ticks(void)
{
    return *(unsigned __far *)MK_FP(0x40, 0x6C);
}

static void pg_begin(const char *title, const char *verb, int del)
{
    pg_title = title; pg_verb = verb; pg_del = del;
    pg_on = 0; pg_last = -1; pg_name[0] = 0; pg_dest[0] = 0;
    pg_t0 = pg_ticks();
}

static void pg_line(int y, const char *s)
{
    char t[48];
    int l = strlen(s);
    if (l > 40) { fmt(t, "...%s", s + l - 37); l = 40; }
    else strcpy(t, s);
    vputsn(19, y, A_DLG, "", 42);
    vputsn(19 + (42 - l) / 2, y, A_DLG, t, l);
}

static void pg_paint_gauge(void)
{
    int i, f = pg_last < 0 ? 0 : pg_last;
    for (i = 0; i < 34; i++) vput(23 + i, 15, A_DLG, i < f ? 0xDB : 0xB0);
}

static void pg_show(void)
{
    if (!pg_on) {
        if (!pg_force && pg_ticks() - pg_t0 < 5) return;
        box(18, 8, 44, 10, A_DLG, pg_title);
        pg_on = 1;
        pg_line(10, pg_verb);
        pg_paint_gauge();
    }
    pg_line(11, pg_name);
    pg_line(12, pg_dest[0] ? "to" : "");
    pg_line(13, pg_dest);
    vbflushq();
}

static void pg_text(const char *name, const char *dest)
{
    char *b = strrchr(name, '\\');
    strcpy(pg_name, b && b[1] ? b + 1 : name);
    strcpy(pg_dest, dest ? dest : "");
    pg_show();
}

static void pg_gauge(unsigned long done, unsigned long total)
{
    int f = total ? (int)(done * 34UL / total) : 34;
    if (f > 34) f = 34;
    if (f == pg_last) return;
    pg_last = f;
    if (!pg_on) { pg_show(); if (!pg_on) return; }
    pg_paint_gauge();
    vbflushq();
}

static int getiob_x(int Solo_far)
{
    unsigned seg;
    cbseg = 0;
    iob = NULL;
    if (!_dos_allocmem(3840, &seg)) { cbseg = seg; cbsz = 61440U; }
    if (Solo_far && cbseg) return 0;

    iobsz = 16384;
    while (iobsz >= 1024) {
        iob = (char *)malloc(iobsz);
        if (iob) return 0;
        iobsz >>= 1;
    }
    if (cbseg) { _dos_freemem(cbseg); cbseg = 0; }
    msgbox("Error", "Out of memory");
    return -1;
}

static int getiob(void) { return getiob_x(0); }

static void freeiob(void)
{
    if (cbseg) { _dos_freemem(cbseg); cbseg = 0; }
    free(iob);
    iob = NULL;
}

static int overwrite(void)
{
    char t[100];
    int k;
    if (ovall || !exists(dp)) return 1;
    fmt(t, "%.45s already exists", dp);
    k = askkey("Warning", t, "Y = yes   N = no   A = all   Esc = cancel", "YNA");
    drawall();
    pg_on = 0; pg_force = 1;
    if (k == 27) { abortf = 1; return -1; }
    if (k == 'N') return 0;
    if (k == 'A') ovall = 1;
    return 1;
}

static unsigned parsedate(const char *p);
static unsigned long parsenum(const char *p);
static int srcnewer(void);
static int filt_pass(const char *path);
typedef struct {
    int type, x, y, w, max, ret, fresh;
    int *val;
    char *buf;
    const char *label;
} FITEM;

typedef struct {
    char inc[41], exc[41], da[12], db[12], sa[12], sb[12];
    int at[6];
} CFILT;

static CFILT cfl = { "", "", "", "", "", "", { 1, 1, 1, 1, 1, 1 } };
static CFILT cflempty = { "", "", "", "", "", "", { 1, 1, 1, 1, 1, 1 } };
static unsigned cf_da, cf_db;
static unsigned long cf_sa, cf_sb;
static int cf_active;
static int cpsub = 1, cpnewer, cpfilt, cpspace;
static int opt_sub = 1, opt_newer, opt_filt;
static int formfocus;
static char cptext[64];

static int copyfile(void)
{
    char t[100];
    int fi, fo, k;
    unsigned n, w;
    unsigned dt, tm;
    unsigned long total, done = 0;

    if (!stricmp(sp, dp)) { msgbox("Error", "Source and destination are the same file"); return -1; }
    if (opt_newer && exists(dp) && !srcnewer()) return 0;
    k = overwrite();
    if (k < 0) return -1;
    if (k == 0) return 0;
    pg_text(sp, dp);
    fi = open(sp, O_RDONLY | O_BINARY);
    if (fi < 0) { fmt(t, "Cannot open %.40s", sp); msgbox("Error", t); return -1; }
    _dos_setfileattr(dp, _A_NORMAL);
    fo = open(dp, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE);
    if (fo < 0) { close(fi); fmt(t, "Cannot create %.40s", dp); msgbox("Error", t); return -1; }
    total = filelength(fi);
    pg_last = -1;
    pg_gauge(0, total);
    for (;;) {
        if (cbseg) {
            if (_dos_read(fi, MK_FP(cbseg, 0), cbsz, &n)) n = 0;
        } else n = (unsigned)read(fi, iob, iobsz);
        if (n == 0) break;
        if (cbseg) {
            if (_dos_write(fo, MK_FP(cbseg, 0), n, &w)) w = 0;
        } else w = (unsigned)write(fo, iob, n);
        if (w != n) {
            close(fi); close(fo); remove(dp);
            msgbox("Error", "Write error (disk full?)");
            return -1;
        }
        done += n;
        pg_gauge(done, total);
        if (escpressed()) {
            close(fi); close(fo); remove(dp);
            abortf = 1;
            return -1;
        }
    }
    _dos_getftime(fi, &dt, &tm);
    _dos_setftime(fo, dt, tm);
    close(fi);
    close(fo);
    return 0;
}

static int copyitem(unsigned attr)
{
    struct find_t ft;
    unsigned rc;
    int ls, ld, r = 0;

    if (!(attr & _A_SUBDIR)) {
        if (opt_filt && !filt_pass(sp)) return 0;
        return copyfile();
    }
    if (opt_filt && !cfl.at[2]) return 0;

    ls = strlen(sp);
    ld = strlen(dp);
    if (!strnicmp(dp, sp, ls) && (dp[ls] == '\\' || dp[ls] == 0)) {
        msgbox("Error", "Cannot copy a directory into itself");
        return -1;
    }
    if (ls + 14 >= PMAX || ld + 14 >= PMAX) { msgbox("Error", "Path too long"); return -1; }
    mkdir(dp);
    if (!isdir(dp)) { msgbox("Error", "Cannot create directory"); return -1; }
    strcpy(sp + ls, "\\*.*");
    dp[ld] = '\\';
    rc = _dos_findfirst(sp, ATTR_ALL, &ft);
    while (!rc && !abortf) {
        if (ft.name[0] != '.' && (opt_sub || !(ft.attrib & _A_SUBDIR))) {
            strcpy(sp + ls + 1, ft.name);
            strcpy(dp + ld + 1, ft.name);
            r = copyitem(ft.attrib);
            if (r) break;
        }
        rc = _dos_findnext(&ft);
    }
    sp[ls] = 0;
    dp[ld] = 0;
    if (r) return r;
    return abortf ? -1 : 0;
}

static int delitem(unsigned attr)
{
    struct find_t ft;
    unsigned rc;
    int ls, r = 0;

    if (escpressed()) abortf = 1;
    if (abortf) return -1;
    if (attr & _A_SUBDIR) {
        ls = strlen(sp);
        if (ls + 14 >= PMAX) { msgbox("Error", "Path too long"); return -1; }
        strcpy(sp + ls, "\\*.*");
        rc = _dos_findfirst(sp, ATTR_ALL, &ft);
        while (!rc) {
            if (ft.name[0] != '.') {
                strcpy(sp + ls + 1, ft.name);
                r = delitem(ft.attrib);
                if (r) break;
            }
            rc = _dos_findnext(&ft);
        }
        sp[ls] = 0;
        if (r) return r;
        if (rmdir(sp)) { msgbox("Error", "Cannot delete directory"); return -1; }
        return 0;
    }
    if (pg_del) pg_text(sp, NULL);
    if (attr & (_A_RDONLY | _A_HIDDEN | _A_SYSTEM)) _dos_setfileattr(sp, _A_NORMAL);
    if (remove(sp)) { msgbox("Error", "Cannot delete file"); return -1; }
    return 0;
}

static int moveitem(unsigned attr)
{
    int k;
    if (!stricmp(sp, dp)) return 0;
    if (opt_newer && !(attr & _A_SUBDIR) && exists(dp) && !srcnewer()) return 0;
    if (toupper(sp[0]) == toupper(dp[0])) {
        if (!(attr & _A_SUBDIR) && exists(dp) && !isdir(dp)) {
            k = overwrite();
            if (k < 0) return -1;
            if (k == 0) return 0;
            _dos_setfileattr(dp, _A_NORMAL);
            remove(dp);
        }
        if (!rename(sp, dp)) return 0;
    }
    if (copyitem(attr)) return -1;
    return delitem(attr);
}

static int movefilt(unsigned attr)
{
    struct find_t ft;
    unsigned rc;
    int ls, ld, r = 0;

    if (!(attr & _A_SUBDIR)) {
        if (opt_filt && !filt_pass(sp)) return 0;
        return moveitem(attr);
    }
    if (opt_filt && !cfl.at[2]) return 0;
    ls = strlen(sp);
    ld = strlen(dp);
    if (!strnicmp(dp, sp, ls) && (dp[ls] == '\\' || dp[ls] == 0)) {
        msgbox("Error", "Cannot move a directory into itself");
        return -1;
    }
    if (ls + 14 >= PMAX || ld + 14 >= PMAX) { msgbox("Error", "Path too long"); return -1; }
    mkdir(dp);
    if (!isdir(dp)) { msgbox("Error", "Cannot create directory"); return -1; }
    strcpy(sp + ls, "\\*.*");
    dp[ld] = '\\';
    rc = _dos_findfirst(sp, ATTR_ALL, &ft);
    while (!rc && !abortf) {
        if (ft.name[0] != '.' && (opt_sub || !(ft.attrib & _A_SUBDIR))) {
            strcpy(sp + ls + 1, ft.name);
            strcpy(dp + ld + 1, ft.name);
            r = movefilt(ft.attrib);
            if (r) break;
        }
        rc = _dos_findnext(&ft);
    }
    sp[ls] = 0;
    dp[ld] = 0;
    if (r) return r;
    if (abortf) return -1;
    rmdir(sp);
    return 0;
}

static int countsel(PANEL *p)
{
    if (p->nsel) return p->nsel;
    if (p->n && strcmp(p->f[p->cur].name, "..")) return 1;
    return 0;
}

static int issel(PANEL *p, int i)
{
    return p->nsel ? p->f[i].sel : i == p->cur;
}

static unsigned long pickpart(void)
{
    static const char *nm[5] = { "Floppy 360K", "Floppy 720K", "Floppy 1.2M", "Floppy 1.44M", "Other size (KB)" };
    static const unsigned long sz[4] = { 362496UL, 730112UL, 1213952UL, 1457664UL };
    int f = 3, i;
    unsigned k;
    char b[80];
    cshape(0);
    for (;;) {
        box(23, 7, 34, 11, A_DLG, "Part size");
        for (i = 0; i < 5; i++) {
            fmt(b, " %-30s", nm[i]);
            vputsn(24, 9 + i, i == f ? A_SELD : A_DLG, b, 32);
        }
        k = getkey();
        if (k == K_ESC) return 0;
        if (k == K_UP) f = f ? f - 1 : 4;
        else if (k == K_DOWN) f = (f + 1) % 5;
        else if (k == K_ENTER) break;
    }
    if (f < 4) return sz[f];
    strcpy(b, "1440");
    if (!inputbox("Part size", "Size in KB:", b, 8)) return 0;
    return (unsigned long)atol(b) * 1024UL;
}

static int isfloppy(const char *p)
{
    return (toupper(p[0]) == 'A' || toupper(p[0]) == 'B') && p[1] == ':';
}

static void stemof(const char *name, char *stem)
{
    int j = 0;
    while (name[j] && name[j] != '.' && j < 8) { stem[j] = name[j]; j++; }
    stem[j] = 0;
}

static void dosplit(void)
{
    PANEL *p = &paneles[activo], *q = &paneles[1 - activo];
    FENT *e;
    unsigned long psz, left, tot;
    char src[100], dst[100], pn[100], stem[13], tmp[40];
    int fi, fo, part, np, n, ok;

    if (!p->n) return;
    e = &p->f[p->cur];
    if (e->attr & _A_SUBDIR) return;
    psz = pickpart();
    if (!psz) return;
    strcpy(dst, q->path);
    if (!inputbox("Split", "Destination directory:", dst, 70)) return;
    np = (int)((e->size + psz - 1) / psz);
    if (np < 1) np = 1;
    if (np > 999) { msgbox("Error", "Too many parts (max 999)"); return; }
    stemof(e->name, stem);
    mkpath(src, p->path, e->name);
    fi = open(src, O_RDONLY | O_BINARY);
    if (fi < 0) { msgbox("Error", "Cannot open file"); return; }
    if (getiob()) { close(fi); return; }
    abortf = 0;
    for (part = 1; part <= np && !abortf; part++) {
        if (isfloppy(dst) && part > 1) {
            fmt(tmp, "Insert disk for part %d", part);
            if (askkey("Split", tmp, "", "Y") != 'Y') break;
        }
        fmt(tmp, "%s.%03d", stem, part);
        mkpath(pn, dst, tmp);
        fo = open(pn, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE);
        if (fo < 0) { msgbox("Error", "Cannot create part"); break; }
        left = psz; ok = 1; tot = 0;
        while (left) {
            n = left > iobsz ? iobsz : (int)left;
            n = read(fi, iob, n);
            if (n <= 0) break;
            if (write(fo, iob, n) != n) { msgbox("Error", "Disk full"); ok = 0; break; }
            left -= n; tot += n;
            fmt(tmp, "Part %d of %d: %lu KB", part, np, tot >> 10);
            status("Split", tmp);
            if (escpressed()) { abortf = 1; ok = 0; break; }
        }
        close(fo);
        if (!ok) break;
    }
    close(fi);
    freeiob();
    recargar(0); recargar(1);
}

static void dojoin(void)
{
    PANEL *p = &paneles[activo], *q = &paneles[1 - activo];
    FENT *e;
    char dst[100], src[100], stem[13], tmp[40], *x;
    int first, part, fi, fo, n, ok = 1, any = 0;
    unsigned long tot = 0;

    if (!p->n) return;
    e = &p->f[p->cur];
    x = strrchr(e->name, '.');
    if ((e->attr & _A_SUBDIR) || !x || !isdigit((unsigned char)x[1])) {
        msgbox("Join", "Select the first part (for example FILE.001)");
        return;
    }
    first = atoi(x + 1);
    stemof(e->name, stem);
    fmt(tmp, "%s.dat", stem);
    mkpath(dst, q->path, tmp);
    if (!inputbox("Join", "Output file:", dst, 70)) return;
    if (getiob()) return;
    fo = open(dst, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE);
    if (fo < 0) { msgbox("Error", "Cannot create file"); freeiob(); return; }
    abortf = 0;
    for (part = first; ok && !abortf; part++) {
        fmt(tmp, "%s.%03d", stem, part);
        mkpath(src, p->path, tmp);
        for (;;) {
            fi = open(src, O_RDONLY | O_BINARY);
            if (fi >= 0 || !isfloppy(p->path)) break;
            fmt(tmp, "Insert disk with part %d", part);
            if (askkey("Join", tmp, "", "Y") != 'Y') break;
        }
        if (fi < 0) break;
        any = 1;
        while ((n = read(fi, iob, iobsz)) > 0) {
            if (write(fo, iob, n) != n) { msgbox("Error", "Disk full"); ok = 0; break; }
            tot += n;
            fmt(tmp, "Part %d: %lu KB", part, tot >> 10);
            status("Join", tmp);
            if (escpressed()) { abortf = 1; break; }
        }
        close(fi);
    }
    close(fo);
    if (!any) msgbox("Error", "First part not found");
    freeiob();
    recargar(0); recargar(1);
}

static void setitem(FITEM *t, int type, int x, int y, int w, int ret, int *val, char *buf, const char *label)
{
    t->type = type; t->x = x; t->y = y; t->w = w; t->max = w; t->ret = ret;
    t->fresh = 0; t->val = val; t->buf = buf; t->label = label;
}

static int gat = A_DLG, gyl = A_YEL;

static void grp(int x, int y, int w, int h, const char *title)
{
    int i, l, A_DLG = gat;
    vput(x, y, A_DLG, 0xDA); hline(x + 1, y, w - 2, A_DLG, 0xC4); vput(x + w - 1, y, A_DLG, 0xBF);
    for (i = 1; i < h - 1; i++) { vput(x, y + i, A_DLG, 0xB3); vput(x + w - 1, y + i, A_DLG, 0xB3); }
    vput(x, y + h - 1, A_DLG, 0xC0); hline(x + 1, y + h - 1, w - 2, A_DLG, 0xC4); vput(x + w - 1, y + h - 1, A_DLG, 0xD9);
    l = strlen(title);
    vput(x + 2, y, A_DLG, ' ');
    vputsn(x + 3, y, gyl, title, l);
    vput(x + 3 + l, y, A_DLG, ' ');
}

/* Motor de formularios: recibe un arreglo de FITEM (campo de texto, casilla,
   boton, radio) y devuelve el 'ret' del boton que se apreto, o -1 con Esc.
   'fixed' dibuja lo que no cambia (grupos, etiquetas) antes de los controles. */
static int runform(int bx, int by, int bw, int bh, const char *title, FITEM *it, int n, void (*fixed)(int, int))
{
    int f = formfocus, i, j, off, cp[16], ln[16], def = 0, w;
    unsigned k, c;
    FITEM *t;
    char *b;
    for (i = 0; i < n; i++) {
        ln[i] = it[i].type == 0 ? strlen(it[i].buf) : 0;
        cp[i] = ln[i];
        if (it[i].type == 2 && !def) def = i;
    }
    for (;;) {
        box(bx, by, bw, bh, A_DLG, title);
        if (fixed) fixed(bx, by);
        for (i = 0; i < n; i++) {
            t = &it[i];
            if (t->type == 0) {
                w = t->w;
                off = cp[i] > w - 1 ? cp[i] - (w - 1) : 0;
                vput(t->x - 1, t->y, A_DLG, '[');
                vput(t->x + w, t->y, A_DLG, ']');
                for (j = 0; j < w; j++)
                    vput(t->x + j, t->y, ((t->fresh || cscheme == 1) && i == f) ? A_SELD : A_INP, off + j < ln[i] ? t->buf[off + j] : 0xFA);
            } else if (t->type == 1) {
                vputsn(t->x, t->y, i == f ? (cscheme == 1 && !mono ? A_SELD : A_BTNF) : A_DLG, *t->val ? "[x]" : "[ ]", 3);
                vputsn(t->x + 4, t->y, A_DLG, t->label, strlen(t->label));
            } else if (t->type == 3) {
                vputsn(t->x, t->y, i == f ? (cscheme == 1 && !mono ? A_SELD : A_BTNF) : A_DLG, *t->val == t->ret ? "(\x07)" : "( )", 3);
                vputsn(t->x + 4, t->y, A_DLG, t->label, strlen(t->label));
            } else buttonx(t->x, t->y, t->label, i == f, A_DLG);
        }
        t = &it[f];
        if (t->type == 0) {
            w = t->w;
            off = cp[f] > w - 1 ? cp[f] - (w - 1) : 0;
            cshape(1);
            scur(t->x + cp[f] - off, t->y);
        } else cshape(0);
        k = getkey();
        c = k & 0xFF;
        if (k == K_ESC) { cshape(1); formfocus = f; return -1; }
        if (k == K_TAB || k == K_DOWN) f = (f + 1) % n;
        else if (k == 0x0F00 || k == K_UP) f = (f + n - 1) % n;
        else if (k == K_ENTER) {
            cshape(1);
            formfocus = f;
            return it[t->type == 2 ? f : def].ret;
        }
        else if (t->type == 0) {
            b = t->buf;
            if (t->fresh && c >= 32 && c != '\\') { ln[f] = cp[f] = 0; b[0] = 0; }
            if (c >= 32 || k == K_LEFT || k == K_RIGHT || k == K_HOME || k == K_END || k == K_DEL || c == 8) t->fresh = 0;
            if (k == K_LEFT) { if (cp[f]) cp[f]--; }
            else if (k == K_RIGHT) { if (cp[f] < ln[f]) cp[f]++; }
            else if (k == K_HOME) cp[f] = 0;
            else if (k == K_END) cp[f] = ln[f];
            else if (k == K_DEL) {
                if (cp[f] < ln[f]) { memmove(b + cp[f], b + cp[f] + 1, ln[f] - cp[f]); ln[f]--; }
            }
            else if (c == 8) {
                if (cp[f]) { memmove(b + cp[f] - 1, b + cp[f], ln[f] - cp[f] + 1); cp[f]--; ln[f]--; }
            }
            else if (c >= 32 && ln[f] < t->max) {
                memmove(b + cp[f] + 1, b + cp[f], ln[f] - cp[f] + 1);
                b[cp[f]++] = (char)c;
                ln[f]++;
            }
        }
        else if (t->type == 3) {
            if (c == ' ') *t->val = t->ret;
            else if (k == K_LEFT) f = (f + n - 1) % n;
            else if (k == K_RIGHT) f = (f + 1) % n;
        }
        else if (t->type == 1) {
            if (c == ' ') *t->val ^= 1;
            else if (k == K_LEFT) f = (f + n - 1) % n;
            else if (k == K_RIGHT) f = (f + 1) % n;
        }
        else {
            if (k == K_LEFT) f = (f + n - 1) % n;
            else if (k == K_RIGHT) f = (f + 1) % n;
        }
    }
}

static void filt_fixed(int bx, int by)
{
    grp(bx + 2, by + 2, 66, 4, "File name");
    vputsn(bx + 4, by + 3, A_DLG, "Include", 7);
    vputsn(bx + 4, by + 4, A_DLG, "Exclude", 7);
    grp(bx + 2, by + 6, 32, 4, "File date");
    vputsn(bx + 4, by + 7, A_DLG, "After", 5);
    vputsn(bx + 4, by + 8, A_DLG, "Before", 6);
    grp(bx + 36, by + 6, 32, 4, "File size");
    vputsn(bx + 38, by + 7, A_DLG, "Above", 5);
    vputsn(bx + 38, by + 8, A_DLG, "Below", 5);
    grp(bx + 2, by + 10, 66, 4, "Attribute filters");
}

static void filtersdlg(void)
{
    static const char *an[6] = { "Hidden", "Read only", "Directory", "System", "Archive", "None" };
    static const int ax[6] = { 5, 23, 41, 5, 23, 41 };
    CFILT t;
    FITEM it[15];
    int r, i, bx = 5, by = 4;
    unsigned da, db;
    t = cfl;
    formfocus = 0;
    for (;;) {
        setitem(&it[0], 0, bx + 12, by + 3, 48, 0, NULL, t.inc, NULL); it[0].max = 40;
        setitem(&it[1], 0, bx + 12, by + 4, 48, 0, NULL, t.exc, NULL); it[1].max = 40;
        setitem(&it[2], 0, bx + 12, by + 7, 16, 0, NULL, t.da, NULL); it[2].max = 10;
        setitem(&it[3], 0, bx + 12, by + 8, 16, 0, NULL, t.db, NULL); it[3].max = 10;
        setitem(&it[4], 0, bx + 46, by + 7, 16, 0, NULL, t.sa, NULL); it[4].max = 10;
        setitem(&it[5], 0, bx + 46, by + 8, 16, 0, NULL, t.sb, NULL); it[5].max = 10;
        for (i = 0; i < 6; i++)
            setitem(&it[6 + i], 1, bx + ax[i], by + 11 + i / 3, 0, 0, &t.at[i], NULL, an[i]);
        setitem(&it[12], 2, bx + 17, by + 14, 0, 1, NULL, NULL, "  Ok  ");
        setitem(&it[13], 2, bx + 29, by + 14, 0, 3, NULL, NULL, "  Clear  ");
        setitem(&it[14], 2, bx + 43, by + 14, 0, 0, NULL, NULL, "  Cancel  ");
        r = runform(bx, by, 70, 17, "Operations Filters", it, 15, filt_fixed);
        if (r == 1) {
            da = t.da[0] ? parsedate(t.da) : 0;
            db = t.db[0] ? parsedate(t.db) : 0;
            if ((t.da[0] && !da) || (t.db[0] && !db)) { msgbox("Error", "Date must be dd/mm/yy"); continue; }
            cfl = t;
            cf_da = da; cf_db = db;
            cf_sa = parsenum(t.sa); cf_sb = parsenum(t.sb);
            cf_active = t.inc[0] || t.exc[0] || da || db || cf_sa || cf_sb;
            for (i = 0; i < 6; i++) if (!t.at[i]) cf_active = 1;
            cpfilt = 1;
            return;
        }
        if (r == 3) { t = cflempty; continue; }
        return;
    }
}

/* Filtros de la ventana Filters: un archivo pasa si cumple todos los que estan
   activos (mascaras, fechas, tamano). Para los atributos alcanza con que se
   cumpla uno de los marcados; None sirve para archivos sin H, R, S ni A. */
static int filt_pass(const char *path)
{
    struct find_t ft;
    unsigned a;
    if (!cf_active) return 1;
    if (_dos_findfirst(path, ATTR_ALL, &ft)) return 1;
    if (cfl.inc[0] && !maskmatch(cfl.inc, ft.name)) return 0;
    if (cfl.exc[0] && maskmatch(cfl.exc, ft.name)) return 0;
    if (cf_da && ft.wr_date < cf_da) return 0;
    if (cf_db && ft.wr_date > cf_db) return 0;
    if (cf_sa && ft.size <= cf_sa) return 0;
    if (cf_sb && ft.size >= cf_sb) return 0;
    a = ft.attrib;
    if ((a & _A_HIDDEN) && cfl.at[0]) return 1;
    if ((a & _A_RDONLY) && cfl.at[1]) return 1;
    if ((a & _A_SYSTEM) && cfl.at[3]) return 1;
    if ((a & _A_ARCH) && cfl.at[4]) return 1;
    if (!(a & (_A_HIDDEN | _A_RDONLY | _A_SYSTEM | _A_ARCH)) && cfl.at[5]) return 1;
    return 0;
}

static int srcnewer(void)
{
    struct find_t a, b;
    unsigned long ta, tb;
    if (_dos_findfirst(sp, ATTR_ALL, &a) || _dos_findfirst(dp, ATTR_ALL, &b)) return 1;
    ta = ((unsigned long)a.wr_date << 16) | a.wr_time;
    tb = ((unsigned long)b.wr_date << 16) | b.wr_time;
    return ta > tb;
}

static unsigned long sumbytes, sumclus;

static void sumitem(unsigned attr, unsigned long size)
{
    struct find_t ft;
    unsigned rc;
    int ls;
    if (!(attr & _A_SUBDIR)) {
        if (opt_filt && !filt_pass(sp)) return;
        sumbytes += ((size + sumclus - 1) / sumclus) * sumclus;
        return;
    }
    if (opt_filt && !cfl.at[2]) return;
    sumbytes += sumclus;
    ls = strlen(sp);
    if (ls + 14 >= PMAX) return;
    strcpy(sp + ls, "\\*.*");
    rc = _dos_findfirst(sp, ATTR_ALL, &ft);
    while (!rc) {
        if (ft.name[0] != '.' && (opt_sub || !(ft.attrib & _A_SUBDIR))) {
            strcpy(sp + ls + 1, ft.name);
            sumitem(ft.attrib, ft.size);
        }
        rc = _dos_findnext(&ft);
    }
    sp[ls] = 0;
}

static void copy_fixed(int bx, int by)
{
    vputsn(bx + 2, by + 1, A_DLG, cptext, 62);
    vput(bx, by + 3, A_DLG, 0xC7); hline(bx + 1, by + 3, 68, A_DLG, 0xC4); vput(bx + 69, by + 3, A_DLG, 0xB6);
    vput(bx, by + 6, A_DLG, 0xC7); hline(bx + 1, by + 6, 68, A_DLG, 0xC4); vput(bx + 69, by + 6, A_DLG, 0xB6);
}

static void hacer_copia(int mv)
{
    PANEL *p = &paneles[activo];
    char in[80], dst[90], t[60];
    int i, cnt, dd, r, bx = 5, by = 7, first = 1;
    struct diskfree_t df;
    unsigned long freeb;
    FITEM it[8];
    FENT *e;

    cnt = countsel(p);
    if (!cnt) return;
    strcpy(in, paneles[activo ^ 1].path);
    {
        if (cnt == 1 && !p->nsel) fmt(cptext, "%s \"%.36s\" to", mv ? "Rename or move" : "Copy", p->f[p->cur].name);
        else fmt(cptext, "%s %d items to", mv ? "Rename or move" : "Copy", cnt);
        formfocus = 0;
        for (;;) {
            setitem(&it[0], 0, bx + 3, by + 2, 63, 0, NULL, in, NULL); it[0].max = 78;
            it[0].fresh = first;
            first = 0;
            setitem(&it[1], 1, bx + 4, by + 4, 0, 0, &cpsub, NULL, "Include subdirectories");
            setitem(&it[2], 1, bx + 36, by + 4, 0, 0, &cpnewer, NULL, "Copy newer files only");
            setitem(&it[3], 1, bx + 4, by + 5, 0, 0, &cpfilt, NULL, "Use Filters");
            setitem(&it[4], 1, bx + 36, by + 5, 0, 0, &cpspace, NULL, "Check target space");
            setitem(&it[5], 2, bx + (mv ? 8 : 12), by + 7, 0, 1, NULL, NULL, mv ? "  Rename/Move  " : "   Copy   ");
            setitem(&it[6], 2, bx + 29, by + 7, 0, 2, NULL, NULL, "  Filters  ");
            setitem(&it[7], 2, bx + 45, by + 7, 0, 0, NULL, NULL, "  Cancel  ");
            r = runform(bx, by, 70, 10, mv ? "Rename/Move" : "Copy", it, 8, copy_fixed);
            if (r == 2) { filtersdlg(); drawall(); formfocus = 6; continue; }
            break;
        }
        if (r != 1 || !in[0]) return;
        opt_sub = cpsub; opt_newer = cpnewer; opt_filt = cpfilt && cf_active;
    }
    absp(dst, p->path, in);
    dd = isdir(dst);
    if (!dd && cnt > 1) { msgbox("Error", "Destination must be a directory"); return; }
    if (cpspace && (!mv || toupper(dst[0]) != toupper(p->path[0])) && !_dos_getdiskfree(toupper(dst[0]) - 'A' + 1, &df)) {
        sumclus = (unsigned long)df.sectors_per_cluster * df.bytes_per_sector;
        freeb = (unsigned long)df.avail_clusters * sumclus;
        sumbytes = 0;
        for (i = 0; i < p->n; i++) {
            if (!issel(p, i)) continue;
            e = &p->f[i];
            mkpath(sp, p->path, e->name);
            sumitem(e->attr, e->size);
        }
        if (sumbytes > freeb) {
            fmt(t, "Need %lu KB, free %lu KB", sumbytes >> 10, freeb >> 10);
            msgbox("Not enough space on target", t);
            return;
        }
    }
    drawall();
    if (getiob_x(1)) return;
    ovall = opt_newer; abortf = 0;
    pg_force = 0;
    pg_begin(mv ? "Move" : "Copy", mv ? "Moving the file or directory" : "Copying the file or directory", 0);
    for (i = 0; i < p->n && !abortf; i++) {
        if (!issel(p, i)) continue;
        e = &p->f[i];
        mkpath(sp, p->path, e->name);
        if (dd) mkpath(dp, dst, e->name); else strcpy(dp, dst);
        r = mv ? ((opt_filt || !opt_sub) ? movefilt(e->attr) : moveitem(e->attr)) : copyitem(e->attr);
        if (r) break;
    }
    freeiob();
    recargar(0);
    recargar(1);
    drawall();
}

static void hacer_borrado(void)
{
    PANEL *p = &paneles[activo];
    char t[60];
    int i, cnt;
    unsigned long done;

    cnt = countsel(p);
    if (!cnt) return;
    if (cnt == 1 && !p->nsel) fmt(t, "Delete %s ?", p->f[p->cur].name);
    else fmt(t, "Delete %d items ?", cnt);
    if (!confirm("Delete", t)) return;
    drawall();
    abortf = 0;
    pg_force = 0;
    pg_begin("Delete", "Deleting the file or directory", 1);
    done = 0;
    for (i = 0; i < p->n && !abortf; i++) {
        if (!issel(p, i)) continue;
        mkpath(sp, p->path, p->f[i].name);
        pg_gauge(done, cnt);
        if (delitem(p->f[i].attr)) break;
        done++;
    }
    recargar(0);
    recargar(1);
    drawall();
}

static int shortname_valid(const char *s)
{
    int n = 0, e = 0, dot = 0;
    for (; *s; s++) {
        if (*s == '.') {
            if (dot || n == 0) return 0;
            dot = 1;
            continue;
        }
        if (strchr("\\/:*?\"<>| +,;=[]", *s) || (unsigned char)*s < 33) return 0;
        if (dot) e++; else n++;
    }
    return n <= 8 && e <= 3;
}

static int shortname_set(const char *path, const char *in)
{
    union REGS r;
    struct SREGS sr;
    char nw[16], pa[90];
    int i;
    for (i = 0; in[i]; i++) nw[i] = toupper((unsigned char)in[i]);
    nw[i] = 0;
    strcpy(pa, path);
    segread(&sr);
    r.x.ax = 0x71FE;
    r.x.cx = 0;
    r.x.dx = FP_OFF(pa);
    sr.ds = FP_SEG(pa);
    r.x.di = FP_OFF(nw);
    sr.es = FP_SEG(nw);
    int86x(0x21, &r, &r, &sr);
    return r.x.cflag;
}

static void dorename(void)
{
    PANEL *p = &paneles[activo];
    FENT *e = p->n ? &p->f[p->cur] : NULL;
    char in[80], sh[16], s1[90], d[90], nm[13];
    if (!e || !strcmp(e->name, "..")) return;
    strcpy(in, e->lfn[0] ? e->lfn : e->name);
    strcpy(sh, e->name);
    if (lfn_ok) {
        if (!inputbox2("Rename", "Long or 8.3 name:", in, 78, "Short name only (8.3):", sh, 12)) return;
    } else {
        ibhome = 1;
        if (!inputbox("Rename", "New name:", in, 78)) return;
    }
    mkpath(s1, p->path, e->name);
    strcpy(nm, e->name);
    strcpy(d, s1);
    if (in[0] && strcmp(in, e->lfn[0] ? e->lfn : e->name)) {
        absp(d, p->path, in);
        if (exists(d)) { msgbox("Error", "That name already exists"); return; }
        if (rename(s1, d)) { msgbox("Error", "Cannot rename"); return; }
        stripdir(d, nm);
    }
    if (lfn_ok && sh[0] && strcmp(sh, e->name)) {
        if (!shortname_valid(sh)) msgbox("Error", "Not a valid 8.3 name");
        else if (shortname_set(d, sh)) msgbox("Error", "Cannot change the short name");
        else { strcpy(nm, sh); strlwr(nm); }
    }
    recargar(0);
    recargar(1);
    findcur(p, nm);
}

static void domkfile(void)
{
    PANEL *p = &paneles[activo];
    char in[80], d[90], nm[13];
    int fd;
    in[0] = 0;
    if (!inputbox("Create file", "Name:", in, 78) || !in[0]) return;
    absp(d, p->path, in);
    if (exists(d)) { msgbox("Error", "A file with that name already exists"); return; }
    fd = open(d, O_WRONLY | O_CREAT | O_EXCL | O_BINARY, S_IREAD | S_IWRITE);
    if (fd < 0) { msgbox("Error", "Cannot create file"); return; }
    close(fd);
    recargar(0);
    recargar(1);
    stripdir(d, nm);
    findcur(p, nm);
}

static void domkdir(void)
{
    PANEL *p = &paneles[activo];
    char in[80], d[90], nm[13];
    in[0] = 0;
    if (!inputbox("Create directory", "Name:", in, 78) || !in[0]) return;
    absp(d, p->path, in);
    if (mkdir(d)) { msgbox("Error", "Cannot create directory"); return; }
    recargar(0);
    recargar(1);
    stripdir(d, nm);
    findcur(p, nm);
}

#define DDMAXI 256

typedef struct {
    int n;
    char name[13];
    unsigned mb;
} DDITEM;

typedef struct {
    char let;
    int n;
    char join[68];
} DDLET;

static DDITEM __far *ddit;
static int ddn, ddhave = -1, ddnl;
static DDLET ddl[8];
static char ddmode;
static unsigned long ddfree, ddbig;
static char ddout[60];

static int ddisk_here(void)
{
    unsigned char __far *h;
    int guard = 0;
    if (ddhave >= 0) return ddhave;
    ddhave = 0;
    h = getlol() + 0x22;
    while (FP_OFF(h) != 0xFFFF && guard++ < 200) {
        if (!_fmemcmp(h + 13, "DDSK", 4)) { ddhave = 1; break; }
        h = *(unsigned char __far * __far *)h;
    }
    return ddhave;
}

static int bootdrv(void)
{
    union REGS r;
    r.x.ax = 0x3305;
    intdos(&r, &r);
    return r.h.dl >= 1 && r.h.dl <= 26 ? 'A' + r.h.dl - 1 : 'C';
}

static void ddline(char *l)
{
    char *f[6];
    int n = 0;
    DDITEM it;
    f[n++] = l;
    while (*l && n < 6) {
        if (*l == '|') { *l = 0; f[n++] = l + 1; }
        l++;
    }
    if ((f[0][0] == 'C' || f[0][0] == 'P') && n >= 3) {
        ddmode = f[0][0];
        ddfree = strtoul(f[1], NULL, 10);
        ddbig = strtoul(f[2], NULL, 10);
    } else if (f[0][0] == 'I' && n >= 4 && ddn < DDMAXI) {
        it.n = atoi(f[1]);
        strncpy(it.name, f[2], 12);
        it.name[12] = 0;
        it.mb = (unsigned)atoi(f[3]);
        _fmemcpy(&ddit[ddn++], &it, sizeof it);
    } else if (f[0][0] == 'L' && n >= 3 && ddnl < 8) {
        ddl[ddnl].let = f[1][0];
        ddl[ddnl].n = atoi(f[2]);
        strncpy(ddl[ddnl].join, n >= 4 ? f[3] : "", 67);
        ddl[ddnl].join[67] = 0;
        ddnl++;
    }
}

static int ddrun(const char *args, int parse)
{
    char tmp[90], a[110], *av[8], *t, b[128], line[100];
    const char *tp;
    int fd, sv, rc, n = 0, k, ln = 0, i;
    tp = getenv("TEMP");
    if (tp && strlen(tp) < 70) {
        strcpy(tmp, tp);
        if (tmp[strlen(tmp) - 1] != '\\') strcat(tmp, "\\");
    } else fmt(tmp, "%c:\\", bootdrv());
    strcat(tmp, "NCDD.TMP");
    strncpy(a, args, 109);
    a[109] = 0;
    av[n++] = "DMOUNT.EXE";
    for (t = strtok(a, " "); t && n < 7; t = strtok(NULL, " ")) av[n++] = t;
    av[n] = NULL;
    ddout[0] = 0;
    fd = open(tmp, O_RDWR | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE);
    if (fd < 0) { strcpy(ddout, "Cannot create NCDD.TMP"); return -1; }
    setdrv(bootdrv());
    chdir("\\");
    sv = dup(1);
    dup2(fd, 1);
    rc = spawnvp(P_WAIT, "DMOUNT.EXE", (const char * const *)av);
    dup2(sv, 1);
    close(sv);
    if (rc == -1) {
        close(fd);
        remove(tmp);
        strcpy(ddout, "DMOUNT.EXE not found");
        return -1;
    }
    if (parse) {
        if (!ddit) ddit = (DDITEM __far *)_fmalloc(DDMAXI * sizeof(DDITEM));
        ddn = 0;
        ddnl = 0;
        ddmode = 0;
        if (!ddit) parse = 0;
    }
    lseek(fd, 0L, SEEK_SET);
    while ((k = read(fd, b, sizeof b)) > 0) {
        for (i = 0; i < k; i++) {
            if (b[i] == '\r') continue;
            if (b[i] == '\n') {
                line[ln] = 0;
                if (parse) ddline(line);
                else if (!ddout[0]) { strncpy(ddout, line, 59); ddout[59] = 0; }
                ln = 0;
            } else if (ln < 99) line[ln++] = b[i];
        }
    }
    close(fd);
    remove(tmp);
    if (parse && rc == 0 && ddmode) ddvalid = 1;
    if (rc && !ddout[0]) strcpy(ddout, "DMOUNT error");
    return rc;
}

static int ddload(void)
{
    ddvalid = 0;
    if (ddrun("/B", 1) != 0) { msgbox("DDISK", ddout); return -1; }
    return 0;
}

static DDLET *ddletof(int c)
{
    int i;
    for (i = 0; i < ddnl; i++)
        if (ddl[i].let == toupper(c)) return &ddl[i];
    return NULL;
}

static DDLET *ddmounted(int n)
{
    int i;
    for (i = 0; i < ddnl; i++)
        if (ddl[i].n == n) return &ddl[i];
    return NULL;
}

static int ddfreelet(void)
{
    int i;
    for (i = 0; i < ddnl; i++)
        if (!ddl[i].n && !ddl[i].join[0] && toupper(paneles[0].path[0]) != ddl[i].let &&
            toupper(paneles[1].path[0]) != ddl[i].let) return ddl[i].let;
    return 0;
}

static void ddfixpanels(void)
{
    int i;
    char b[4];
    for (i = 0; i < 2; i++) {
        recargar(i);
        if (!paneles[i].n && strlen(paneles[i].path) <= 3) {
            fmt(b, "%c:\\", bootdrv());
            chpanel(&paneles[i], b, NULL);
        }
    }
}

static void ddleave(int c)
{
    int i;
    char b[4];
    fmt(b, "%c:\\", bootdrv());
    for (i = 0; i < 2; i++)
        if (toupper(paneles[i].path[0]) == toupper(c)) chpanel(&paneles[i], b, NULL);
}

static int ddumount(DDLET *l)
{
    char a[90];
    if (l->join[0]) fmt(a, "%s /U", l->join);
    else {
        ddleave(l->let);
        fmt(a, "%c: /U", l->let);
    }
    if (ddrun(a, 0)) { msgbox("DDISK", ddout); return -1; }
    if (toupper(imgdrv) == l->let) imgdrv = 0;
    return 0;
}

static void ddopenimg(PANEL *p, const char *name)
{
    char a[110], fn[100];
    int c;
    if (ddload()) return;
    c = ddfreelet();
    if (!c) { msgbox("DDISK", "No free DDISK drive"); return; }
    mkpath(fn, p->path, name);
    fmt(a, "%c: %s", c, fn);
    if (ddrun(a, 0)) { msgbox("DDISK", ddout); return; }
    ddvalid = 0;
    imgdrv = (char)c;
    fmt(a, "%c:", c);
    cdpanel(activo, a);
}

static void ddautoclose(void)
{
    char a[8];
    if (!imgdrv) return;
    if (toupper(paneles[0].path[0]) == imgdrv || toupper(paneles[1].path[0]) == imgdrv) return;
    fmt(a, "%c: /U", imgdrv);
    imgdrv = 0;
    ddrun(a, 0);
    ddvalid = 0;
}

static int ddopen(DDITEM *it, int target)
{
    DDLET *l = ddmounted(it->n);
    char a[90];
    int c;
    if (l) {
        if (l->join[0]) return chpanel(&paneles[activo], l->join, NULL);
        fmt(a, "%c:", l->let);
        cdpanel(activo, a);
        return 0;
    }
    c = target ? target : ddfreelet();
    if (!c) { msgbox("DDISK", "No free DDISK drive"); return -1; }
    fmt(a, "%c: %d", c, it->n);
    if (ddrun(a, 0)) { msgbox("DDISK", ddout); return -1; }
    ddvalid = 0;
    fmt(a, "%c:", c);
    cdpanel(activo, a);
    return 0;
}

static int ddjoin(DDITEM *it)
{
    PANEL *p = &paneles[activo];
    char path[70], a[90];
    if (ddmounted(it->n)) { msgbox("DDISK", "Already mounted"); return -1; }
    if (ddletof(p->path[0])) fmt(path, "%c:\\%s", bootdrv(), it->name);
    else mkpath(path, p->path, it->name);
    path[66] = 0;
    strupr(path);
    if (!inputbox("Join", "Directory:", path, 66) || !path[0]) return -1;
    strupr(path);
    fmt(a, "%s %d", path, it->n);
    if (ddrun(a, 0)) { msgbox("DDISK", ddout); return -1; }
    ddvalid = 0;
    return chpanel(p, path, NULL);
}

static void ddrow(int y, DDITEM *it, int sel)
{
    DDLET *l = ddmounted(it->n);
    char b[70], w[40];
    w[0] = 0;
    if (l) {
        if (l->join[0]) fmt(w, "%.38s", l->join);
        else fmt(w, "%c:", l->let);
    }
    fmt(b, " %3d  %-12s %5u MB  %-38s", it->n, it->name, it->mb, w);
    vputsn(9, y, sel ? A_SELD : A_DLG, b, 62);
}

static void ddmenu(int target)
{
    int cur = 0, top = 0, i, rows = 13, done = 0, ct, k2;
    unsigned k;
    char t[70], a[90], nm[16], sz[8];
    DDITEM it;
    if (ddload()) return;
    cshape(0);
    for (;;) {
        ct = ddmode == 'C';
        if (cur >= ddn) cur = ddn - 1;
        if (cur < 0) cur = 0;
        if (cur < top) top = cur;
        if (cur >= top + rows) top = cur - rows + 1;
        drawall();
        cshape(0);
        if (target) fmt(t, "DDISK - mount on %c:", target);
        else strcpy(t, "DDISK");
        box(8, 3, 64, 18, A_DLG, t);
        if (ct) fmt(t, " Container, free %lu MB, largest %lu MB", ddfree, ddbig);
        else strcpy(t, " Partitions");
        vputsn(9, 4, A_DLG, t, 62);
        for (i = 0; i < rows; i++) {
            if (top + i < ddn) {
                _fmemcpy(&it, &ddit[top + i], sizeof it);
                ddrow(5 + i, &it, top + i == cur);
            } else vputsn(9, 5 + i, A_DLG, "", 62);
        }
        if (!ddn) vputsn(11, 5, A_DLG, ct ? "No images. C = new image" : "No partitions", 58);
        vputsn(9, 19, A_DLG, ct ? " Enter Open  J Join  U Unmount  C New  K Delete  N Rename" :
                                 " Enter Open  J Join  U Unmount", 62);
        k = getkey();
        k2 = toupper(k & 0xFF);
        if (k == K_ESC) break;
        if (k == K_UP) cur--;
        else if (k == K_DOWN) cur++;
        else if (k == K_PGUP) cur -= rows - 1;
        else if (k == K_PGDN) cur += rows - 1;
        else if (k == K_HOME) cur = 0;
        else if (k == K_END) cur = ddn - 1;
        else if (ct && k2 == 'C') {
            nm[0] = 0;
            strcpy(sz, "500");
            if (inputbox2("New image", "Name (8.3)", nm, 12, "Size MB (4-2047)", sz, 4) && nm[0]) {
                fmt(a, "/C:%s %s", sz, nm);
                box(10, 10, 60, 3, A_DLG, "DDISK");
                vputsn(12, 11, A_DLG, "Creating image...", 56);
                vbflushq();
                if (ddrun(a, 0)) msgbox("DDISK", ddout);
                if (ddload()) break;
            }
        } else if (ddn && k == K_ENTER) {
            _fmemcpy(&it, &ddit[cur], sizeof it);
            if (!ddopen(&it, target)) { done = 1; break; }
            if (ddload()) break;
        } else if (ddn && !target && k2 == 'J') {
            _fmemcpy(&it, &ddit[cur], sizeof it);
            if (!ddjoin(&it)) { done = 1; break; }
            if (ddload()) break;
        } else if (ddn && !target && k2 == 'U') {
            DDLET *l;
            _fmemcpy(&it, &ddit[cur], sizeof it);
            l = ddmounted(it.n);
            if (l) {
                ddumount(l);
                if (ddload()) break;
                ddfixpanels();
            }
        } else if (ddn && ct && !target && k2 == 'K') {
            _fmemcpy(&it, &ddit[cur], sizeof it);
            fmt(t, "Delete image %s?", it.name);
            if (confirm("DDISK", t)) {
                fmt(a, "/K %d", it.n);
                if (ddrun(a, 0)) msgbox("DDISK", ddout);
                if (ddload()) break;
            }
        } else if (ddn && ct && !target && k2 == 'N') {
            _fmemcpy(&it, &ddit[cur], sizeof it);
            strcpy(nm, it.name);
            if (inputbox("Rename", "New name (8.3):", nm, 12) && nm[0]) {
                fmt(a, "/N %d %s", it.n, nm);
                if (ddrun(a, 0)) msgbox("DDISK", ddout);
                if (ddload()) break;
            }
        }
    }
    cshape(1);
    if (!done) ddfixpanels();
}

static int listdrives(char *dr)
{
    union REGS r;
    unsigned orig, n, cur, d;
    int k = 0, nfl;
    int86(0x11, &r, &r);
    nfl = (r.x.ax & 1) ? ((r.x.ax >> 6) & 3) + 1 : 0;
    _dos_getdrive(&orig);
    for (d = 1; d <= 26; d++) {
        if (d <= 2) { if ((int)d <= nfl) dr[k++] = (char)('A' + d - 1); continue; }
        _dos_setdrive(d, &n);
        _dos_getdrive(&cur);
        if (cur == d) dr[k++] = (char)('A' + d - 1);
    }
    _dos_setdrive(orig, &n);
    dr[k] = 0;
    return k;
}

static void ddinfo(int c, char *o)
{
    DDLET *l = ddletof(c);
    int i;
    DDITEM it;
    o[0] = 0;
    if (!l) return;
    if (!l->n) { strcpy(o, "DDISK, empty"); return; }
    if (l->n < 0) { strcpy(o, "DDISK, image file"); return; }
    for (i = 0; i < ddn; i++) {
        _fmemcpy(&it, &ddit[i], sizeof it);
        if (it.n == l->n) { fmt(o, "%s  %u MB", it.name, it.mb); return; }
    }
}

static void dodrive(int i)
{
    char dr[28], a[3], t[4], inf[40];
    int n, sel = 0, w, x, x0, j, c, dd, h;
    unsigned k;
    DDLET *l;

    n = listdrives(dr);
    if (!n) return;
    dd = ddisk_here();
    if (dd && !ddvalid && ddrun("/B", 1)) dd = 0;
    for (j = 0; j < n; j++) if (dr[j] == toupper(paneles[i].path[0])) sel = j;
    w = n * 3 + 4;
    if (w < (dd ? 30 : 20)) w = dd ? 30 : 20;
    if (w > 80) w = 80;
    h = dd ? 4 : 3;
    x = paneles[i].x + (40 - w) / 2;
    if (x < 0) x = 0;
    if (x + w > 80) x = 80 - w;
    x0 = x + (w - n * 3) / 2;
    cshape(0);
    for (;;) {
        box(x, 9, w, h, A_DLG, "Drive");
        for (j = 0; j < n; j++) {
            fmt(t, " %c ", dr[j]);
            vputsn(x0 + j * 3, 10, j == sel ? A_SELD : A_DLG, t, 3);
        }
        if (dd) {
            ddinfo(dr[sel], inf);
            j = strlen(inf);
            if (j > w - 2) j = w - 2;
            vputsn(x + 1, 11, A_DLG, "", w - 2);
            vputsn(x + (w - j) / 2, 11, A_DLG, inf, j);
        }
        k = getkey();
        if (k == K_ESC) { cshape(1); return; }
        if (k == K_ENTER) break;
        if (k == K_LEFT) sel = sel ? sel - 1 : n - 1;
        else if (k == K_RIGHT) sel = sel < n - 1 ? sel + 1 : 0;
        else {
            c = toupper(k & 0xFF);
            for (j = 0; j < n; j++) if (dr[j] == c) break;
            if (j < n) { sel = j; break; }
        }
    }
    cshape(1);
    j = dr[sel];

    if (dd && (l = ddletof(j)) != NULL && !l->n) {
        int sv = activo;
        activo = i;
        ddmenu(j);
        activo = sv;
        return;
    }
    if (toupper(paneles[1 - i].path[0]) == j) {
        chpanel(&paneles[i], paneles[1 - i].path, NULL);
        return;
    }
    a[0] = dr[sel]; a[1] = ':'; a[2] = 0;
    cdpanel(i, a);
}

typedef long cnum_t;
#define CL(v) ((v) / 10)
#define CI(n) ((cnum_t)(n) * 10)

static const char *cp;
static int cerr;

static cnum_t cexpr(void);

static void cskip(void)
{
    while (*cp == ' ') cp++;
}

static int cdig(int c, int base)
{
    int v;
    c = toupper(c);
    if (c >= '0' && c <= '9') v = c - '0';
    else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
    else return -1;
    return v < base ? v : -1;
}

static cnum_t cnum(void)
{
    const char *s = cp, *e;
    unsigned long v = 0;
    int base = 10, d;

    if (*s == '$') { base = 16; s++; }
    else if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }
    else {
        e = s;
        while (cdig(*e, 16) >= 0) e++;
        if (*e == 'h' || *e == 'H') base = 16;
        else if (s[0] == '0' && (s[1] == 'b' || s[1] == 'B') && cdig(s[2], 2) >= 0) { base = 2; s += 2; }
    }
    if (base == 10) {
        int any = 0, dec = 0;
        while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; any = 1; }
        if (*s == '.') {
            s++;
            if (*s >= '0' && *s <= '9') dec = *s - '0';
            while (*s >= '0' && *s <= '9') { s++; any = 1; }
        }
        if (!any) { cerr = 1; return 0; }
        cp = s;
        return (cnum_t)(v * 10 + dec);
    }
    if (cdig(*s, base) < 0) { cerr = 1; return 0; }
    while ((d = cdig(*s, base)) >= 0) { v = v * base + d; s++; }
    if (base == 16 && (*s == 'h' || *s == 'H')) s++;
    cp = s;
    return CI((long)v);
}

static cnum_t cprim(void)
{
    cnum_t v;
    cskip();
    if (*cp == '(') {
        cp++;
        v = cexpr();
        cskip();
        if (*cp == ')') cp++; else cerr = 1;
        return v;
    }
    if (*cp == '-') { cp++; return -cprim(); }
    if (*cp == '+') { cp++; return cprim(); }
    if (*cp == '~') { cp++; return CI(~CL(cprim())); }
    return cnum();
}

static cnum_t cmul(void)
{
    cnum_t v = cprim(), r, q;
    int op;
    for (;;) {
        cskip();
        op = *cp;
        if (op != '*' && op != '/' && op != '%') return v;
        cp++;
        r = cprim();
        if (op == '*') v = (v / 10) * r + ((v % 10) * r) / 10;
        else if (r == 0) { cerr = 2; return 0; }
        else if (op == '/') { q = v / r; v = q * 10 + ((v % r) * 10) / r; }
        else v %= r;
    }
}

static cnum_t cadd(void)
{
    cnum_t v = cmul();
    int op;
    for (;;) {
        cskip();
        op = *cp;
        if (op != '+' && op != '-') return v;
        cp++;
        if (op == '+') v += cmul(); else v -= cmul();
    }
}

static cnum_t cshift(void)
{
    cnum_t v = cadd();
    unsigned long u;
    int op, n;
    for (;;) {
        cskip();
        if ((cp[0] != '<' && cp[0] != '>') || cp[1] != cp[0]) return v;
        op = *cp;
        cp += 2;
        n = (int)(CL(cadd()) & 31);
        u = (unsigned long)CL(v);
        v = CI((long)(op == '<' ? (u << n) : (u >> n)));
    }
}

static cnum_t cand(void)
{
    cnum_t v = cshift();
    for (;;) { cskip(); if (*cp != '&') return v; cp++; v = CI(CL(v) & CL(cshift())); }
}

static cnum_t cxor(void)
{
    cnum_t v = cand();
    for (;;) { cskip(); if (*cp != '^') return v; cp++; v = CI(CL(v) ^ CL(cand())); }
}

static cnum_t cexpr(void)
{
    cnum_t v = cxor();
    for (;;) { cskip(); if (*cp != '|') return v; cp++; v = CI(CL(v) | CL(cxor())); }
}

static int ceval(const char *s, cnum_t *out)
{
    cp = s;
    cerr = 0;
    cskip();
    if (!*cp) return 1;
    *out = cexpr();
    cskip();
    if (!cerr && *cp) cerr = 1;
    return cerr;
}

static void fmtd(char *o, cnum_t v)
{
    unsigned long a = v < 0 ? (unsigned long)(-v) : (unsigned long)v;
    if (v < 0) *o++ = '-';
    if (a % 10) fmt(o, "%lu.%lu", a / 10, a % 10);
    else fmt(o, "%lu", a / 10);
}

#define CALCH 17
#define CALCW 52
#define CALCX 14
#define CALCY 4
static const char *const calkeys[5][6] = {
    { "A", "B", "C", "D", "E", "F" }, { "7", "8", "9", "(", ")", "Bk" },
    { "4", "5", "6", "*", "/", "CE" }, { "1", "2", "3", "+", "-", "=" },
    { "0", ".", "&", "|", "^", "<<" } };

static void calcbuttons(int x, int y, const char *hl)
{
    int i, j, l, p;
    char t[10];
    for (j = 0; j < 5; j++)
        for (i = 0; i < 6; i++) {
            l = strlen(calkeys[j][i]);
            p = (7 - l) / 2;
            memset(t, ' ', 7);
            memcpy(t + p, calkeys[j][i], l);
            t[7] = 0;
            buttonx(x + 2 + i * 8, y + 6 + j * 2, t, hl && !strcmp(hl, calkeys[j][i]), A_DLG);
        }
}

static void calculator(void)
{
    static char ex[45];
    char t[60], hk[2];
    const char *hl = NULL;
    int l, x = CALCX, y = CALCY, w = CALCW, i, j, r, isint;
    cnum_t v = 0;
    long lv = 0;
    unsigned k;
    unsigned long u;
    char t2[32];
    l = strlen(ex);
    for (;;) {
        box(x, y, w, CALCH, A_DLG, "Calculator");
        for (i = 1; i <= 4; i++) hline(x + 2, y + i, w - 4, A_LCDB, ' ');
        vputsn(x + 2, y + 1, A_LCDY, ">", 1);
        vputsn(x + 4, y + 1, A_LCDY, ex, 45);
        r = ceval(ex, &v);
        if (!l) {
            vputsn(x + 2, y + 2, A_LCD, "", w - 4);
        } else if (r) {
            vputsn(x + 2, y + 2, A_LCD,
                   r == 2 ? "Division by zero" : "...", w - 4);
        } else {
            fmtd(t2, v);
            fmt(t, "Dec: %s", t2);
            vputsn(x + 2, y + 2, A_LCD, t, w - 4);
            isint = (v % 10) == 0;
            lv = v / 10;
            if (isint) {
                u = (unsigned long)lv;
                fmt(t, "Hex: %lX", u);
                vputsn(x + 2, y + 3, A_LCD, t, w - 4);
                strcpy(t, "Bin: ");
                j = 5;
                i = 31;
                while (i > 0 && !((u >> i) & 1)) i--;
                for (; i >= 0; i--) {
                    t[j++] = (char)('0' + (int)((u >> i) & 1));
                    if (i && !(i & 7)) t[j++] = ' ';
                }
                t[j] = 0;
                vputsn(x + 2, y + 4, A_LCD, t, w - 4);
            }
        }
        calcbuttons(x, y, hl);
        scur(x + 4 + l, y + 1);
        k = getkey();
        hl = NULL;
        if (k == K_ESC) break;
        if (k == K_ENTER) {
            hl = "=";
            if (l && !r) {
                fmtd(ex, v);
                l = strlen(ex);
            }
            continue;
        }
        if (k == K_BS) { hl = "Bk"; if (l) ex[--l] = 0; continue; }
        if (k == K_DEL) { hl = "CE"; ex[0] = 0; l = 0; continue; }
        k &= 0xFF;
        if (k >= 32 && k < 127 && l < 44) {
            ex[l++] = (char)k; ex[l] = 0;
            hk[0] = (char)toupper(k); hk[1] = 0;
            for (j = 0; j < 5; j++)
                for (i = 0; i < 6; i++) if (!strcmp(calkeys[j][i], hk)) hl = calkeys[j][i];
        }
    }
}

static void calcpop(void)
{
    int x = CALCX, y = CALCY, w = CALCW, h = CALCH, r, c;
    unsigned short *sv = popbuf;
    unsigned cx, dx;
    union REGS rg;

    if (incalc) return;
    incalc = 1;
    rg.h.ah = 3; rg.h.bh = 0;
    int86(0x10, &rg, &rg);
    cx = rg.x.cx; dx = rg.x.dx;
    for (r = 0; r <= h; r++)
        for (c = 0; c < w + 2; c++) sv[r * (w + 2) + c] = vid[(y + r) * 80 + x + c];
    calculator();
    vdirty = 1;
    for (r = 0; r <= h; r++)
        for (c = 0; c < w + 2; c++) vid[(y + r) * 80 + x + c] = sv[r * (w + 2) + c];
    vbflush();
    rg.h.ah = 1; rg.x.cx = cx;
    int86(0x10, &rg, &rg);
    rg.h.ah = 2; rg.h.bh = 0; rg.x.dx = dx;
    int86(0x10, &rg, &rg);
    incalc = 0;
}

static void dofind(void);

static void docompare(void)
{
    int i, j, d, n0, n1;
    FENT *a, *b;
    for (d = 0; d < 2; d++) {
        PANEL *p = &paneles[d], *o = &paneles[1 - d];
        for (i = 0; i < p->n; i++) {
            a = &p->f[i];
            a->sel = 0;
            if (a->attr & _A_SUBDIR) continue;
            a->sel = 1;
            for (j = 0; j < o->n; j++) {
                b = &o->f[j];
                if (!(b->attr & _A_SUBDIR) && !strcmp(a->name, b->name)) {
                    if (a->size == b->size && a->date == b->date && a->tim == b->tim)
                        a->sel = 0;
                    break;
                }
            }
        }
        recount(p);
    }
    n0 = paneles[0].nsel; n1 = paneles[1].nsel;
    if (!n0 && !n1) msgbox("Compare", "The directories are the same");
}

enum { M_SEP, M_SELDIRS, M_SELFILES, M_FULL, M_BRIEF, M_LFN, M_NAME, M_EXT, M_DATE, M_SIZE, M_UNSORT, M_REREAD, M_DRIVE,
       M_VIEW, M_EDIT, M_COPY, M_MOVE, M_MKDIR, M_MKFILE, M_DEL, M_RENAME, M_MASS, M_SPLIT, M_JOIN, M_ATTR,
       M_SELGRP, M_DESELGRP, M_INVERT, M_QUIT, M_FORMAT, M_LABEL, M_COPYDISK, M_FIND, M_COMPDIR, M_SWAP, M_PANELS, M_SYSINFO,
       M_EDEXT, M_CALC, M_CD, M_AGENDA, M_ASCII, M_COMPFILES, M_CELLS, M_CONFIG, M_ABOUT, M_DDISK };

typedef struct { const char *txt; const char *key; int id; } MITEM;

static const MITEM mi_panel[] = {
    { "Full", "", M_FULL }, { "Brief", "", M_BRIEF }, { "Long File Names", "", M_LFN }, { "", "", M_SEP },
    { "Name", "Ctrl+F3", M_NAME }, { "Extension", "Ctrl+F4", M_EXT }, { "Date", "Ctrl+F5", M_DATE },
    { "Size", "Ctrl+F6", M_SIZE }, { "Unsorted", "", M_UNSORT }, { "", "", M_SEP },
    { "Select only dirs", "", M_SELDIRS }, { "Select only files", "", M_SELFILES }, { "", "", M_SEP },
    { "Re-read", "Ctrl+R", M_REREAD }, { "Drive...", "", M_DRIVE }
};
static const MITEM mi_files[] = {
    { "View", "F3", M_VIEW }, { "Edit", "F4", M_EDIT }, { "Copy", "F5", M_COPY }, { "Rename or move", "F6", M_MOVE },
    { "Rename", "Alt+F6", M_RENAME }, { "Make directory", "F7", M_MKDIR }, { "Make file", "Alt+F7", M_MKFILE },
    { "Delete", "F8", M_DEL }, { "", "", M_SEP }, { "Mass rename", "", M_MASS }, { "Split file", "", M_SPLIT },
    { "Join files", "", M_JOIN }, { "Attributes", "Ctrl+A", M_ATTR }, { "", "", M_SEP },
    { "Select group", "+", M_SELGRP }, { "Deselect group", "-", M_DESELGRP }, { "Invert selection", "*", M_INVERT },
    { "", "", M_SEP }, { "Quit", "F10", M_QUIT }
};
static const MITEM mi_disk[] = { { "Format diskette", "", M_FORMAT }, { "Label disk", "", M_LABEL }, { "", "", M_SEP },
    { "Copy diskette", "", M_COPYDISK }, { "", "", M_SEP }, { "DDISK", "Ctrl+K", M_DDISK } };
static const MITEM mi_cmds[] = {
    { "Find files", "Ctrl+F", M_FIND }, { "Compare dirs", "Ctrl+D", M_COMPDIR }, { "", "", M_SEP },
    { "Swap panels", "Ctrl+U", M_SWAP }, { "Panels on/off", "Ctrl+O", M_PANELS }, { "System info", "", M_SYSINFO },
    { "", "", M_SEP }, { "Edit NC.EXT", "", M_EDEXT }
};
static const MITEM mi_utils[] = {
    { "Calculator", "Ctrl+C", M_CALC }, { "CD Player", "Ctrl+P", M_CD }, { "Agenda", "", M_AGENDA },
    { "ASCII table", "", M_ASCII }, { "Compare files", "", M_COMPFILES }, { "Spreadsheet", "", M_CELLS }
};
static const MITEM mi_opts[] = { { "Configuration...", "", M_CONFIG }, { "About", "", M_ABOUT } };

#define NITEMS(a) ((int)(sizeof(a) / sizeof(a[0])))

static const MITEM *menulist(int m, int *n)
{
    if (m == 0 || m == NMENU - 1) { *n = NITEMS(mi_panel); return mi_panel; }
    if (m == 1) { *n = NITEMS(mi_files); return mi_files; }
    if (m == 2) { *n = NITEMS(mi_disk); return mi_disk; }
    if (m == 3) { *n = NITEMS(mi_cmds); return mi_cmds; }
    if (m == 4) { *n = NITEMS(mi_utils); return mi_utils; }
    *n = NITEMS(mi_opts);
    return mi_opts;
}

static int menuitems(int m)
{
    int n;
    menulist(m, &n);
    return n;
}

static void menutext(int m, int it, char *t)
{
    int n, side = m ? 1 : 0, on = 0, id;
    const MITEM *mi = &menulist(m, &n)[it];
    const char *key = mi->key;
    id = mi->id;
    if (m == 0 || m == NMENU - 1) {
        if (id >= M_FULL && id <= M_LFN) on = paneles[side].brief == (id == M_FULL ? 0 : id == M_BRIEF ? 1 : 2);
        else if (id >= M_NAME && id <= M_UNSORT) on = paneles[side].sort == id - M_NAME;
        if (id == M_DRIVE) key = side ? "Alt+F2" : "Alt+F1";
    }
    fmt(t, " %c%-17s%8s", on ? 0x10 : ' ', mi->txt, key);
}

static void aboutline(int y, const char *t)
{
    vputsn(18 + (44 - (int)strlen(t)) / 2, y, A_DLG, t, (int)strlen(t));
}

static void doabout(void)
{
    box(17, 7, 46, 11, A_DLG, "About");
    aboutline(9, "Noname Commander");
    aboutline(11, "Programado por TheElf");
    aboutline(12, "Thank for using my software!");
    button(37, 15, "  Ok  ", 1);
    cshape(0);
    getkey();
    cshape(1);
}

static void runutil(const char *args)
{
    char c[130];
    int n;
    n = fmt(c, "%sutils.exe %s", extdir, args);
    if (n > 120) { msgbox("Error", "Path too long"); return; }
    quiet = extdir[0] != 0;
    runcmd(c, 0);
    quiet = 0;
}

static void comparefiles(void)
{
    PANEL *p = &paneles[activo], *q = &paneles[1 - activo];
    FENT *e, *f = NULL;
    char fb[100], args[110];
    int i, n1 = -1, n2 = -1;

    if (p->nsel == 2) {
        for (i = 0; i < p->n; i++) if (p->f[i].sel) { if (n1 < 0) n1 = i; else n2 = i; }
        e = &p->f[n1]; f = &p->f[n2];
        strcpy(fb, f->name);
    } else {
        if (!p->n || !q->n) return;
        e = &p->f[p->cur]; f = &q->f[q->cur];
        mkpath(fb, q->path, f->name);
    }
    if ((e->attr & _A_SUBDIR) || (f->attr & _A_SUBDIR)) {
        msgbox("Compare", "Select one file in each panel");
        return;
    }
    fmt(args, "-diff %s %s", e->name, fb);
    runutil(args);
}

static char mrn[24] = "*", mre[12] = "*", mrf[24], mrr[24], mrs[8] = "1";

static void applymask(const char *mask, const char *orig, long num, char *o, int max)
{
    int n = 0, w, l;
    char t[12];
    while (*mask && n < max - 1) {
        if (*mask == '*') {
            for (l = 0; orig[l] && n < max - 1; l++) o[n++] = orig[l];
            mask++;
        } else if (*mask == '#') {
            w = 0;
            while (*mask == '#') { w++; mask++; }
            l = fmt(t, "%ld", num);
            for (; l < w && n < max - 1; l++) o[n++] = '0';
            for (w = 0; t[w] && n < max - 1; w++) o[n++] = t[w];
        } else o[n++] = *mask++;
    }
    o[n] = 0;
}

static void replall(char *s, const char *f, const char *r, int max)
{
    char t[80];
    int n = 0, lf = strlen(f);
    char *p = s;
    if (!lf) return;
    while (*p && n < max - 1) {
        if (!strnicmp(p, f, lf)) {
            const char *q = r;
            while (*q && n < max - 1) t[n++] = *q++;
            p += lf;
        } else t[n++] = *p++;
    }
    t[n] = 0;
    strcpy(s, t);
}

static void massname(const char *old, long num, char *out)
{
    char base[14], ext[6], nb[40], ne[16], full[80], *dot;
    int i;
    strcpy(full, old);
    dot = strrchr(full, '.');
    if (dot && dot != full) { *dot = 0; strncpy(ext, dot + 1, 4); ext[4] = 0; } else ext[0] = 0;
    strncpy(base, full, 12); base[12] = 0;
    applymask(mrn[0] ? mrn : "*", base, num, nb, 40);
    applymask(mre[0] ? mre : "*", ext, num, ne, 16);
    if (ne[0]) fmt(full, "%s.%s", nb, ne); else strcpy(full, nb);
    replall(full, mrf, mrr, 78);
    dot = strrchr(full, '.');
    if (dot && dot != full) { *dot = 0; strncpy(ne, dot + 1, 3); ne[3] = 0; } else ne[0] = 0;
    strncpy(nb, full, 8); nb[8] = 0;
    for (i = 0; nb[i]; i++) if (nb[i] == ' ') nb[i] = '_';
    if (ne[0]) fmt(out, "%s.%s", nb, ne); else strcpy(out, nb);
    strlwr(out);
}

static int massform(PANEL *p, int *ix, int cnt)
{
    static const char *lab[5] = { "Name:", "Extension:", "Find:", "Replace with:", "Start at:" };
    char *val[5];
    static const int mx[5] = { 20, 8, 20, 20, 5 };
    int f = 0, i, nn;
    unsigned k;
    long start;
    char b[90], nm[13];

    val[0] = mrn; val[1] = mre; val[2] = mrf; val[3] = mrr; val[4] = mrs;
    cshape(0);
    for (;;) {
        box(8, 1, 64, 22, A_DLG, "Mass rename");
        for (i = 0; i < 5; i++) {
            vputsn(10, 3 + i, A_DLG, lab[i], 13);
            fmt(b, " %-22s", val[i]);
            vputsn(24, 3 + i, i == f ? A_BTNF : A_INP, b, 24);
            if (i == f) vput(22, 3 + i, A_DLG, 0x10);
        }
        vputsn(10, 9, A_DLG, "*  = original name or extension      ## = counter (01, 02...)", 60);
        vputsn(10, 10, A_DLG, "Find/Replace with: changes one text for another in the name", 60);
        hline(9, 11, 62, A_DLG, 0xC4);
        vputsn(10, 11, A_DLG, " Result ", 11);
        start = atol(mrs);
        nn = cnt < 6 ? cnt : 6;
        for (i = 0; i < 6; i++) {
            if (i < nn) {
                massname(p->f[ix[i]].name, start + i, nm);
                fmt(b, " %-12s -> %-12s", p->f[ix[i]].name, nm);
                vputsn(10, 12 + i, A_DLG, b, 60);
            } else vputsn(10, 12 + i, A_DLG, i == nn && cnt > 6 ? "" : "", 60);
        }
        if (cnt > 6) {
            fmt(b, " ... and %d more (%d files in total)", cnt - 6, cnt);
            vputsn(10, 18, A_DLG, b, 60);
        }
        button(24, 19, "  Ok  ", f == 5);
        button(42, 19, " Cancel ", f == 6);
        vputsn(10, 21, A_DLG, "Arrows/Tab = move   Enter = edit   F10 = apply   Esc = exit", 60);
        k = getkey();
        if (k == K_ESC) return 0;
        if (k == K_F10) return 1;
        if (k == K_UP) f = f ? f - 1 : 6;
        else if (k == K_DOWN || k == K_TAB) f = (f + 1) % 7;
        else if (k == K_LEFT && f >= 5) f = f == 5 ? 6 : 5;
        else if (k == K_RIGHT && f >= 5) f = f == 5 ? 6 : 5;
        else if (k == K_ENTER) {
            if (f == 5) return 1;
            if (f == 6) return 0;
            ibfresh = 1;
            inputbox("Mass rename", lab[f], val[f], mx[f]);
            f++;
        }
    }
}

static void domass(void)
{
    PANEL *p = &paneles[activo];
    int *ix, i, n = 0, cnt = 0, top = 0, rows = 13, fail = 0, ren = 0;
    char (*nw)[13], po[100], pn[100], pt[100];
    long start;
    unsigned k;
    char b[90];

    for (i = 0; i < p->n; i++)
        if (!(p->f[i].attr & _A_SUBDIR) && (!p->nsel || p->f[i].sel)) cnt++;
    if (!cnt) { msgbox("Rename", "No files to rename"); return; }
    ix = (int *)malloc(cnt * sizeof(int));
    nw = (char (*)[13])malloc(cnt * 13);
    if (!ix || !nw) { free(ix); free(nw); msgbox("Error", "Out of memory"); return; }
    for (i = 0; i < p->n; i++)
        if (!(p->f[i].attr & _A_SUBDIR) && (!p->nsel || p->f[i].sel)) ix[n++] = i;
    if (!massform(p, ix, cnt)) { free(ix); free(nw); return; }
    start = atol(mrs);
    for (i = 0; i < cnt; i++) massname(p->f[ix[i]].name, start + i, nw[i]);

    cshape(0);
    for (;;) {
        box(8, 3, 64, 19, A_DLG, "Preview");
        for (i = 0; i < rows; i++) {
            if (top + i < cnt) {
                fmt(b, " %-12s -> %-12s %s", p->f[ix[top + i]].name, nw[top + i],
                    strcmp(p->f[ix[top + i]].name, nw[top + i]) ? "" : "(same)");
                vputsn(9, 5 + i, A_DLG, b, 62);
            } else vputsn(9, 5 + i, A_DLG, "", 62);
        }
        fmt(b, " %d files   Enter = rename   Esc = cancel", cnt);
        hline(9, 19, 62, A_DLG, 0xC4);
        vputsn(9, 20, A_DLG, b, 62);
        k = getkey();
        if (k == K_ESC) { free(ix); free(nw); cshape(1); return; }
        if (k == K_ENTER) break;
        if (k == K_UP) { if (top) top--; }
        else if (k == K_DOWN) { if (top + rows < cnt) top++; }
        else if (k == K_PGUP) { top -= rows; if (top < 0) top = 0; }
        else if (k == K_PGDN) { if (top + rows < cnt) top += rows; if (top + rows > cnt && cnt > rows) top = cnt - rows; }
    }
    cshape(1);

    for (i = 0; i < cnt; i++) {
        nw[i][12] = 0;
        if (!strcmp(p->f[ix[i]].name, nw[i]) || !nw[i][0]) { nw[i][12] = 2; continue; }
        mkpath(po, p->path, p->f[ix[i]].name);
        fmt(b, "~rn%04d.tmp", i);
        mkpath(pt, p->path, b);
        if (rename(po, pt)) { nw[i][12] = 2; fail++; }
    }

    for (i = 0; i < cnt; i++) {
        if (nw[i][12] == 2) continue;
        fmt(b, "~rn%04d.tmp", i);
        mkpath(pt, p->path, b);
        mkpath(pn, p->path, nw[i]);
        if (exists(pn) || rename(pt, pn)) {
            mkpath(po, p->path, p->f[ix[i]].name);
            rename(pt, po);
            fail++;
        } else ren++;
    }
    free(ix); free(nw);
    recargar(activo);
    if (fail) {
        fmt(b, "%d renamed, %d with errors (already exists)", ren, fail);
        msgbox("Mass rename", b);
    }
}

static void editor(const char *fn, const char *dir);

static void intercambiar_paneles(void)
{
    PANEL t;
    int x0 = paneles[0].x, x1 = paneles[1].x;
    t = paneles[0]; paneles[0] = paneles[1]; paneles[1] = t;
    paneles[0].x = x0; paneles[1].x = x1;
    saveini();
}

static void sysinfo(void)
{
    union REGS r;
    char b[60];
    unsigned long kb;
    r.h.ah = 0x30;
    int86(0x21, &r, &r);
    box(18, 6, 44, 12, A_DLG, "System information");
    fmt(b, " DOS version       %d.%02d", r.h.al, r.h.ah);
    vputsn(20, 8, A_DLG, b, 40);
    r.h.ah = 0x48; r.x.bx = 0xFFFF;
    int86(0x21, &r, &r);
    kb = (unsigned long)r.x.bx >> 6;
    fmt(b, " Free memory       %lu KB", kb);
    vputsn(20, 9, A_DLG, b, 40);
    fmt(b, " Video             %s", mono ? "Monochrome" : "Color");
    vputsn(20, 10, A_DLG, b, 40);
    fmt(b, " Long file names   %s", lfn_ok ? "Yes" : "No");
    vputsn(20, 11, A_DLG, b, 40);
    fmt(b, " Current drive     %c:", toupper(paneles[activo].path[0]));
    vputsn(20, 12, A_DLG, b, 40);
    button(37, 15, "  Ok  ", 1);
    cshape(0);
    getkey();
    cshape(1);
}

static void config_fixed(int bx, int by)
{
    grp(bx + 2, by + 2, 40, 5, "Screen colors");
    grp(bx + 2, by + 7, 40, 4, "Screen options");
}

static void configdlg(void)
{
    FITEM it[7];
    int sel = cscheme, clk = mostrar_reloj, cex = confirmar_salida, r, bx = 18, by = 5;
    setitem(&it[0], 3, bx + 5, by + 3, 0, 0, &sel, NULL, "Color 1");
    setitem(&it[1], 3, bx + 5, by + 4, 0, 1, &sel, NULL, "Color 2");
    setitem(&it[2], 3, bx + 5, by + 5, 0, 2, &sel, NULL, "B & W");
    setitem(&it[3], 1, bx + 5, by + 8, 0, 0, &clk, NULL, "Clock");
    setitem(&it[4], 1, bx + 5, by + 9, 0, 0, &cex, NULL, "Confirm exit");
    setitem(&it[5], 2, bx + 12, by + 12, 0, 1, NULL, NULL, "  Ok  ");
    setitem(&it[6], 2, bx + 24, by + 12, 0, 0, NULL, NULL, "  Cancel  ");
    formfocus = 0;
    r = runform(bx, by, 44, 15, "Configuration", it, 7, config_fixed);
    if (r != 1) return;
    cscheme = sel;
    mostrar_reloj = clk;
    confirmar_salida = cex;
    col = mono ? colm : (cscheme == 1 ? colc2 : (cscheme == 2 ? colm : colc));
    saveini();
}

typedef struct { int spt, heads, cyls; } GEO;

static char imgpath[70] = "FLOPPY.IMG";

/* El DMA del disquete no puede cruzar un limite de 64K. Se pide un buffer de
   18 KB y se elige adentro un tramo de 9 KB (una pista) que no lo cruce. */
static unsigned char __far *dmaptr(unsigned char __far *base)
{
    unsigned long p = ((unsigned long)FP_SEG(base) << 4) + FP_OFF(base);
    unsigned o = 0;
    if ((p & 0xFFFFUL) + 9216UL > 0x10000UL) o = (unsigned)(0x10000UL - (p & 0xFFFFUL));
    return base + o;
}

static int bio(int rw, int d, int c, int h, int s, int n, unsigned char __far *p)
{
    union REGS r;
    struct SREGS sr;
    int t;
    for (t = 0; t < 3; t++) {
        segread(&sr);
        r.h.ah = rw ? 3 : 2;
        r.h.al = (unsigned char)n;
        r.h.ch = (unsigned char)(c & 255);
        r.h.cl = (unsigned char)((s & 63) | ((c >> 2) & 0xC0));
        r.h.dh = (unsigned char)h;
        r.h.dl = (unsigned char)d;
        r.x.bx = FP_OFF(p);
        sr.es = FP_SEG(p);
        int86x(0x13, &r, &r, &sr);
        if (!r.x.cflag) return 0;
        r.h.ah = 0;
        r.h.dl = (unsigned char)d;
        int86(0x13, &r, &r);
    }
    return 1;
}

/* La geometria del disquete sale del sector de arranque (BPB). Para una imagen
   sale del tamano del archivo (360K, 720K, 1.2M o 1.44M). */
static int geo_from_disk(int d, GEO *g, unsigned char __far *p)
{
    unsigned tot;
    if (bio(0, d, 0, 0, 1, 1, p)) return 1;
    if ((p[0x0B] | (p[0x0C] << 8)) != 512) return 1;
    g->spt = p[0x18];
    g->heads = p[0x1A];
    tot = p[0x13] | (p[0x14] << 8);
    if (!tot || g->spt < 1 || g->spt > 18 || g->heads < 1 || g->heads > 2) return 1;
    g->cyls = tot / (g->spt * g->heads);
    if (g->cyls < 35 || g->cyls > 82) return 1;
    return 0;
}

static int geo_from_size(long sz, GEO *g)
{
    static const long sizes[4] = { 368640L, 737280L, 1228800L, 1474560L };
    static const int spt[4] = { 9, 9, 15, 18 };
    static const int cyl[4] = { 40, 80, 80, 80 };
    int i;
    for (i = 0; i < 4; i++)
        if (sz == sizes[i]) { g->spt = spt[i]; g->heads = 2; g->cyls = cyl[i]; return 0; }
    return 1;
}

static int stopkey(void)
{
    if (kbhit()) return getkey() == K_ESC;
    return 0;
}

static int disk2file(int d, const char *path, GEO *g, unsigned char __far *p, int *bad)
{
    int fd, c, h, s, n = g->spt * 512;
    unsigned w;
    char t[60];
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE);
    if (fd < 0) return 1;
    for (c = 0; c < g->cyls; c++) {
        fmt(t, "Reading cylinder %d of %d", c + 1, g->cyls);
        status("Copy diskette", t);
        if (stopkey()) { close(fd); return 2; }
        for (h = 0; h < g->heads; h++) {
            if (bio(0, d, c, h, 1, g->spt, p))
                for (s = 1; s <= g->spt; s++)
                    if (bio(0, d, c, h, s, 1, p + (s - 1) * 512)) {
                        _fmemset(p + (s - 1) * 512, 0, 512);
                        (*bad)++;
                    }
            if (_dos_write(fd, p, n, &w) || w != (unsigned)n) { close(fd); return 1; }
        }
    }
    close(fd);
    return 0;
}

static int file2disk(int d, const char *path, GEO *g, unsigned char __far *p)
{
    int fd, c, h, n = g->spt * 512;
    unsigned w;
    char t[60];
    fd = open(path, O_RDONLY | O_BINARY);
    if (fd < 0) return 1;
    for (c = 0; c < g->cyls; c++) {
        fmt(t, "Writing cylinder %d of %d", c + 1, g->cyls);
        status("Copy diskette", t);
        if (stopkey()) { close(fd); return 2; }
        for (h = 0; h < g->heads; h++) {
            if (_dos_read(fd, p, n, &w) || w != (unsigned)n) { close(fd); return 1; }
            if (bio(1, d, c, h, 1, g->spt, p)) { close(fd); return 3; }
        }
    }
    close(fd);
    return 0;
}

static void dcopy_fixed(int bx, int by)
{
    grp(bx + 2, by + 2, 38, 5, "Source");
    grp(bx + 2, by + 7, 38, 5, "Target");
    vputsn(bx + 3, by + 12, A_DLG, "Image file", 10);
    vput(bx, by + 13, A_DLG, 0xC7); hline(bx + 1, by + 13, 40, A_DLG, 0xC4); vput(bx + 41, by + 13, A_DLG, 0xB6);
}

static void dodiskcopy(int src, int dst)
{
    FITEM it[10];
    unsigned char __far *base, __far *p;
    char tmp[100], *file, t[100];
    GEO g;
    long sz;
    int r, made = 0, bad = 0, bx = 19, by = 6, fd;
    static const char *lab[3] = { "A:", "B:", "Image file" };
    setitem(&it[0], 3, bx + 4, by + 3, 0, 0, &src, NULL, lab[0]);
    setitem(&it[1], 3, bx + 4, by + 4, 0, 1, &src, NULL, lab[1]);
    setitem(&it[2], 3, bx + 4, by + 5, 0, 2, &src, NULL, lab[2]);
    setitem(&it[3], 3, bx + 4, by + 8, 0, 0, &dst, NULL, lab[0]);
    setitem(&it[4], 3, bx + 4, by + 9, 0, 1, &dst, NULL, lab[1]);
    setitem(&it[5], 3, bx + 4, by + 10, 0, 2, &dst, NULL, lab[2]);
    setitem(&it[6], 0, bx + 15, by + 12, 24, 0, NULL, imgpath, "");
    it[6].max = 66;
    setitem(&it[7], 2, bx + 8, by + 14, 0, 1, NULL, NULL, "  Ok  ");
    setitem(&it[8], 2, bx + 22, by + 14, 0, 0, NULL, NULL, "  Cancel  ");
    formfocus = 7;
    r = runform(bx, by, 42, 17, "Copy diskette", it, 9, dcopy_fixed);
    if (r != 1) return;
    if (src == 2 && dst == 2) { msgbox("Copy diskette", "Choose a floppy drive in source or target"); return; }
    base = (unsigned char __far *)_fmalloc(18432);
    if (!base) { msgbox("Error", "Not enough memory"); return; }
    p = dmaptr(base);
    file = imgpath;
    if (src != 2 && dst != 2) { fmt(tmp, "%sNCFLOP.TMP", extdir); file = tmp; made = 1; }
    if (src == 2) {
        fd = open(file, O_RDONLY | O_BINARY);
        if (fd < 0) { msgbox("Error", "Cannot open the image file"); _ffree(base); return; }
        sz = filelength(fd);
        close(fd);
        if (geo_from_size(sz, &g)) { msgbox("Error", "The image is not a 360K, 720K, 1.2M or 1.44M floppy"); _ffree(base); return; }
    } else if (dst == 2) {
        fd = open(file, O_RDONLY | O_BINARY);
        if (fd >= 0) {
            close(fd);
            if (!confirm("Copy diskette", "The image file exists. Overwrite?")) { _ffree(base); return; }
        }
    }
    if (dst != 2) {
        fmt(t, "Everything on %c: will be erased. Continue?", 'A' + dst);
        if (!confirm("Copy diskette", t)) { _ffree(base); return; }
    }
    if (src != 2) {
        if (geo_from_disk(src, &g, p)) { msgbox("Error", "Cannot read the disk (is it a DOS floppy?)"); _ffree(base); return; }
        r = disk2file(src, file, &g, p, &bad);
        if (r) {
            msgbox("Copy diskette", r == 2 ? "Cancelled" : "Read error");
            if (made) unlink(file);
            _ffree(base);
            return;
        }
    }
    if (dst != 2) {
        if (src == dst) {
            fmt(t, "Insert the target disk in %c: and continue?", 'A' + dst);
            if (!confirm("Copy diskette", t)) { if (made) unlink(file); _ffree(base); return; }
        }
        r = file2disk(dst, file, &g, p);
        if (r) msgbox("Copy diskette", r == 2 ? "Cancelled" : r == 3 ? "Write error (is the disk formatted for this size?)" : "File error");
    } else r = 0;
    if (made) unlink(file);
    _ffree(base);
    if (!r) {
        if (bad) { fmt(t, "Done. %d sectors could not be read (filled with zeros)", bad); msgbox("Copy diskette", t); }
        else msgbox("Copy diskette", "Done");
    }
    recargar(0);
    recargar(1);
}

static void fmt_fixed(int bx, int by)
{
    grp(bx + 2, by + 2, 22, 4, "Drive");
    grp(bx + 2, by + 6, 22, 6, "Size");
    grp(bx + 26, by + 2, 32, 4, "Options");
    grp(bx + 26, by + 6, 32, 4, "Format Type");
    vputsn(bx + 28, by + 3, A_DLG, "Volume Label", 12);
    vput(bx, by + 12, A_DLG, 0xC7); hline(bx + 1, by + 12, 58, A_DLG, 0xC4); vput(bx + 59, by + 12, A_DLG, 0xB6);
}

static void dofmt(void)
{
    static const char *cf[4] = { "360", "720", "1200", "1440" };
    static const char *cn[4] = { "360K", "720K", "1.2M", "1.44M" };
    static char vol[12];
    FITEM it[12];
    int d = 0, c = 3, sys = 0, quick = 0, r, bx = 10, by = 4, i;
    char b[80];
    setitem(&it[0], 3, bx + 4, by + 3, 0, 0, &d, NULL, "A:");
    setitem(&it[1], 3, bx + 4, by + 4, 0, 1, &d, NULL, "B:");
    for (i = 0; i < 4; i++) setitem(&it[2 + i], 3, bx + 4, by + 7 + i, 0, i, &c, NULL, cn[i]);
    setitem(&it[6], 0, bx + 41, by + 3, 11, 0, NULL, vol, "");
    setitem(&it[7], 1, bx + 28, by + 4, 0, 0, &sys, NULL, "Make System Disk");
    setitem(&it[8], 3, bx + 28, by + 7, 0, 0, &quick, NULL, "Normal");
    setitem(&it[9], 3, bx + 28, by + 8, 0, 1, &quick, NULL, "Quick");
    setitem(&it[10], 2, bx + 14, by + 13, 0, 1, NULL, NULL, "  Format  ");
    setitem(&it[11], 2, bx + 32, by + 13, 0, 0, NULL, NULL, "  Cancel  ");
    formfocus = 10;
    r = runform(bx, by, 60, 16, "Format diskette", it, 12, fmt_fixed);
    if (r != 1) return;
    fmt(b, "Everything on %c: will be erased. Continue?", 'A' + d);
    if (!confirm("Format", b)) return;
    fmt(b, "FORMAT %c: /F:%s%s", 'A' + d, cf[c], quick ? " /Q" : "");
    if (vol[0]) { strcat(b, " /V:"); strcat(b, vol); }
    runcmd(b, 0);
    if (sys) {
        fmt(b, "SYS %c:", 'A' + d);
        runcmd(b, 0);
    }
}

static void lab_fixed(int bx, int by)
{
    vputsn(bx + 3, by + 2, A_DLG, "Label for drive", 15);
    vput(bx, by + 4, A_DLG, 0xC7); hline(bx + 1, by + 4, 38, A_DLG, 0xC4); vput(bx + 39, by + 4, A_DLG, 0xB6);
}

static void dolabel(void)
{
    static char vol[12];
    FITEM it[3];
    int r, bx = 20, by = 8;
    char b[40];
    fmt(b, "Label for drive %c:", toupper(paneles[activo].path[0]));
    vol[0] = 0;
    setitem(&it[0], 0, bx + 22, by + 2, 11, 0, NULL, vol, "");
    setitem(&it[1], 2, bx + 8, by + 5, 0, 1, NULL, NULL, "  Ok  ");
    setitem(&it[2], 2, bx + 22, by + 5, 0, 0, NULL, NULL, "  Cancel  ");
    formfocus = 0;
    r = runform(bx, by, 40, 8, "Label disk", it, 3, lab_fixed);
    if (r != 1) return;
    fmt(b, "LABEL %c:%s", toupper(paneles[activo].path[0]), vol);
    runcmd(b, 0);
}

static void menurun(int m, int it)
{
    int n, side = m ? 1 : 0, id;
    char fn[100];
    id = menulist(m, &n)[it].id;
    if (m == NMENU - 1) side = 1;
    switch (id) {
    case M_SELDIRS: selonly(&paneles[side], 1); break;
    case M_SELFILES: selonly(&paneles[side], 0); break;
    case M_FULL: panelmode(side, 0); break;
    case M_BRIEF: panelmode(side, 1); break;
    case M_LFN: panelmode(side, 2); break;
    case M_NAME: case M_EXT: case M_DATE: case M_SIZE: case M_UNSORT:
        paneles[side].sort = id - M_NAME;
        reordenar(&paneles[side]);
        saveini();
        break;
    case M_REREAD: recargar(0); recargar(1); break;
    case M_DRIVE: dodrive(side); break;
    case M_VIEW: injkey = K_F3; break;
    case M_EDIT: injkey = K_F4; break;
    case M_COPY: hacer_copia(0); break;
    case M_MOVE: hacer_copia(1); break;
    case M_MKDIR: domkdir(); break;
    case M_MKFILE: domkfile(); break;
    case M_DEL: hacer_borrado(); break;
    case M_RENAME: dorename(); break;
    case M_MASS: domass(); break;
    case M_SPLIT: dosplit(); break;
    case M_JOIN: dojoin(); break;
    case M_ATTR: doattr(); break;
    case M_SELGRP: doselect(1); break;
    case M_DESELGRP: doselect(0); break;
    case M_INVERT: invertsel(&paneles[activo]); break;
    case M_QUIT: quit(); break;
    case M_FORMAT: dofmt(); break;
    case M_LABEL: dolabel(); break;
    case M_COPYDISK: dodiskcopy(0, 1); break;
    case M_DDISK:
        if (ddisk_here()) ddmenu(0);
        else msgbox("DDISK", "DDISK.SYS not loaded");
        break;
    case M_FIND: dofind(); break;
    case M_COMPDIR: docompare(); break;
    case M_SWAP: intercambiar_paneles(); break;
    case M_PANELS: mostrar_pantalla_usuario(); cshape(1); getkey(); break;
    case M_SYSINFO: sysinfo(); break;
    case M_EDEXT:
        fmt(fn, "%sNC.EXT", extdir);
        editor(fn, paneles[activo].path);
        recargar(0);
        recargar(1);
        break;
    case M_CALC: calculator(); break;
    case M_CD: cdplayer(); break;
    case M_AGENDA: runutil("-agenda"); break;
    case M_ASCII: runutil("-ascii"); break;
    case M_COMPFILES: comparefiles(); break;
    case M_CELLS:
        fmt(fn, "%scells.exe", extdir);
        quiet = extdir[0] != 0;
        runcmd(fn, 0);
        quiet = 0;
        break;
    case M_CONFIG: configdlg(); break;
    case M_ABOUT: doabout(); break;
    }
}

static void domenu(void)
{
    int m = activo ? NMENU - 1 : 0, it = 0, n, j, x, w = 30, full = 1, id;
    const MITEM *mi;
    unsigned k;
    char t[40];

    cshape(0);
    for (;;) {
        mi = menulist(m, &n);
        x = mpos[m] - 1;
        if (x + w + 2 > 80) x = 80 - w - 2;
        if (full) {
            drawall();
            cshape(0);
            j = fmt(t, " %s ", mtitle[m]);
            vputsn(mpos[m] - 1, 0, A_SELD, t, j);
            vput(mpos[m], 0, A_SELHOT, mtitle[m][0]);
            box(x, 1, w, n + 2, A_DLG, NULL);
            if (cscheme == 1 && !mono) {
                vput(x, 1, A_MBLUE, 0xDA); hline(x + 1, 1, w - 2, A_MBLUE, 0xC4); vput(x + w - 1, 1, A_MBLUE, 0xBF);
                for (j = 2; j < n + 2; j++) { vput(x, j, A_MBLUE, 0xB3); vput(x + w - 1, j, A_MBLUE, 0xB3); }
                vput(x, n + 2, A_MBLUE, 0xC0); hline(x + 1, n + 2, w - 2, A_MBLUE, 0xC4); vput(x + w - 1, n + 2, A_MBLUE, 0xD9);
            }
            full = 0;
        }
        for (j = 0; j < n; j++) {
            if (mi[j].id == M_SEP) { hline(x + 1, 2 + j, w - 2, cscheme == 1 && !mono ? A_MBLUE : A_DLG, 0xC4); continue; }
            menutext(m, j, t);
            vputhot(x + 1, 2 + j, j == it ? A_SELD : A_DLG, j == it ? A_SELHOT : A_HOT, t, w - 2);
        }
        k = getkey();
        if (k == K_ESC || k == K_F9 || k == K_F10) break;
        if (k == K_LEFT) { m = (m + NMENU - 1) % NMENU; it = 0; full = 1; }
        else if (k == K_RIGHT) { m = (m + 1) % NMENU; it = 0; full = 1; }
        else if (k == K_UP) { do it = it ? it - 1 : n - 1; while (mi[it].id == M_SEP); }
        else if (k == K_DOWN) { do it = (it + 1) % n; while (mi[it].id == M_SEP); }
        else if (k == K_ENTER) { cshape(1); menurun(m, it); return; }
    }
    cshape(1);
}

static int vfd;
static unsigned char *vlb;

static int rdat(long pos, unsigned char *b, int n)
{
    lseek(vfd, pos, SEEK_SET);
    n = read(vfd, b, n);
    return n < 0 ? 0 : n;
}

static int byteat(long pos)
{
    unsigned char c;
    return rdat(pos, &c, 1) == 1 ? c : -1;
}

static long linestart(long q)
{
    long from;
    int n, i;
    if (q <= 0) return 0;
    from = q > 256 ? q - 256 : 0;
    n = rdat(from, vlb, (int)(q - from));
    for (i = n - 1; i >= 0; i--) if (vlb[i] == '\n') return from + i + 1;
    return from;
}

/* Para subir una linea en el visor hay que repetir el mismo corte que hace el
   dibujo al bajar: se busca el inicio real de la linea logica (hasta 8 KB atras)
   y se la recorre hacia adelante de a 80 columnas, con tabuladores y \r.
   Si se calculara de otra forma, la pantalla repetiria lineas o saltaria. */
static long linestart_far(long q)
{
    long from, low = q > 8192 ? q - 8192 : 0;
    int n, i;
    while (q > low) {
        from = q > 256 ? q - 256 : 0;
        if (from < low) from = low;
        n = rdat(from, vlb, (int)(q - from));
        for (i = n - 1; i >= 0; i--) if (vlb[i] == '\n') return from + i + 1;
        q = from;
    }
    return low;
}

static long rowend(long r)
{
    int n, i = 0, x = 0, c;
    n = rdat(r, vlb, 200);
    while (i < n && x < 80) {
        c = vlb[i++];
        if (c == '\n') return r + i;
        if (c == '\r') continue;
        if (c == '\t') { do x++; while (x < 80 && (x & 7)); continue; }
        x++;
    }
    if (x >= 80) {
        if (i < n && vlb[i] == '\r') i++;
        if (i < n && vlb[i] == '\n') i++;
    }
    return r + i;
}

static long prevline(long pos)
{
    long r, nx;
    if (pos <= 0) return 0;
    r = linestart_far(pos - 1);
    for (;;) {
        nx = rowend(r);
        if (nx >= pos || nx <= r) return r;
        r = nx;
    }
}

static char vsrch[40];
static long vmpos = -1;
static int vmlen;

static long vfind(long from, long size, unsigned char *b)
{
    int n, i, j, l = strlen(vsrch);
    long pos = from;
    if (!l) return -1;
    while (pos < size) {
        lseek(vfd, pos, SEEK_SET);
        n = read(vfd, b, 4096);
        if (n < l) return -1;
        for (i = 0; i + l <= n; i++) {
            for (j = 0; j < l; j++)
                if (toupper(b[i + j]) != toupper((unsigned char)vsrch[j])) break;
            if (j == l) return pos + i;
        }
        pos += n - l + 1;
        if (_bios_keybrd(_KEYBRD_READY) && (_bios_keybrd(_KEYBRD_READ) & 0xFF) == 27) return -2;
    }
    return -1;
}

static void viewer0(const char *fn)
{
    long size, top = 0, lo[24], dtop = -1, fp;
    int at;
    int dhex = -1;
    int hex = 0, r, i, n, x, k, c;
    unsigned char *b;
    char t[100];
    unsigned key;

    b = (unsigned char *)malloc(4096 + 256);
    if (!b) { msgbox("Error", "Out of memory"); return; }
    vlb = b + 4096;
    vmpos = -1;
    vfd = open(fn, O_RDONLY | O_BINARY);
    if (vfd < 0) { free(b); msgbox("Error", "Cannot open file"); return; }
    size = lseek(vfd, 0L, SEEK_END);
    cshape(0);
    for (;;) {
        if (top == dtop && hex == dhex) goto waitkey;
        dtop = top; dhex = hex;
        fmt(t, " %.50s  %ld bytes  %s", fn, size, hex ? "[HEX]" : "[TEXT]");
        vputsn(0, 0, A_KEYL, t, 80);
        if (hex) {
            n = rdat(top, b, 16 * 23);
            for (r = 0; r < 23; r++) {
                i = r * 16;
                if (i >= n) { hline(0, r + 1, 80, A_TXT, ' '); continue; }
                x = fmt(t, "%08lX ", top + i);
                for (k = 0; k < 16; k++) {
                    if (i + k < n) x += fmt(t + x, "%02X ", b[i + k]);
                    else x += fmt(t + x, "   ");
                }
                vputsn(0, r + 1, A_TXT, t, 80);
                for (k = 0; k < 16 && i + k < n; k++) vput(58 + k, r + 1, A_TXT, b[i + k] ? b[i + k] : '.');
            }
        } else {
            n = rdat(top, b, 4096);
            i = 0;
            for (r = 0; r < 23; r++) {
                lo[r] = top + i;
                x = 0;
                while (i < n && x < 80) {
                    c = b[i++];
                    if (c == '\n') break;
                    if (c == '\r') continue;
                    if (c == '\t') { do vput(x++, r + 1, A_TXT, ' '); while (x < 80 && (x & 7)); continue; }
                    at = (vmpos >= 0 && top + i - 1 >= vmpos && top + i - 1 < vmpos + vmlen) ? A_SELD : A_TXT;
                    vput(x++, r + 1, at, c ? c : ' ');
                }
                if (x >= 80) {
                    if (i < n && b[i] == '\r') i++;
                    if (i < n && b[i] == '\n') i++;
                }
                hline(x, r + 1, 80 - x, A_TXT, ' ');
            }
            lo[23] = top + i;
        }
        dibujar_teclas(viewkeys);
waitkey:
        key = getkey();
        if (key == K_DOWN || key == K_UP || key == K_PGDN || key == K_PGUP) drainkey();
        if (key == K_ESC || key == K_F3 || key == K_F10) break;
        if (key == K_F4) {
            hex ^= 1;
            if (hex) top &= ~15L; else top = linestart(top);
            continue;
        }
        if (key == K_F7 || key == K_SF7 || key == 'n' || key == 'N' ||
            ((key & 0xFF) == 'n' || (key & 0xFF) == 'N')) {
            if (key == K_F7 || !vsrch[0]) {
                char q[40];
                strcpy(q, vsrch);
                if (!inputbox("Find", "Text to find:", q, 38) || !q[0]) { dtop = -1; continue; }
                strcpy(vsrch, q);
                fp = hex ? top : linestart(top);
            } else fp = vmpos >= 0 ? vmpos + 1 : top;
            fp = vfind(fp, size, b);
            if (fp == -2) { dtop = -1; continue; }
            if (fp < 0) {
                vmpos = -1;
                msgbox("Find", "Not found");
                dtop = -1;
                continue;
            }
            vmpos = fp; vmlen = strlen(vsrch);
            top = hex ? (fp & ~15L) : linestart(fp);
            dtop = -1;
            continue;
        }
        if (hex) {
            switch (key) {
            case K_DOWN: if (top + 16 < size) top += 16; break;
            case K_UP:   top -= 16; break;
            case K_PGDN: if (top + 368 < size) top += 368; break;
            case K_PGUP: top -= 368; break;
            case K_HOME: top = 0; break;
            case K_END:  top = size > 368 ? ((size - 368 + 15) & ~15L) : 0; break;
            }
            if (top < 0) top = 0;
        } else {
            switch (key) {
            case K_DOWN: if (lo[1] < size) top = lo[1]; break;
            case K_UP:   top = prevline(top); break;
            case K_PGDN: if (lo[23] < size) top = lo[23]; break;
            case K_PGUP: for (k = 0; k < 23; k++) top = prevline(top); break;
            case K_HOME: top = 0; break;
            case K_END:  top = size; for (k = 0; k < 23; k++) top = prevline(top); break;
            }
        }
    }
    close(vfd);
    free(b);
    cshape(1);
}

static void viewer(const char *fn)
{
    viewer0(fn);
}

static unsigned tseg;
static unsigned long tcap, tlen, gs, ge;
static unsigned clipseg;
static unsigned long cliplen;

static unsigned char __far *LP(unsigned long ph)
{
    return (unsigned char __far *)MK_FP(tseg + (unsigned)(ph >> 4), (unsigned)(ph & 15));
}

static unsigned char GB(unsigned long p)
{
    return *LP(p < gs ? p : p + (ge - gs));
}

static void SB(unsigned long p, unsigned char v)
{
    *LP(p < gs ? p : p + (ge - gs)) = v;
}

static void hmove(unsigned long dst, unsigned long src, unsigned long n)
{
    unsigned m;
    if (dst < src) {
        while (n) {
            m = n > 0x7000UL ? 0x7000 : (unsigned)n;
            _fmemmove(LP(dst), LP(src), m);
            dst += m; src += m; n -= m;
        }
    } else {
        while (n) {
            m = n > 0x7000UL ? 0x7000 : (unsigned)n;
            n -= m;
            _fmemmove(LP(dst + n), LP(src + n), m);
        }
    }
}

static void egap(unsigned long at)
{
    unsigned long n;
    if (at == gs) return;
    if (at < gs) {
        n = gs - at;
        hmove(ge - n, at, n);
        gs = at;
        ge -= n;
    } else {
        n = at - gs;
        hmove(gs, ge, n);
        gs += n;
        ge += n;
    }
}

static void rdrange(unsigned dseg, unsigned long pos, unsigned long n)
{
    unsigned long done = 0, ph;
    unsigned m;
    while (done < n) {
        m = n - done > 0x7000UL ? 0x7000 : (unsigned)(n - done);
        if (pos < gs && pos + m > gs) m = (unsigned)(gs - pos);
        ph = pos < gs ? pos : pos + (ge - gs);
        _fmemcpy(MK_FP(dseg + (unsigned)(done >> 4), (unsigned)(done & 15)), LP(ph), m);
        pos += m;
        done += m;
    }
}

static void rdnear(unsigned char *dst, unsigned long pos, unsigned n)
{
    unsigned m;
    while (n) {
        m = n;
        if (pos < gs && pos + m > gs) m = (unsigned)(gs - pos);
        _fmemcpy(dst, LP(pos < gs ? pos : pos + (ge - gs)), m);
        dst += m;
        pos += m;
        n -= m;
    }
}

static int wrrange(int fd, unsigned long pos, unsigned long n)
{
    unsigned long ph;
    unsigned m, w;
    while (n) {
        m = n > 0x7000UL ? 0x7000 : (unsigned)n;
        if (pos < gs && pos + m > gs) m = (unsigned)(gs - pos);
        ph = pos < gs ? pos : pos + (ge - gs);
        _dos_write(fd, LP(ph), m, &w);
        if (w != m) return 0;
        pos += m;
        n -= m;
    }
    return 1;
}

static unsigned long ncnt(unsigned long pa, unsigned long pb)
{
    unsigned long c = 0;
    unsigned m, r;
    unsigned char __far *p;
    unsigned char __far *q;
    while (pa < pb) {
        m = pb - pa > 0x7000UL ? 0x7000 : (unsigned)(pb - pa);
        p = LP(pa);
        r = m;
        while (r && (q = (unsigned char __far *)_fmemchr(p, '\n', r)) != NULL) {
            c++;
            r -= (unsigned)(q - p) + 1;
            p = q + 1;
        }
        pa += m;
    }
    return c;
}

static unsigned long nlcount(unsigned long a, unsigned long b)
{
    unsigned long c = 0, m;
    if (a >= b) return 0;
    if (a < gs) {
        m = b < gs ? b : gs;
        c += ncnt(a, m);
    }
    if (b > gs) {
        m = a > gs ? a : gs;
        c += ncnt(m + (ge - gs), b + (ge - gs));
    }
    return c;
}

static unsigned allochigh(unsigned paras)
{
    union REGS r;
    unsigned strat, link, seg;
    int haslink;
    r.x.ax = 0x5800; intdos(&r, &r); strat = r.x.ax;
    r.x.ax = 0x5802; intdos(&r, &r); haslink = !r.x.cflag; link = r.h.al;
    if (haslink) { r.x.ax = 0x5803; r.x.bx = 1; intdos(&r, &r); }
    r.x.ax = 0x5801; r.x.bx = 0x82; intdos(&r, &r);
    if (r.x.cflag) { r.x.ax = 0x5801; r.x.bx = 2; intdos(&r, &r); }
    if (_dos_allocmem(paras, &seg)) seg = 0;
    r.x.ax = 0x5801; r.x.bx = strat; intdos(&r, &r);
    if (haslink) { r.x.ax = 0x5803; r.x.bx = link; intdos(&r, &r); }
    return seg;
}

static int clipset(unsigned long a, unsigned long n)
{
    unsigned seg;
    if (clipseg) { _dos_freemem(clipseg); clipseg = 0; cliplen = 0; }
    if (!n) return 1;
    if (n > 0xFFFF0UL) return 0;
    seg = allochigh((unsigned)((n + 15) >> 4));
    if (!seg) return 0;
    rdrange(seg, a, n);
    clipseg = seg;
    cliplen = n;
    return 1;
}

static unsigned long epos, etop, esa, ecpos, ecln, egoto;
static unsigned elcol, ewant;
static int esel, emod, ehex, enib, easc, eovr, ecx, ecy;
static char efn[90], edir[80], emsg[60], sfind[41], srepl[41], lastadd[80];

static const char *editkeys[10] = { "Help","Save","","Hex/Txt","Copy","Paste","Find","Insert","","Quit" };

static int eroom(unsigned long add)
{
    unsigned long gap = ge - gs, d, ncap;
    unsigned maxp;

    if (gap >= add) return 1;
    d = (add - gap + 16384UL + 15) & ~15UL;
    ncap = tcap + d;
    if (ncap > 0xFFFF0UL || _dos_setblock((unsigned)(ncap >> 4), tseg, &maxp)) {
        d = (add - gap + 15) & ~15UL;
        ncap = tcap + d;
        if (ncap > 0xFFFF0UL || _dos_setblock((unsigned)(ncap >> 4), tseg, &maxp)) return 0;
    }
    hmove(ge + d, ge, tcap - ge);
    ge += d;
    tcap = ncap;
    return 1;
}

static unsigned long elineof(unsigned long p)
{
    if (p >= ecpos) ecln += nlcount(ecpos, p);
    else ecln -= nlcount(p, ecpos);
    ecpos = p;
    return ecln;
}

static int eins(unsigned long at, const unsigned char __far *s, unsigned long n)
{
    unsigned long done = 0, o;
    unsigned sseg, m;
    if (!n) return 1;
    if (!eroom(n)) { strcpy(emsg, "Out of memory"); return 0; }
    egap(at);
    sseg = FP_SEG(s) + (FP_OFF(s) >> 4);
    o = FP_OFF(s) & 15;
    while (done < n) {
        m = n - done > 0x7000UL ? 0x7000 : (unsigned)(n - done);
        _fmemcpy(LP(gs + done),
                 MK_FP(sseg + (unsigned)((o + done) >> 4), (unsigned)((o + done) & 15)), m);
        done += m;
    }
    gs += n;
    tlen += n;
    if (at < ecpos) { ecln += nlcount(at, at + n); ecpos += n; }
    emod = 1;
    return 1;
}

static void edel(unsigned long at, unsigned long n)
{
    if (at >= tlen) return;
    if (n > tlen - at) n = tlen - at;
    if (!n) return;
    if (at + n <= ecpos) { ecln -= nlcount(at, at + n); ecpos -= n; }
    else if (at < ecpos) { ecln -= nlcount(at, ecpos); ecpos = at; }
    egap(at);
    ge += n;
    tlen -= n;
    emod = 1;
}

static unsigned char lbuf[128];
static unsigned char hxb[368];

static unsigned long efindnl(unsigned long p)
{
    unsigned m;
    unsigned char __far *q;
    unsigned char __far *f;
    while (p < tlen) {
        m = tlen - p > 0x7000UL ? 0x7000 : (unsigned)(tlen - p);
        if (p < gs && p + m > gs) m = (unsigned)(gs - p);
        q = LP(p < gs ? p : p + (ge - gs));
        f = (unsigned char __far *)_fmemchr(q, '\n', m);
        if (f) return p + (unsigned)(f - q);
        p += m;
    }
    return tlen;
}

static unsigned long elstart(unsigned long p)
{
    unsigned m, i;
    unsigned char __far *q;
    while (p > 0) {
        m = p > 0x7000UL ? 0x7000 : (unsigned)p;
        if (p > gs && p - m < gs) m = (unsigned)(p - gs);
        q = LP((p - m) < gs ? (p - m) : (p - m) + (ge - gs));
        for (i = m; i > 0; i--)
            if (q[i - 1] == '\n') return p - m + i;
        p -= m;
    }
    return 0;
}

static unsigned long elend(unsigned long p)
{
    p = efindnl(p);
    if (p < tlen && p > 0 && GB(p - 1) == '\r') p--;
    return p;
}

static unsigned long enextl(unsigned long e)
{
    if (e < tlen && GB(e) == '\r' && e + 1 < tlen && GB(e + 1) == '\n') e++;
    if (e < tlen && GB(e) == '\n') e++;
    return e;
}

static unsigned ecolof(unsigned long p)
{
    unsigned long s = elstart(p);
    unsigned c = 0, m, k;
    while (s < p) {
        m = p - s > 128 ? 128 : (unsigned)(p - s);
        rdnear(lbuf, s, m);
        for (k = 0; k < m; k++) c = lbuf[k] == '\t' ? (c | 7) + 1 : c + 1;
        s += m;
    }
    return c;
}

static unsigned long eposat(unsigned long s, unsigned col)
{
    unsigned long e = elend(s);
    unsigned c = 0, n, m, k;
    while (s < e) {
        m = e - s > 128 ? 128 : (unsigned)(e - s);
        rdnear(lbuf, s, m);
        for (k = 0; k < m; k++) {
            n = lbuf[k] == '\t' ? (c | 7) + 1 : c + 1;
            if (n > col) return s + k;
            c = n;
        }
        s += m;
    }
    return s;
}

static void efixcrlf(void)
{
    if (!ehex && epos > 0 && epos < tlen && GB(epos) == '\n' && GB(epos - 1) == '\r') epos--;
}

static void eup(void)
{
    unsigned long s = elstart(epos);
    if (s) epos = eposat(elstart(s - 1), ewant);
}

static void edown(void)
{
    unsigned long e = elend(epos);
    if (e < tlen) epos = eposat(enextl(e), ewant);
}

static void eviewtext(void)
{
    unsigned long q, e;
    unsigned r, c;
    if (etop > tlen) etop = tlen;
    etop = elstart(etop);
    if (epos < etop) etop = elstart(epos);
    else {
        q = etop;
        for (r = 0; r < 23; r++) {
            e = elend(q);
            if (epos <= e || e >= tlen) break;
            q = enextl(e);
        }
        if (r >= 23) {
            etop = elstart(epos);
            for (r = 0; r < 22 && etop > 0; r++) etop = elstart(etop - 1);
        }
    }
    c = ecolof(epos);
    if (c < elcol) elcol = c;
    if (c >= elcol + 80) elcol = c - 79;
}

static void eselrange(unsigned long *a, unsigned long *b)
{
    *a = esa < epos ? esa : epos;
    *b = esa < epos ? epos : esa;
}

static void edrawtext(void)
{
    unsigned long p, e, q, q2, smin = 0, smax = 0;
    unsigned cc, n, r, i, k, m;
    unsigned short __far *v;
    unsigned char ch;
    int a, done = 0, stop;

    if (esel) eselrange(&smin, &smax);
    p = etop;
    ecx = 0; ecy = 1;
    for (r = 0; r < 23; r++) {
        v = vid + (r + 1) * 80; vdirty = 1;
        for (i = 0; i < 80; i++) v[i] = ((unsigned)col[A_TXT] << 8) | ' ';
        if (done) continue;
        e = elend(p);
        cc = 0;
        q = p;
        stop = 0;
        while (q < e && !stop) {
            m = e - q > 128 ? 128 : (unsigned)(e - q);
            rdnear(lbuf, q, m);
            for (k = 0; k < m; k++) {
                if (cc >= elcol + 80) { stop = 1; break; }
                q2 = q + k;
                if (q2 == epos) { ecx = cc - elcol; ecy = r + 1; }
                ch = lbuf[k];
                a = (esel && q2 >= smin && q2 < smax) ? A_CUR : A_TXT;
                n = ch == '\t' ? 8 - (cc & 7) : 1;
                if (ch == '\t') ch = ' ';
                while (n--) {
                    if (cc >= elcol && cc < elcol + 80) v[cc - elcol] = ((unsigned)col[a] << 8) | ch;
                    cc++;
                }
            }
            q += m;
        }
        if (!stop) {
            if (e == epos) { ecx = cc - elcol; ecy = r + 1; }

            if (esel && e < tlen && e >= smin && e < smax && cc >= elcol && cc < elcol + 80)
                v[cc - elcol] = ((unsigned)col[A_CUR] << 8) | ' ';
        }
        if (e >= tlen) done = 1;
        else p = enextl(e);
    }
}

static void eviewhex(void)
{
    if (epos < etop) etop = epos & ~15UL;
    if (epos >= etop + 368) etop = (epos & ~15UL) - 352;
    etop &= ~15UL;
}

static void edrawhex(void)
{
    static const char hx[] = "0123456789ABCDEF";
    unsigned long smin = 0, smax = 0, p, avail;
    unsigned r, i, n, hi, lo, at, a2, a, j;
    unsigned short __far *v;
    unsigned char b;

    if (esel) eselrange(&smin, &smax);
    avail = tlen > etop ? tlen - etop : 0;
    n = avail > 368 ? 368 : (unsigned)avail;
    rdnear(hxb, etop, n);
    at = (unsigned)col[A_TXT] << 8;
    a2 = (unsigned)col[A_CUR] << 8;
    for (r = 0; r < 23; r++) {
        v = vid + (r + 1) * 80; vdirty = 1;
        for (i = 0; i < 80; i++) v[i] = at | ' ';
        if (r * 16 > n) continue;
        p = etop + (unsigned long)r * 16;
        hi = (unsigned)(p >> 16);
        lo = (unsigned)p;
        v[0] = at | hx[(hi >> 12) & 15]; v[1] = at | hx[(hi >> 8) & 15];
        v[2] = at | hx[(hi >> 4) & 15];  v[3] = at | hx[hi & 15];
        v[4] = at | hx[(lo >> 12) & 15]; v[5] = at | hx[(lo >> 8) & 15];
        v[6] = at | hx[(lo >> 4) & 15];  v[7] = at | hx[lo & 15];
        for (i = 0; i < 16; i++) {
            j = r * 16 + i;
            if (j >= n) break;
            b = hxb[j];
            a = (esel && p + i >= smin && p + i < smax) ? a2 : at;
            v[9 + i * 3] = a | hx[b >> 4];
            v[10 + i * 3] = a | hx[b & 15];
            v[58 + i] = a | (b ? b : '.');
        }
    }
    r = (unsigned)((epos - etop) / 16);
    i = (unsigned)(epos & 15);
    ecy = r + 1;
    ecx = easc ? 58 + i : 9 + i * 3 + enib;
}

static void edraw(void)
{
    char t[100];
    const char *nm = strrchr(efn, '\\');
    nm = nm ? nm + 1 : efn;
    if (ehex) {
        eviewhex();
        edrawhex();
        fmt(t, " %-12s Ofs %08lX  %lu bytes %s HEX %s", nm, epos, tlen,
            emod ? "*" : " ", easc ? "ASCII" : "");
    } else {
        eviewtext();
        edrawtext();
        fmt(t, " %-12s Lin %-5lu Col %-4u %lu bytes %s %s", nm, elineof(epos), ecolof(epos) + 1,
            tlen, emod ? "*" : " ", eovr ? "OVR" : "INS");
    }
    vputsn(0, 0, A_KEYL, t, 80);
    if (emsg[0]) vputsn(79 - strlen(emsg), 0, A_KEYL, emsg, strlen(emsg));
    dibujar_teclas(editkeys);
    scur(ecx, ecy);
}

static long efind(unsigned long from, const char *s)
{
    unsigned n = strlen(s), m, j, i;
    unsigned long p = from, endp;
    int cu, cl, c;
    unsigned char __far *q;

    if (!n || n > tlen) return -1;
    cu = toupper((unsigned char)s[0]);
    cl = tolower((unsigned char)s[0]);
    endp = tlen - n + 1;
    while (p < endp) {
        m = endp - p > 0x7000UL ? 0x7000 : (unsigned)(endp - p);
        if (p < gs && p + m > gs) m = (unsigned)(gs - p);
        q = LP(p < gs ? p : p + (ge - gs));
        for (j = 0; j < m; j++) {
            c = q[j];
            if (c != cu && c != cl) continue;
            for (i = 1; i < n && toupper(GB(p + j + i)) == toupper((unsigned char)s[i]); i++) ;
            if (i == n) return (long)(p + j);
        }
        p += m;
    }
    return -1;
}

static void efindnext(void)
{
    long f;
    if (!sfind[0]) return;
    f = efind(epos, sfind);
    if (f < 0) { strcpy(emsg, "Not found"); return; }
    esa = (unsigned long)f;
    epos = (unsigned long)f + strlen(sfind);
    esel = 1;
    ewant = ecolof(epos);
}

static void ecursortop(void)
{
    int i;
    if (ehex) { etop = epos & ~15UL; etop = etop >= 48 ? etop - 48 : 0; return; }
    etop = elstart(epos);
    for (i = 0; i < 3 && etop > 0; i++) etop = elstart(etop - 1);
}

static void ereplace(void)
{
    long f;
    unsigned n, rn;
    unsigned long from, cnt = 0;
    int all = 0, k;

    if (!inputbox("Replace", "Find:", sfind, 40) || !sfind[0]) return;
    if (!inputbox("Replace", "Replace with:", srepl, 40)) return;
    n = strlen(sfind);
    rn = strlen(srepl);
    from = epos;
    for (;;) {
        f = efind(from, sfind);
        if (f < 0) break;
        esa = (unsigned long)f;
        epos = (unsigned long)f + n;
        esel = 1;
        if (!all) {
            ecursortop();
            edraw();
            k = askkey("Replace", "Replace this one?", "Y = yes   N = no   A = all   Esc = stop", "YNA");
            if (k == 27) break;
            if (k == 'N') { from = (unsigned long)f + 1; continue; }
            if (k == 'A') all = 1;
        }
        edel((unsigned long)f, n);
        if (!eins((unsigned long)f, (const unsigned char *)srepl, rn)) break;
        from = (unsigned long)f + rn;
        epos = from;
        cnt++;
    }
    esel = 0;
    ewant = ecolof(epos);
    fmt(emsg, "%lu replacements", cnt);
}

static int esave(void)
{
    int fd, ok;
    fd = open(efn, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE);
    if (fd < 0) { msgbox("Error", "Cannot save (read-only?)"); return 0; }
    ok = wrrange(fd, 0, tlen);
    close(fd);
    if (!ok) { msgbox("Error", "Write error (disk full?)"); return 0; }
    emod = 0;
    strcpy(emsg, "Saved");
    return 1;
}

static void eappend(void)
{
    char fn[90];
    unsigned long s, e;
    unsigned char c = '\n';
    int fd;
    long sz;

    s = elstart(epos);
    e = elend(epos);
    if (!inputbox("Append line to end of", "File:", lastadd, 78) || !lastadd[0]) return;
    absp(fn, edir, lastadd);
    fd = open(fn, O_RDWR | O_BINARY);
    if (fd < 0) fd = open(fn, O_RDWR | O_CREAT | O_BINARY, S_IREAD | S_IWRITE);
    if (fd < 0) { strcpy(emsg, "Cannot open file"); return; }
    sz = lseek(fd, 0L, SEEK_END);
    if (sz > 0) {
        lseek(fd, sz - 1, SEEK_SET);
        if (read(fd, &c, 1) == 1 && c == 0x1A) {
            sz--;
            c = '\n';
            if (sz > 0) { lseek(fd, sz - 1, SEEK_SET); read(fd, &c, 1); }
        }
        lseek(fd, sz, SEEK_SET);
        if (c != '\n') write(fd, "\r\n", 2);
    }
    if (e > s) wrrange(fd, s, e - s);
    write(fd, "\r\n", 2);
    close(fd);
    fmt(emsg, "Line added to %.36s", lastadd);
}

static void edelsel(void)
{
    unsigned long a, b;
    eselrange(&a, &b);
    edel(a, b - a);
    epos = a;
    esel = 0;
}

static void ecopy(void)
{
    unsigned long a, b;
    if (!esel) { strcpy(emsg, "Nothing selected"); return; }
    eselrange(&a, &b);
    if (clipset(a, b - a)) fmt(emsg, "Copied: %lu bytes", b - a);
    else strcpy(emsg, "Out of memory to copy");
}

static void epaste(void)
{
    if (!clipseg) { strcpy(emsg, "Clipboard empty"); return; }
    if (eins(epos, (unsigned char __far *)MK_FP(clipseg, 0), cliplen)) epos += cliplen;
    esel = 0;
}

static void ehelp(void)
{
    static const char *h[] = {
        "Arrows PgUp PgDn Home End    move",
        "Ctrl+Home / Ctrl+End         start / end of file",
        "Ctrl+Left / Ctrl+Right       previous / next word",
        "Shift + move                 select",
        "F5 copy   F6 paste           (what is selected with Shift)",
        "Ctrl+Ins Shift+Del Shift+Ins copy  cut  paste",
        "Ctrl+C calculator   Ctrl+P CD player",
        "Ctrl+Y or Ctrl+J             delete line",
        "Ctrl+I or F8                 append line to another file",
        "Ins                          insert / overwrite",
        "F2 save   F4 hex/text   Alt+F7 replace",
        "F7 find   Shift+F7 find next",
        "Esc or F10                   exit",
        "Hex: Tab switches hex/ASCII, Ins adds a byte, Del deletes",
        "The clipboard lasts until a program is run",
        0 };
    int i;
    box(9, 3, 62, 18, A_DLG, "Editor help");
    for (i = 0; h[i]; i++) vputsn(11, 5 + i, A_DLG, h[i], 58);
    cshape(0);
    getkey();
    cshape(1);
}

static int enavkey(unsigned k)
{
    switch (k) {
    case K_UP: case K_DOWN: case K_LEFT: case K_RIGHT: case K_PGUP: case K_PGDN:
    case K_HOME: case K_END: case K_CHOME: case K_CEND: case K_CPGUP: case K_CPGDN:
    case K_CLEFT: case K_CRIGHT:
        return 1;
    }
    return 0;
}

static void emovetext(unsigned k)
{
    int i;
    switch (k) {
    case K_LEFT:
        if (epos > 0) epos--;
        efixcrlf();
        break;
    case K_RIGHT:
        if (epos < tlen) {
            if (GB(epos) == '\r' && epos + 1 < tlen && GB(epos + 1) == '\n') epos += 2;
            else epos++;
        }
        break;
    case K_UP:   eup(); return;
    case K_DOWN: edown(); return;
    case K_PGUP: for (i = 0; i < 22; i++) eup(); return;
    case K_PGDN: for (i = 0; i < 22; i++) edown(); return;
    case K_HOME: epos = elstart(epos); break;
    case K_END:  epos = elend(epos); break;
    case K_CHOME: case K_CPGUP: epos = 0; break;
    case K_CEND: case K_CPGDN: epos = tlen; break;
    case K_CLEFT:
        while (epos > 0 && !isalnum(GB(epos - 1))) epos--;
        while (epos > 0 && isalnum(GB(epos - 1))) epos--;
        break;
    case K_CRIGHT:
        while (epos < tlen && isalnum(GB(epos))) epos++;
        while (epos < tlen && !isalnum(GB(epos))) epos++;
        efixcrlf();
        break;
    }
    ewant = ecolof(epos);
}

static void emovehex(unsigned k)
{
    enib = 0;
    switch (k) {
    case K_LEFT:  if (epos > 0) epos--; break;
    case K_RIGHT: if (epos < tlen) epos++; break;
    case K_UP:    if (epos >= 16) epos -= 16; break;
    case K_DOWN:  if (epos + 16 <= tlen) epos += 16; break;
    case K_PGUP:  epos = epos >= 368 ? epos - 368 : 0; break;
    case K_PGDN:  epos = tlen - epos > 368 ? epos + 368 : tlen; break;
    case K_HOME:  epos &= ~15UL; break;
    case K_END:   epos |= 15; if (epos > tlen) epos = tlen; break;
    case K_CHOME: case K_CPGUP: case K_CLEFT:  epos = 0; break;
    case K_CEND: case K_CPGDN: case K_CRIGHT: epos = tlen; break;
    }
}

static int hexdig(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    c = toupper(c);
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void editor0(const char *fn, const char *dir)
{
    int fd, sh, h, skipdraw = 0, hadmsg;
    long sz;
    unsigned k, c, paras, rd, m;
    unsigned long pos, need, s, e, n;
    unsigned char ch;
    char t[70];

    fd = open(fn, O_RDONLY | O_BINARY);
    if (fd < 0) { msgbox("Error", "Cannot open file"); return; }
    sz = lseek(fd, 0L, SEEK_END);
    need = (unsigned long)sz + 16384UL;
    if (need > 0xFFFF0UL) need = 0xFFFF0UL;
    if (need < (unsigned long)sz + 512UL) {
        close(fd);
        msgbox("Error", "File too big to edit (max 1 MB)");
        return;
    }
    paras = (unsigned)(need >> 4);
    if (_dos_allocmem(paras, &tseg)) {

        paras = tseg;

        if ((unsigned long)paras * 16UL > (unsigned long)sz + 1024UL + 32768UL) paras -= 2048;
        if ((unsigned long)paras * 16UL < (unsigned long)sz + 1024UL) {
            close(fd);
            fmt(t, "Out of memory: %lu KB free", (unsigned long)paras / 64);
            msgbox("Error", t);
            return;
        }
        if (_dos_allocmem(paras, &tseg)) { close(fd); msgbox("Error", "Out of memory"); return; }
    }
    tcap = (unsigned long)paras << 4;
    lseek(fd, 0L, SEEK_SET);
    pos = 0;
    while (pos < (unsigned long)sz) {
        m = (unsigned long)sz - pos > 0x7000UL ? 0x7000 : (unsigned)((unsigned long)sz - pos);
        _dos_read(fd, LP(pos), m, &rd);
        if (!rd) break;
        pos += rd;
    }
    close(fd);
    tlen = pos;
    gs = tlen;
    ge = tcap;
    epos = etop = esa = 0;
    elcol = ewant = 0;
    ecpos = 0; ecln = 1;
    esel = emod = ehex = enib = easc = eovr = 0;
    emsg[0] = 0;
    for (pos = 0, k = 0; pos < tlen && pos < 512; pos++) if (GB(pos) == 0) k++;
    ehex = k > 0;
    strcpy(efn, fn);
    strcpy(edir, dir);
    if (egoto > 1 && !ehex) {
        unsigned long l;
        for (l = 1; l < egoto && epos < tlen; l++) epos = enextl(elend(epos));
        ewant = 0;
        ecursortop();
    }
    egoto = 0;
    cshape(1);

    for (;;) {
        if (!_bios_keybrd(_KEYBRD_READY) && !skipdraw) edraw();
        skipdraw = 0;
        hadmsg = emsg[0];
        emsg[0] = 0;
        k = getkey();
        sh = *(unsigned char __far *)MK_FP(0x40, 0x17) & 3;
        if (sh) {

            c = k & 0xFF;
            if ((k >> 8) >= 0x47 && (k >> 8) <= 0x53 && ((c >= '0' && c <= '9') || c == '.')) k &= 0xFF00;
        }
        if (enavkey(k)) {
            if (sh) { if (!esel) { esa = epos; esel = 1; } }
            else esel = 0;
            {
                unsigned long p0 = epos, t0 = etop, a0 = esa;
                int s0 = esel, n0 = enib;
                unsigned c0 = elcol;
                if (ehex) emovehex(k); else emovetext(k);

                if (epos == p0 && etop == t0 && esa == a0 && esel == s0 && enib == n0 &&
                    elcol == c0 && !hadmsg) skipdraw = 1;
            }
            drainkey();
            continue;
        }
        switch (k) {
        case K_ESC:
        case K_F10:
            if (emod) {
                c = askkey("Editor", "Save changes?", "Y = yes   N = no   Esc = keep editing", "YN");
                if (c == 27) break;
                if (c == 'Y' && !esave()) break;
            }
            _dos_freemem(tseg);
            return;
        case K_F1: ehelp(); break;
        case K_F2: esave(); break;
        case K_F4:
            ehex ^= 1; enib = 0; easc = 0;
            efixcrlf();
            ewant = ecolof(epos);
            break;
        case K_F7:
            if (inputbox("Find", "Text:", sfind, 40)) efindnext();
            break;
        case K_SF7: efindnext(); break;
        case K_AF7: ereplace(); break;
        case K_F5: case K_CINS: ecopy(); break;
        case K_F6: epaste(); ewant = ecolof(epos); break;
        case K_INS:
            if (sh) { epaste(); ewant = ecolof(epos); }
            else if (ehex) { ch = 0; eins(epos, &ch, 1); enib = 0; }
            else eovr ^= 1;
            break;
        case K_DEL:
            if (sh) { ecopy(); if (esel) edelsel(); }
            else if (esel) edelsel();
            else if (epos >= tlen) ;
            else if (!ehex && GB(epos) == '\r' && epos + 1 < tlen && GB(epos + 1) == '\n') edel(epos, 2);
            else edel(epos, 1);
            enib = 0;
            ewant = ecolof(epos);
            break;
        case K_BS:
            if (esel) edelsel();
            else if (epos > 0) {
                if (!ehex && epos >= 2 && GB(epos - 1) == '\n' && GB(epos - 2) == '\r') { epos -= 2; edel(epos, 2); }
                else { epos--; edel(epos, 1); }
            }
            enib = 0;
            ewant = ecolof(epos);
            break;
        case K_CTRLY:
        case K_CTRLJ:
            if (ehex) break;
            s = elstart(epos);
            e = enextl(elend(epos));
            edel(s, e - s);
            epos = s;
            esel = 0;
            ewant = ecolof(epos);
            break;
        case K_CTRLI:
        case K_F8:
            if (!ehex) eappend();
            break;
        case K_ENTER:
            if (ehex) break;
            esel = 0;
            if (eins(epos, (const unsigned char *)"\r\n", 2)) epos += 2;
            ewant = 0;
            break;
        case K_TAB:
            if (ehex) { easc ^= 1; enib = 0; break; }
            esel = 0;
            ch = '\t';
            if (eins(epos, &ch, 1)) epos++;
            ewant = ecolof(epos);
            break;
        default:
            c = k & 0xFF;
            if (c < 32) break;
            esel = 0;
            ch = (unsigned char)c;
            if (ehex) {
                if (!easc) {
                    h = hexdig(c);
                    if (h < 0) break;
                    if (epos == tlen) { ch = 0; if (!eins(epos, &ch, 1)) break; }
                    if (enib) SB(epos, (unsigned char)((GB(epos) & 0xF0) | h));
                    else SB(epos, (unsigned char)((GB(epos) & 0x0F) | (h << 4)));
                    emod = 1;
                    if (enib) { enib = 0; epos++; } else enib = 1;
                } else {
                    if (epos == tlen) { if (!eins(epos, &ch, 1)) break; }
                    else { SB(epos, ch); emod = 1; }
                    epos++;
                }
            } else {
                n = elend(epos);
                if (eovr && epos < n) { SB(epos, ch); emod = 1; epos++; }
                else if (eins(epos, &ch, 1)) epos++;
                ewant = ecolof(epos);
            }
            break;
        }
    }
}

static void editor(const char *fn, const char *dir)
{
    editor0(fn, dir);
}

typedef struct {
    unsigned long line;
    char path[79];
    char text[45];
} RES;

#define MAXRES 400
static RES __far *res;
static unsigned nres, maxres, resseg;
static char fmask[41] = "*.*", ftext[41], fneedle[41];
static int fsub = 1, fstop;
static unsigned fnl, fll;
static unsigned long fnfiles;
static char fln[256];
static char *fbuf;
static unsigned char upt[256];

static void addres(const char *path, unsigned long line, const char *text)
{
    RES __far *r;
    if (nres >= maxres) { fstop = 1; return; }
    r = res + nres;
    nres++;
    r->line = line;
    _fstrncpy(r->path, path, 78);
    r->path[78] = 0;
    _fstrncpy(r->text, text, 44);
    r->text[44] = 0;
}

static int cifind(void)
{
    unsigned i, j, last;
    unsigned char c0 = (unsigned char)fneedle[0];
    if (fll < fnl) return 0;
    last = fll - fnl;
    for (i = 0; i <= last; i++) {
        if (upt[(unsigned char)fln[i]] != c0) continue;
        for (j = 1; j < fnl && upt[(unsigned char)fln[i + j]] == (unsigned char)fneedle[j]; j++) ;
        if (j == fnl) return 1;
    }
    return 0;
}

static int fline(const char *path, unsigned long ln)
{
    char sn[45];
    unsigned i = 0, j = 0;
    if (!cifind()) return 0;
    while (i < fll && (fln[i] == ' ' || fln[i] == '\t')) i++;
    while (i < fll && j < 44) { sn[j++] = fln[i] < 32 ? ' ' : fln[i]; i++; }
    sn[j] = 0;
    addres(path, ln, sn);
    return 1;
}

static void fgrep(const char *path)
{
    int fd, n, i, hits = 0;
    unsigned long ln = 1;
    unsigned char c;

    fd = open(path, O_RDONLY | O_BINARY);
    if (fd < 0) return;
    n = read(fd, fbuf, 4096);
    for (i = 0; i < n && i < 512; i++)
        if (!fbuf[i]) { close(fd); return; }
    fll = 0;
    while (n > 0 && hits < 50 && !fstop) {
        for (i = 0; i < n; i++) {
            c = (unsigned char)fbuf[i];
            if (c == '\n') {
                if (fline(path, ln) && ++hits >= 50) break;
                ln++;
                fll = 0;
            } else if (c != '\r' && fll < 255) fln[fll++] = (char)c;
        }
        if (hits >= 50) break;
        if (escpressed()) { fstop = 2; break; }
        n = read(fd, fbuf, 4096);
    }
    if (n <= 0 && fll && hits < 50 && !fstop) fline(path, ln);
    close(fd);
}

static char ftmp[60];
static char fdas[11], fdbs[11], fsgs[11], fsls[11];
static unsigned fda, fdb;
static unsigned long fsg, fsl;
static int ffilt(const struct find_t *ft);

static void fsrch(int ls)
{
    struct find_t ft;
    unsigned rc;

    if (ls > 0 && sp[ls - 1] != '\\') sp[ls++] = '\\';
    strcpy(sp + ls, "*.*");
    rc = _dos_findfirst(sp, ATTR_ALL, &ft);
    while (!rc && !fstop) {
        if (ft.attrib & _A_SUBDIR) {
            if (ft.name[0] != '.' && ls + 14 < PMAX) {
                strcpy(sp + ls, ft.name);
                if (!ftext[0] && !fda && !fdb && !fsg && !fsl && maskmatch(fmask, ft.name)) addres(sp, 0, "<DIR>");
                if (fsub) fsrch(strlen(sp));
            }
        } else if (maskmatch(fmask, ft.name) && ffilt(&ft) && ls + 14 < PMAX) {
            strcpy(sp + ls, ft.name);
            strlwr(sp + ls);
            fnfiles++;
            vputsn(12, 11, A_DLG, sp, 56);
            fmt(ftmp, "Files: %lu   Found: %u", fnfiles, nres);
            vputsn(12, 12, A_DLG, ftmp, 56);
            vbflushq();
            if (!ftext[0]) addres(sp, 0, "");
            else fgrep(sp);
            if (escpressed()) fstop = 2;
        }
        rc = _dos_findnext(&ft);
    }
}

static const char *reskeys[10] = { "","","View","Edit","","","","","","Quit" };

static void showresults(void)
{
    int cur = 0, top = 0, i, go = -1, full = 1;
    unsigned k;
    char b[100], path[80], txt[46], dir[80], nm[13];
    RES __far *r;

    cshape(0);
    for (;;) {
        if (full) {
            drawall();
            cshape(0);
            box(1, 1, 78, 22, A_DLG, "Found");
            full = 0;
        }
        if (!_bios_keybrd(_KEYBRD_READY)) {
            fmt(b, " %-5d of %-5u ", cur + 1, nres);
            vputsn(32, 1, A_DLG, b, 16);
            for (i = 0; i < 20; i++) {
                if (top + i < (int)nres) {
                    r = res + top + i;
                    _fstrcpy(path, r->path);
                    _fstrcpy(txt, r->text);
                    if (r->line) fmt(b, "%s:%lu  %s", path, r->line, txt);
                    else fmt(b, "%s  %s", path, txt);
                    vputsn(2, 2 + i, top + i == cur ? A_SELD : A_DLG, b, 76);
                } else vputsn(2, 2 + i, A_DLG, "", 76);
            }
            dibujar_teclas(reskeys);
        }
        k = getkey();
        if (k == K_ESC || k == K_F10) break;
        switch (k) {
        case K_UP:   if (cur > 0) cur--; drainkey(); break;
        case K_DOWN: if (cur < (int)nres - 1) cur++; drainkey(); break;
        case K_PGUP: cur -= 19; if (cur < 0) cur = 0; drainkey(); break;
        case K_PGDN: cur += 19; if (cur >= (int)nres) cur = nres - 1; drainkey(); break;
        case K_HOME: cur = 0; break;
        case K_END:  cur = nres - 1; break;
        case K_ENTER: go = cur; break;
        case K_F3:
        case K_F4:
            r = res + cur;
            if (r->text[0] == '<') break;
            _fstrcpy(path, r->path);
            if (k == K_F3) viewer(path);
            else {
                strcpy(dir, path);
                stripdir(dir, nm);
                egoto = r->line;
                if (ftext[0]) strcpy(sfind, ftext);
                editor(path, dir);
            }
            full = 1;
            break;
        }
        if (go >= 0) break;
        if (cur < top) top = cur;
        if (cur >= top + 20) top = cur - 19;
    }
    cshape(1);
    recargar(activo ^ 1);
    if (go >= 0) {
        r = res + go;
        _fstrcpy(path, r->path);
        strcpy(dir, path);
        stripdir(dir, nm);
        chpanel(&paneles[activo], dir, nm);
    } else recargar(activo);
}

static unsigned parsedate(const char *p)
{
    unsigned v[3];
    int n = 0, in = 0;
    v[0] = v[1] = v[2] = 0;
    for (; *p; p++) {
        if (*p >= '0' && *p <= '9') {
            if (n > 2) return 0;
            v[n] = v[n] * 10 + (unsigned)(*p - '0');
            in = 1;
        } else if (in) { n++; in = 0; }
    }
    if (in) n++;
    if (n != 3 || !v[0] || v[0] > 31 || !v[1] || v[1] > 12) return 0;
    if (v[2] < 80) v[2] += 2000;
    else if (v[2] < 100) v[2] += 1900;
    if (v[2] < 1980 || v[2] > 2107) return 0;
    return ((v[2] - 1980) << 9) | (v[1] << 5) | v[0];
}

static unsigned long parsenum(const char *p)
{
    unsigned long v = 0;
    for (; *p; p++) if (*p >= '0' && *p <= '9') v = v * 10 + (unsigned)(*p - '0');
    return v;
}

static int ffilt(const struct find_t *ft)
{
    if (fda && ft->wr_date < fda) return 0;
    if (fdb && ft->wr_date > fdb) return 0;
    if (fsg && ft->size <= fsg) return 0;
    if (fsl && ft->size >= fsl) return 0;
    return 1;
}

static int findform(void)
{
    static const char *lab[6] = { "Name or mask", "Contains (text)", "Date from",
                                  "Date to", "More than (bytes)", "Less than (bytes)" };
    static const int fw[6] = { 38, 38, 12, 12, 12, 12 };
    static const int fm[6] = { 40, 40, 10, 10, 10, 10 };
    static const int fr[6] = { 2, 4, 6, 7, 8, 9 };
    char *fb[6];
    int x = 8, y = 4, w = 64, h = 16, f = 0, c, l, i, da = A_DLG;
    unsigned k;
    char *b;
    fb[0] = fmask; fb[1] = ftext; fb[2] = fdas; fb[3] = fdbs; fb[4] = fsgs; fb[5] = fsls;
    cshape(0);
    for (;;) {
        box(x, y, w, h, da, "Find files");
        grp(x + 1, y + 5, w - 2, 6, "Limits");
        vput(x, y + 12, da, 0xC7); hline(x + 1, y + 12, w - 2, da, 0xC4); vput(x + w - 1, y + 12, da, 0xB6);
        for (i = 0; i < 6; i++) {
            l = strlen(fb[i]);
            vputsn(x + 2, y + fr[i], da, lab[i], 18);
            vput(x + 21, y + fr[i], da, '[');
            if (col[A_DLG] == 0x3F) {
                int n = l > fw[i] ? fw[i] : l;
                vputsn(x + 22, y + fr[i], i == f ? A_TXT : da, fb[i] + (l - n), n);
                hline(x + 22 + n, y + fr[i], fw[i] - n, i == f ? A_TXT : da, 0xFA);
            } else vputsn(x + 22, y + fr[i], A_INP, fb[i] + (l > fw[i] ? l - fw[i] : 0), fw[i]);
            vput(x + 22 + fw[i], y + fr[i], da, ']');
        }
        vputsn(x + 36, y + 6, da, "dd/mm/yyyy", 12);
        vputsn(x + 36, y + 7, da, "dd/mm/yyyy", 12);
        vputsn(x + 2, y + 11, f == 6 ? A_SELD : da,
               fsub ? "[x] Search subdirectories" : "[ ] Search subdirectories", 28);
        button(x + 16, y + 13, "   Find   ", f == 7);
        button(x + 34, y + 13, " Cancel ", f == 8);
        if (f < 6) {
            l = strlen(fb[f]);
            scur(x + 22 + (l > fw[f] ? fw[f] : l), y + fr[f]);
            cshape(1);
        } else cshape(0);
        k = getkey();
        c = k & 0xFF;
        if (k == K_ESC) { cshape(1); gat = A_DLG; gyl = A_YEL; return 0; }
        if (k == K_DOWN || c == 9) f = (f + 1) % 9;
        else if (k == K_UP || k == 0x0F00) f = (f + 8) % 9;
        else if (k == K_ENTER || c == 13) {
            if (f == 8) { cshape(1); gat = A_DLG; gyl = A_YEL; return 0; }
            if (f == 6) fsub = !fsub;
            else break;
        } else if (f == 6 && c == ' ') fsub = !fsub;
        else if (f < 6) {
            b = fb[f];
            l = strlen(b);
            if (c == 8) { if (l) b[l - 1] = 0; }
            else if (c >= 32 && l < fm[f]) { b[l] = (char)c; b[l + 1] = 0; }
        }
    }
    cshape(1);
    gat = A_DLG; gyl = A_YEL;
    return 1;
}

static void dofind(void)
{
    char t[60];
    unsigned paras, i;

    if (!findform()) return;
    if (!fmask[0]) strcpy(fmask, "*.*");
    fda = parsedate(fdas); fdb = parsedate(fdbs);
    fsg = parsenum(fsgs); fsl = parsenum(fsls);

    fbuf = (char *)malloc(4096);
    if (!fbuf) { msgbox("Error", "Out of memory"); return; }
    maxres = MAXRES;
    for (;;) {
        paras = (unsigned)(((unsigned long)maxres * sizeof(RES) + 15) >> 4);
        resseg = allochigh(paras);
        if (resseg) break;
        maxres >>= 1;
        if (maxres < 8) { free(fbuf); msgbox("Error", "Out of memory"); return; }
    }
    res = (RES __far *)MK_FP(resseg, 0);
    nres = 0; fstop = 0; fnfiles = 0;
    for (i = 0; i < 256; i++) upt[i] = (unsigned char)toupper(i);
    fnl = strlen(ftext);
    for (i = 0; i < fnl; i++) fneedle[i] = (char)upt[(unsigned char)ftext[i]];
    fneedle[fnl] = 0;

    box(10, 9, 60, 6, A_DLG, "Searching");
    fmt(t, "%s  %s%s", fmask, ftext[0] ? "text: " : "", ftext);
    vputsn(12, 10, A_DLG, t, 56);
    vputsn(12, 13, A_DLG, "Esc = cancel", 56);
    vbflushq();
    cshape(0);
    strcpy(sp, paneles[activo].path);
    fsrch(strlen(sp));
    free(fbuf);
    cshape(1);

    if (!nres) msgbox("Find", fstop == 2 ? "Search cancelled" : "Nothing found");
    else {
        if (fstop == 1) {
            fmt(t, "Too many results: showing the first %u", nres);
            msgbox("Find", t);
        }
        showresults();
    }
    _dos_freemem(resseg);
}

#pragma pack(1)
typedef struct {
    unsigned char len, unit, cmd;
    unsigned status;
    unsigned char res[8];
    unsigned char media;
    unsigned long addr;
    unsigned long num;
    unsigned long vol;
} CDREQ;
#pragma pack()

static unsigned cddrv;
static int cdfirst, cdlast, cdsel, cdbin, cdvol = 200, cdntr;
static unsigned long cdend;
static unsigned long *cdts;
static unsigned char *cdtc;

static unsigned cdreq(CDREQ *rq)
{
    union REGS r;
    struct SREGS sr;
    segread(&sr);
    sr.es = sr.ds;
    r.x.ax = 0x1510;
    r.x.cx = cddrv;
    r.x.bx = (unsigned)rq;
    int86x(0x2F, &r, &r, &sr);
    return rq->status;
}

static unsigned cdctl(int out, unsigned char *cb, unsigned n)
{
    CDREQ rq;
    memset(&rq, 0, sizeof rq);
    rq.len = 26;
    rq.cmd = out ? 12 : 3;
    rq.addr = (unsigned long)(void __far *)cb;
    rq.num = n;
    return cdreq(&rq);
}

static void cdsimple(int cmd)
{
    CDREQ rq;
    memset(&rq, 0, sizeof rq);
    rq.len = 13;
    rq.cmd = (unsigned char)cmd;
    cdreq(&rq);
}

static long hsg(const unsigned char *a)
{
    return ((long)a[2] * 60 + a[1]) * 75 + a[0] - 150;
}

static int cdaudio(int t)
{
    return !(cdtc[t] & 0x40);
}

static int cdtoc(void)
{
    unsigned char cb[8];
    int t;
    cb[0] = 10;
    if (cdctl(0, cb, 7) & 0x8000) return 0;
    cdfirst = cb[1];
    cdlast = cb[2];
    if (cdfirst < 1 || cdlast > 99 || cdlast < cdfirst) return 0;
    cdend = hsg(cb + 3);
    for (t = cdfirst; t <= cdlast; t++) {
        cb[0] = 11;
        cb[1] = (unsigned char)t;
        if (cdctl(0, cb, 7) & 0x8000) return 0;
        cdts[t] = hsg(cb + 2);
        cdtc[t] = cb[6];
    }
    return cdlast - cdfirst + 1;
}

static void cdplay(int t)
{
    CDREQ rq;
    memset(&rq, 0, sizeof rq);
    rq.len = 22;
    rq.cmd = 132;
    rq.media = 0;
    rq.addr = cdts[t];
    rq.num = cdend - cdts[t];
    cdreq(&rq);
}

static void cdsetvol(void)
{
    unsigned char cb[9];
    cb[0] = 3;
    cb[1] = 0; cb[2] = (unsigned char)cdvol;
    cb[3] = 1; cb[4] = (unsigned char)cdvol;
    cb[5] = 2; cb[6] = 0;
    cb[7] = 3; cb[8] = 0;
    cdctl(1, cb, 9);
}

static int cdstep(int d)
{
    int t = cdsel, n = cdntr;
    while (n--) {
        t += d;
        if (t > cdlast) t = cdfirst;
        if (t < cdfirst) t = cdlast;
        if (cdaudio(t)) return t;
    }
    return cdsel;
}

static int bcdok(unsigned char b)
{
    return (b >> 4) < 10 && (b & 15) < 10;
}

static int cdval(unsigned char b)
{
    if (!bcdok(b)) { cdbin = 1; return b; }
    return cdbin ? b : (b >> 4) * 10 + (b & 15);
}

static int cdtrack(unsigned char b)
{

    int bin = b, bcd = bcdok(b) ? (b >> 4) * 10 + (b & 15) : -1;
    int vb = bin >= cdfirst && bin <= cdlast, vd = bcd >= cdfirst && bcd <= cdlast;
    if (vb && vd && bin != bcd)
        return abs(bin - cdsel) <= abs(bcd - cdsel) ? bin : bcd;
    if (vb) return bin;
    if (vd) return bcd;
    return bin;
}

static unsigned cdkey(void)
{
    unsigned __far *tick = (unsigned __far *)MK_FP(0x40, 0x6C);
    unsigned last = *tick;
    vbflush();
    while (!_bios_keybrd(_KEYBRD_READY))
        if (*tick - last >= 18) return 0;
    return normkey(_bios_keybrd(_KEYBRD_READ));
}

#define BF "\xDB"
#define BU "\xDF"
#define BD "\xDC"
static void cdbig(int x, int y, int d, int a)
{
    static const char *sg[10][3] = {
        { BF BU BF, BF " " BF, BF BD BF },
        { " " BD BF, "  " BF, "  " BF },
        { BU BU BF, " " BD BU, BF BD BD },
        { BU BU BF, " " BU BF, BD BD BF },
        { BF " " BF, BF BD BF, "  " BF },
        { BF BU BU, BU BU BF, BD BD BF },
        { BF BU BU, BF BU BF, BF BD BF },
        { BU BU BF, "  " BF, "  " BF },
        { BF BU BF, BF BU BF, BF BD BF },
        { BF BU BF, BU BU BF, BD BD BF } };
    vputsn(x, y, a, sg[d][0], 3);
    vputsn(x, y + 1, a, sg[d][1], 3);
    vputsn(x, y + 2, a, sg[d][2], 3);
}

static void cdbtn(int x, int y, const char *g, int focus)
{
    char b[8];
    int l = strlen(g), w = (l & 1) ? 5 : 6, p = (w - l) / 2, i;
    for (i = 0; i < w; i++) b[i] = ' ';
    b[w] = 0;
    memcpy(b + p, g, l);
    buttonx(x, y, b, focus, A_DLG);
}

static void cdcap(int x, int y, const char *g)
{
    char b[8];
    int l = strlen(g), p = (7 - l) / 2, i;
    for (i = 0; i < 7; i++) b[i] = ' ';
    b[7] = 0;
    memcpy(b + p, g, l);
    vputsn(x, y, A_DLG, b, 7);
}

static void cdplayer(void)
{
    int x = 13, y = 2, w = 54, h = 18, r, c, i, n;
    int lx, blink = 0, dg, mm;
    int playing, paused, err, trk = 0, mn = 0, sc = 0, done = 0;
    int hold = 0, ix = 15, iw = 50, tl, sym;
    const char *lab;
    unsigned short *sv;
    unsigned k, st, cx, dx;
    unsigned char cb[12];
    union REGS rg;
    char t[60], tt[12], bar[24];
    unsigned long tot;

    if (incd) return;
    incd = 1;
    rg.h.ah = 3; rg.h.bh = 0;
    int86(0x10, &rg, &rg);
    cx = rg.x.cx; dx = rg.x.dx;
    sv = popbuf;
    cdts = cdts_s;
    cdtc = cdtc_s;
    for (r = 0; r <= h; r++)
        for (c = 0; c < w + 2; c++) sv[r * (w + 2) + c] = vid[(y + r) * 80 + x + c];
    cshape(0);
    box(x, y, w, h, A_DLG, "CD Player");

    rg.x.ax = 0x1500; rg.x.bx = 0;
    int86(0x2F, &rg, &rg);
    if (rg.x.bx == 0) {
        vputsn(x + 2, y + 1, A_DLG, "MSCDEX is not loaded (CD driver).", w - 4);
        vputsn(x + 2, y + 3, A_DLG, "Load MSCDEX or SHSUCDX and try again.", w - 4);
        vputsn(x + 2, y + 7, A_DLG, "Press a key", w - 4);
        do k = cdkey(); while (!k);
        done = 1;
    } else {
        cddrv = rg.x.cx;
        cdntr = 0;
        cdsel = 0;
        cb[0] = 4;
        if (!(cdctl(0, cb, 9) & 0x8000)) cdvol = cb[2];
    }

    while (!done) {
        if (!cdntr) {
            cdntr = cdtoc();
            if (cdntr) {
                for (i = cdfirst; i <= cdlast; i++) if (cdaudio(i)) break;
                cdsel = i > cdlast ? cdfirst : i;
            }
        }
        cb[0] = 15;
        st = cdctl(0, cb, 11);
        err = (st & 0x8000) != 0;
        playing = !err && (st & 0x200) != 0;
        paused = !err && !playing && (cb[1] & 1);
        if (cdntr && (playing || paused)) {
            cb[0] = 12;
            if (!(cdctl(0, cb, 11) & 0x8000)) {
                trk = cdtrack(cb[2]);
                mn = cdval(cb[4]);
                sc = cdval(cb[5]);
                if (hold) hold--;
                else if (trk >= cdfirst && trk <= cdlast) cdsel = trk;
            }
        }
        blink ^= 1;
        lx = ix + 3;

        for (r = 2; r <= 9; r++) hline(ix, y + r - 1, iw, A_LCD, ' ');
        vput(ix, y + 1, A_LCDB, 0xDA); hline(ix + 1, y + 1, iw - 2, A_LCDB, 0xC4); vput(ix + iw - 1, y + 1, A_LCDB, 0xBF);
        for (r = 3; r <= 8; r++) { vput(ix, y + r - 1, A_LCDB, 0xB3); vput(ix + iw - 1, y + r - 1, A_LCDB, 0xB3); }
        vput(ix, y + 8, A_LCDB, 0xC0); hline(ix + 1, y + 8, iw - 2, A_LCDB, 0xC4); vput(ix + iw - 1, y + 8, A_LCDB, 0xD9);
        vputsn(x + 2, y + 9, A_DLG, "", w - 4);
        if (!cdntr) {
            vputsn(lx + 8, y + 3, A_LCD, err ? "NO DISC" : "NOT AUDIO", 14);
            vputsn(lx + 8, y + 5, A_LCDD, "Insert an audio CD", 24);
            vputsn(x + 2, y + 10, A_DLG, "", w - 4);
            for (r = 12; r <= 14; r++) vputsn(x + 2, y + r - 1, A_DLG, "", w - 4);
        } else {
            tot = cdend / 75;
            tl = (int)((cdsel < cdlast ? cdts[cdsel + 1] : cdend) - cdts[cdsel]) / 75;
            vputsn(lx, y + 2, A_LCDD, "TRACK", 5);
            vputsn(lx + 9, y + 2, A_LCDD, "TIME", 6);
            vputsn(lx + 30, y + 2, A_LCDD, "STATUS", 6);
            cdbig(lx, y + 3, cdsel / 10 % 10, A_LCD);
            cdbig(lx + 4, y + 3, cdsel % 10, A_LCD);
            mm = (playing || paused) ? mn : 0;
            if (mm > 99) mm = 99;
            dg = (playing || (paused && blink)) ? A_LCD : A_LCDD;
            cdbig(lx + 9, y + 3, mm / 10, dg);
            cdbig(lx + 13, y + 3, mm % 10, dg);
            vput(lx + 17, y + 3, dg, 0xFE);
            vput(lx + 17, y + 5, dg, 0xFE);
            cdbig(lx + 19, y + 3, ((playing || paused) ? sc : 0) / 10 % 10, dg);
            cdbig(lx + 23, y + 3, ((playing || paused) ? sc : 0) % 10, dg);
            fmt(t, "%c %s", playing ? 0x10 : paused ? 0xBA : 0xFE,
                playing ? "PLAYING" : paused ? "PAUSED" : "STOPPED");
            vputsn(lx + 30, y + 3, A_LCD, t, 15);
            fmt(t, "Track %d of %d", cdsel, cdlast);
            vputsn(lx + 30, y + 4, A_LCDD, t, 15);
            fmt(t, "Disc %d:%02d", (int)(tot / 60), (int)(tot % 60));
            vputsn(lx + 30, y + 5, A_LCDD, t, 15);

            n = 0;
            if ((playing || paused) && tl > 0) n = (mn * 60 + sc) * 44 / tl;
            if (n > 44) n = 44;
            for (i = 0; i < 44; i++) vput(lx + i, y + 7, i < n ? A_LCD : A_LCDD, i < n ? 0xDB : 0xB0);

            n = cdvol * 30 / 255;
            vputsn(x + 2, y + 10, A_DLG, " Volume", 8);
            for (i = 0; i < 30; i++) vput(x + 10 + i, y + 10, A_DLG, i < n ? 0xDB : 0xB0);
            fmt(t, " %3d%%", cdvol * 100 / 255);
            vputsn(x + 40, y + 10, A_DLG, t, w - 42);

            for (i = 0; i < 32; i++) {
                int tn = i + 1, cx0 = x + 3 + (i % 16) * 3, cy0 = y + 12 + i / 16;
                if (tn >= cdfirst && tn <= cdlast) {
                    if (cdaudio(tn)) fmt(t, " %02d", tn); else strcpy(t, " --");
                    vputsn(cx0, cy0, tn == cdsel ? A_SELD : A_DLG, t, 3);
                } else vputsn(cx0, cy0, A_DLG, "", 3);
            }
        }

        vputsn(x + 2, y + 11, A_DLG, "", w - 4);
        for (r = 15; r <= 17; r++) vputsn(x + 2, y + r - 1, A_DLG, "", w - 4);
        cdbtn(x + 3, y + 15, "\x11\x11", 0);
        cdbtn(x + 11, y + 15, "\x10", playing);
        cdbtn(x + 19, y + 15, "\xFE\xFE", paused);
        cdbtn(x + 27, y + 15, "\xFE", cdntr && !playing && !paused);
        cdbtn(x + 35, y + 15, "\x10\x10", 0);
        cdbtn(x + 43, y + 15, "\x1E", 0);

        k = cdkey();
        if (!k) continue;
        c = (k & 0xFF) ? toupper(k & 0xFF) : 0;
        if (k == K_ESC) done = 1;
        else if (c == ' ' || c == 'P') {
            if (playing) cdsimple(133);
            else if (paused) cdsimple(136);
            else if (cdntr) cdplay(cdsel);
        } else if (k == K_ENTER) {
            if (playing || paused) { cdsimple(133); cdsimple(133); }
            else if (cdntr) cdplay(cdsel);
        }
        else if (k == K_LEFT || k == K_RIGHT || k == K_PGUP || k == K_PGDN) {
            if (cdntr) {
                cdsel = cdstep((k == K_RIGHT || k == K_PGDN) ? 1 : -1);
                if (playing || paused) { cdsimple(133); cdsimple(133); cdplay(cdsel); hold = 2; }
            }
        } else if (c >= '1' && c <= '9') {
            if (cdntr && c - '0' >= cdfirst && c - '0' <= cdlast && cdaudio(c - '0')) {
                cdsel = c - '0';
                cdsimple(133); cdsimple(133); cdplay(cdsel); hold = 2;
            }
        } else if (k == K_UP || k == K_DOWN || c == '+' || c == '-' || c == '=') {
            cdvol += (k == K_UP || c == '+' || c == '=') ? 16 : -16;
            if (cdvol > 255) cdvol = 255;
            if (cdvol < 0) cdvol = 0;
            cdsetvol();
        } else if (c == 'E') {
            cb[0] = 0; cdctl(1, cb, 1);
            cdntr = 0;
        } else if (c == 'C') {
            cb[0] = 5; cdctl(1, cb, 1);
            cdntr = 0;
        }
    }

    vdirty = 1;
    for (r = 0; r <= h; r++)
        for (c = 0; c < w + 2; c++) vid[(y + r) * 80 + x + c] = sv[r * (w + 2) + c];
    vbflush();
    rg.h.ah = 1; rg.x.cx = cx;
    int86(0x10, &rg, &rg);
    rg.h.ah = 2; rg.h.bh = 0; rg.x.dx = dx;
    int86(0x10, &rg, &rg);
    incd = 0;
}

#define PGMAX 100
#define PGLEN 72

static void waitds(int n)
{
    volatile unsigned __far *tick = (volatile unsigned __far *)MK_FP(0x40, 0x6C);
    unsigned last = *tick;
    unsigned t = (unsigned)(n * 18 / 10);
    while ((unsigned)(*tick - last) < t) { }
}

static void cdrefresh(void)
{
    union REGS rg;
    unsigned char cb[8];
    unsigned first;
    int nd, i, r;

    rg.x.ax = 0x1500; rg.x.bx = 0;
    int86(0x2F, &rg, &rg);
    if (!rg.x.bx) return;
    nd = rg.x.bx;
    first = rg.x.cx;
    waitds(8);
    for (r = 0; r < 3; r++) {
        for (i = 0; i < nd; i++) {
            cddrv = first + i;
            cb[0] = 2; cdctl(1, cb, 1);
            cb[0] = 9; cb[1] = 0; cdctl(0, cb, 2);
        }
        waitds(5);
    }
}

static void pgrun(const char *args, char *tmp)
{
    char c[200];
    mkpath(tmp, extdir[0] ? extdir : ".", "NCPGUS.TMP");
    mkpath(c, extdir, "PGUSINIT.EXE");
    if (!extdir[0] || !exists(c)) strcpy(c, "PGUSINIT.EXE");
    strcat(c, " ");
    strcat(c, args);
    strcat(c, " > ");
    strcat(c, tmp);
    _nheapshrink();
    system(c);
    vdirty = 1;
    vbflush();
    cshape(0);
}

static void pgcdlist(void)
{
    char (*ln)[PGLEN], tmp[100], b[PGLEN + 8], *q;
    int *num, n = 0, i, c, top = 0, cur = 0, rows = 17, go = -1, len;
    unsigned k;
    long v;
    int fd;
    char *buf;

    ln = (char (*)[PGLEN])malloc(PGMAX * PGLEN);
    num = (int *)malloc(PGMAX * sizeof(int));
    buf = (char *)malloc(4096);
    if (!ln || !num || !buf) { free(ln); free(num); free(buf); msgbox("Error", "Out of memory"); return; }
    pgrun("/cdlist", tmp);
    fd = open(tmp, O_RDONLY | O_BINARY);
    len = 0;
    if (fd >= 0) { len = read(fd, buf, 4095); close(fd); if (len < 0) len = 0; }
    remove(tmp);
    buf[len] = 0;
    q = buf;
    while (*q && n < PGMAX) {
        i = 0;
        while (*q && *q != '\n') {
            c = (unsigned char)*q++;
            if (c == '\t') c = ' ';
            if (c >= 32 && i < PGLEN - 1) ln[n][i++] = (char)c;
        }
        if (*q) q++;
        while (i && ln[n][i - 1] == ' ') i--;
        ln[n][i] = 0;
        if (!i) continue;

        b[0] = 0;
        i = 0;
        while (ln[n][i] == ' ' || ln[n][i] == '[' || ln[n][i] == '#') i++;
        num[n] = -1;
        if (ln[n][i] >= '0' && ln[n][i] <= '9') {
            v = 0;
            while (ln[n][i] >= '0' && ln[n][i] <= '9' && v < 9999) v = v * 10 + ln[n][i++] - '0';
            if (!isalpha((unsigned char)ln[n][i])) num[n] = (int)v;
        }
        n++;
    }
    free(buf);
    if (!n) {
        msgbox("PicoGUS", "PGUSINIT /cdlist returned no list");
        free(ln); free(num);
        return;
    }
    for (cur = 0; cur < n && num[cur] < 0; cur++) ;
    if (cur >= n) cur = 0;
    for (;;) {
        box(3, 1, 74, rows + 5, A_DLG, "PicoGUS CD-Rom List");
        for (i = 0; i < rows; i++) {
            if (top + i < n) {
                fmt(b, " %s", ln[top + i]);
                vputsn(4, 3 + i, top + i == cur ? A_SELD : A_DLG, b, 72);
            } else vputsn(4, 3 + i, A_DLG, "", 72);
        }
        vputsn(4, rows + 4, A_DLG, " Enter = load CD   Esc = close", 72);
        k = getkey();
        if (k == K_ESC || k == K_F2 || k == K_F10) break;
        if (k == K_UP) { if (cur) cur--; }
        else if (k == K_DOWN) { if (cur < n - 1) cur++; }
        else if (k == K_PGUP) { cur -= rows; if (cur < 0) cur = 0; }
        else if (k == K_PGDN) { cur += rows; if (cur >= n) cur = n - 1; }
        else if (k == K_HOME) cur = 0;
        else if (k == K_END) cur = n - 1;
        else if (k == K_ENTER) { if (num[cur] >= 0) { go = num[cur]; break; } }
        if (cur < top) top = cur;
        if (cur >= top + rows) top = cur - rows + 1;
    }
    free(ln); free(num);
    cshape(1);
    if (go >= 0) {
        fmt(b, "/cdload %d", go);
        pgrun(b, tmp);
        recargar(0);
        recargar(1);
        remove(tmp);
        cshape(1);
    }
}

static void domenuf2(void)
{
    unsigned k;
    int f = 0;
    cshape(0);
    for (;;) {
        box(20, 4, 40, 6, A_DLG, "Menu F2");
        vputsn(22, 6, f == 0 ? A_SELD : A_DLG, " F2 - PicoGUS CD-Rom List", 36);
        vputsn(22, 7, f == 1 ? A_SELD : A_DLG, " Refresh CD drive", 36);
        k = getkey();
        if (k == K_ESC || k == K_F10) break;
        if (k == K_UP || k == K_DOWN) f ^= 1;
        else if (k == K_F2) { pgcdlist(); break; }
        else if (k == K_ENTER) {
            if (f == 0) pgcdlist();
            else { cdrefresh(); recargar(0); recargar(1); }
            break;
        }
    }
    cshape(1);
}

static int altchar(unsigned k)
{
    static const char r1[] = "QWERTYUIOP", r2[] = "ASDFGHJKL", r3[] = "ZXCVBNM";
    unsigned sc = k >> 8;
    if (k & 0xFF) return 0;
    if (sc >= 0x10 && sc <= 0x19) return r1[sc - 0x10];
    if (sc >= 0x1E && sc <= 0x26) return r2[sc - 0x1E];
    if (sc >= 0x2C && sc <= 0x32) return r3[sc - 0x2C];
    if (sc >= 0x78 && sc <= 0x80) return '1' + (sc - 0x78);
    if (sc == 0x81) return '0';
    return 0;
}

static void busqueda_rapida(PANEL *p)
{
    int i, j;
    for (j = 0; j < p->n; j++) {
        i = (p->cur + j) % p->n;
        if (!strnicmp(p->brief == 2 && p->f[i].lfn[0] ? p->f[i].lfn : p->f[i].name, qs, qslen)) { p->cur = i; return; }
    }
    qs[--qslen] = 0;
}

int main(int argc, char **argv)
{
    int have = 0, i, c;
    char cwd[80], fn[90], nm[13];
    unsigned k;
    PANEL *p;
    FENT *e;
    findloader(argc, argv);
    if (!lsh) {
        unsigned w;
        static const char msg[] = "Use NC.COM to start NC.\r\n";
        _dos_write(1, msg, sizeof msg - 1, &w);
        return 1;
    }
    if (argv[0] && argv[0][0]) {
        char *bs;
        strncpy(extdir, argv[0], 79);
        extdir[79] = 0;
        bs = strrchr(extdir, '\\');
        if (!bs) bs = strchr(extdir, ':');
        if (bs) bs[1] = 0; else extdir[0] = 0;
    }
    _harderr(hardh);
    _dos_setvect(0x23, noint23);
    vinit();
    saveusr();
    vbstart();
    paneles[0].x = 0;
    paneles[1].x = 40;
    if (!getcwd(cwd, 80)) strcpy(cwd, "C:\\");
    if (lsh && lsh->have) {
        _fmemcpy(&st, &lsh->u.s, sizeof st);
        have = 1;
        cscheme = st.scheme;
        imgdrv = (char)st.imgdrv;
        mostrar_reloj = st.clock;
        confirmar_salida = st.confx;
        col = mono ? colm : (cscheme == 1 ? colc2 : (cscheme == 2 ? colm : colc));
    }
    lfn_ok = lfn_detect();
    if (!have) loadini();
    for (i = 0; i < 2; i++) {
        if (have) { paneles[i].brief = st.brief[i]; paneles[i].sort = st.sort[i]; }
        if (paneles[i].brief == 2 && !lfn_ok) paneles[i].brief = 0;
        strcpy(paneles[i].path, have ? st.path[i] : cwd);
        if (cargar_directorio(&paneles[i])) { strcpy(paneles[i].path, cwd); cargar_directorio(&paneles[i]); }
        else if (have) { paneles[i].top = st.top[i]; findcur(&paneles[i], st.cur[i]); }
        fixtop(&paneles[i]);
    }
    if (have) { activo = st.activo & 1; paneles[0].brief = st.brief[0]; paneles[1].brief = st.brief[1]; }
    else activo = 1;
    cshape(1);
    if (lsh && lsh->err) {
        drawall();
        fmt(fn, "Cannot run (DOS error %d)", lsh->err);
        lsh->err = 0;
        msgbox("Error", fn);
    }

    for (;;) {
        if (!_bios_keybrd(_KEYBRD_READY)) {
            if (needfull) drawall();
            else if (moved) fastdraw();
            markdrawn();
        }
        clockon = 1;
        k = getkey();
        clockon = 0;
        if (k == K_UP || k == K_DOWN || k == K_PGUP || k == K_PGDN || k == K_HOME ||
            k == K_END || k == K_LEFT || k == K_RIGHT) moved = 1;
        else needfull = 1;
        p = &paneles[activo];
        e = p->n ? &p->f[p->cur] : NULL;
        c = altchar(k);
        if (c) {
            if (qslen < 12) { qs[qslen++] = (char)c; qs[qslen] = 0; busqueda_rapida(p); }
            fixtop(p);
            continue;
        }
        qslen = 0; qs[0] = 0;
        switch (k) {
        case K_UP:   p->cur--; break;
        case K_DOWN: p->cur++; break;
        case K_PGUP: p->cur -= p->brief == 1 ? 3 * BROWS : PROWS - 1; break;
        case K_PGDN: p->cur += p->brief == 1 ? 3 * BROWS : PROWS - 1; break;
        case K_LEFT: if (p->brief == 1 && !cmdlen) p->cur -= BROWS; break;
        case K_RIGHT: if (p->brief == 1 && !cmdlen) p->cur += BROWS; break;
        case K_CF1: nextmode(0); break;
        case K_CF2: nextmode(1); break;
        case K_CTF3: case K_CTF4: case K_CTF5: case K_CTF6:
            p->sort = (k - K_CTF3) >> 8;
            reordenar(p); saveini();
            break;
        case K_CTRLA: doattr(); break;
        case K_HOME: p->cur = 0; break;
        case K_END:  p->cur = p->n - 1; break;
        case K_TAB:  activo ^= 1; break;
        case K_INS:
            if (e && strcmp(e->name, "..")) {
                e->sel ^= 1;
                p->nsel += e->sel ? 1 : -1;
            }
            p->cur++;
            break;
        case K_ENTER:
            if (cmdlen) { execline(cmd); break; }
            if (!e) break;
            if (e->attr & _A_SUBDIR) {
                if (!strcmp(e->name, "..")) {
                    strcpy(fn, p->path);
                    stripdir(fn, nm);
                    chpanel(p, fn, nm);
                } else {
                    mkpath(fn, p->path, e->name);
                    chpanel(p, fn, NULL);
                }
            } else if (isexec(e->name)) {
                strcpy(nm, e->name);
                runcmd(nm, stricmp(strrchr(nm, '.'), ".BAT") != 0);
            } else if (strrchr(e->name, '.') && !stricmp(strrchr(e->name, '.'), ".img") && ddisk_here()) {
                ddopenimg(p, e->name);
            } else if (extlookup(e->name, fn)) {

                quiet = extdir[0] && !strnicmp(fn, extdir, strlen(extdir));
                runcmd(fn, 0);
                quiet = 0;
            }
            break;
        case K_CENT:
        case K_CTRLJ:
            if (e && cmdlen + 14 < 120) {
                if (cmdlen && cmd[cmdlen - 1] != ' ') strcat(cmd, " ");
                strcat(cmd, e->name);
                strcat(cmd, " ");
                cmdlen = strlen(cmd);
            }
            break;
        case K_ESC: cmd[0] = 0; cmdlen = 0; break;
        case K_BS:  if (cmdlen) cmd[--cmdlen] = 0; break;
        case K_F4:
            if (e && !(e->attr & _A_SUBDIR)) {
                mkpath(fn, p->path, e->name);
                editor(fn, p->path);
                recargar(0);
                recargar(1);
            }
            break;
        case K_F2: domenuf2(); break;
        case K_F3:
            if (e && !(e->attr & _A_SUBDIR)) { mkpath(fn, p->path, e->name); viewer(fn); }
            else if (e && strcmp(e->name, "..")) dirinfo(p, e);
            break;
        case K_F5:  hacer_copia(0); break;
        case K_F6:  hacer_copia(1); break;
        case K_F7:  domkdir(); break;
        case K_AF7: domkfile(); break;
        case K_AF6: dorename(); break;
        case K_CTRLF: dofind(); break;
        case K_CTRLD: docompare(); break;
        case K_F8:  hacer_borrado(); break;
        case K_F9:  domenu(); break;
        case K_F10:

            quit();
            break;
        case K_AF1: dodrive(0); break;
        case K_AF2: dodrive(1); break;
        case K_CTRLR: recargar(0); recargar(1); break;
        case K_CTRLO: mostrar_pantalla_usuario(); cshape(1); getkey(); break;
        case K_CTRLU: intercambiar_paneles(); break;
        case K_CTRLC: calculator(); break;
        case K_CTRLK:
            if (ddisk_here()) ddmenu(0);
            else msgbox("DDISK", "DDISK.SYS not loaded");
            break;
        default:
            c = k & 0xFF;
            if (!cmdlen && c == '+') doselect(1);
            else if (!cmdlen && c == '-') doselect(0);
            else if (!cmdlen && c == '*') invertsel(p);
            else if (c >= 32 && cmdlen < 120) { cmd[cmdlen++] = (char)c; cmd[cmdlen] = 0; }
            break;
        }
        if (k == K_UP || k == K_DOWN || k == K_PGUP || k == K_PGDN) drainkey();
        if (imgdrv) ddautoclose();
        fixtop(&paneles[activo]);
    }
    return 0;
}
