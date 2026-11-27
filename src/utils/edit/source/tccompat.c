/* tccompat.c - Turbo C's harderr() family on OpenWatcom (APEX-DOS build of FreeDOS Edit) */
#include "tccompat.h"
static int (*TcHandler)(void);
static int __far TcCrit(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    (void)deverr; (void)errcode; (void)devhdr;
    if (TcHandler) TcHandler();
    return _HARDERR_FAIL;       /* the call that hit the error fails; Edit shows its message */
}
void harderr(int (*Handler)(void)) { TcHandler = Handler; _harderr(TcCrit); }
void hardretn(int Result) { (void)Result; }
void ctrlbrk(int (*Handler)(void)) { (void)Handler; }
void setcbrk(int On) { union REGS r; r.x.ax = 0x3301; r.h.dl = (unsigned char)On; intdos(&r, &r); }
