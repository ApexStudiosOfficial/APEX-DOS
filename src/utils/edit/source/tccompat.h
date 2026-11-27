/* tccompat.h - Turbo C names on OpenWatcom (APEX-DOS build of FreeDOS Edit) */
#ifndef TCCOMPAT_H
#define TCCOMPAT_H
#include <dos.h>
#include <i86.h>
#include <direct.h>
#include <stdlib.h>
#include <conio.h>
#include <bios.h>
#define ffblk find_t
#define ff_name name
#define ff_attrib attrib
#define ff_fsize size
#define ff_ftime wr_time
#define ff_fdate wr_date
#define findfirst(p, f, a) _dos_findfirst((p), (a), (f))
#define findnext(f) _dos_findnext(f)
#ifndef FA_DIREC
#define FA_DIREC _A_SUBDIR
#define FA_RDONLY _A_RDONLY
#define FA_HIDDEN _A_HIDDEN
#define FA_SYSTEM _A_SYSTEM
#define FA_ARCH _A_ARCH
#define FA_LABEL _A_VOLID
#endif
#define MAXPATH 80
#define MAXDRIVE 3
#define MAXDIR 66
#define MAXFILE 9
#define MAXEXT 5
#define peekb(s, o) (*(unsigned char __far *)MK_FP((s), (o)))
#define peek(s, o) (*(unsigned short __far *)MK_FP((s), (o)))
#define pokeb(s, o, v) (*(unsigned char __far *)MK_FP((s), (o)) = (v))
#define poke(s, o, v) (*(unsigned short __far *)MK_FP((s), (o)) = (v))
struct COUNTRY { int co_date; char co_curr[5]; char co_thsep[2]; char co_desep[2]; char co_dtsep[2]; char co_tmsep[2]; char co_currstyle; char co_digits; char co_time; long co_case; char co_dasep[2]; char co_fill[10]; };
static int country(int c, struct COUNTRY *p)
{
    union REGS r; struct SREGS s;
    segread(&s);
    r.x.ax = 0x3800 | (c & 0xff); r.x.dx = FP_OFF(p); s.ds = FP_SEG(p);
    intdosx(&r, &r, &s);
    return r.x.cflag ? 0 : 1;
}

#define disable() _disable()
#define enable() _enable()
void harderr(int (*Handler)(void));
void hardretn(int Result);
void ctrlbrk(int (*Handler)(void));
void setcbrk(int On);
#endif
