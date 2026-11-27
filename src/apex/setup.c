/*
 * SETUP - installs APEX-DOS from its floppy disks onto the hard disk (APEX-DOS 1.0).
 *
 * Laid out like the DOS Setup programs of the early 1990s: white text on blue, a key bar at the
 * bottom, a few plain questions, and a progress bar while it copies.
 *
 *   1. Welcome.
 *   2. The hard disk: with no partition, FDISK makes one (the whole disk) and Setup restarts the
 *      computer from Disk 1 so DOS can see it; an unformatted drive C: is formatted (FORMAT /Q).
 *   3. The settings: the folder to install to (C:\APEXDOS) and whether to load the mouse driver.
 *   4. The files: SETUP.INF on each disk says which disk each file is on; Setup asks for the next
 *      disk when it needs it (a disk is known by the file DISKn.TAG on it). SYS makes C: bootable.
 *   5. CONFIG.SYS and AUTOEXEC.BAT (the old ones are kept as .OLD), then a restart.
 *
 *   SETUP /?     the switches
 *   SETUP /S     skip the hard disk step (C: is already set up)
 *
 * Written for APEX-DOS; GPL v2 or later, like the rest of APEX-DOS.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dos.h>
#include <i86.h>
#include <bios.h>
#include <direct.h>
#include <process.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>

#define PRODUCT     "APEX-DOS 1.0"
#define BLUE        0x1F            /* white on blue */
#define BLUE_BRIGHT 0x1E            /* yellow on blue */
#define BAR         0x70            /* black on grey: the key bar */
#define BOX         0x70
#define SEL         0x71            /* the chosen line: blue on grey */
#define FILL        0x0E            /* the progress bar's fill */

#define K_ENTER 0x1C0D
#define K_ESC   0x011B
#define K_F1    0x3B00
#define K_F3    0x3D00
#define K_UP    0x4800
#define K_DOWN  0x5000

static unsigned short __far *Screen;
static char Source[4] = "A:";        /* where Setup was started from (the disks) */
static char Dest[64] = "C:\\APEXDOS";
static int Mouse = 1;

/* ------------------------------------------------------------------ the screen */
static void Put(int x, int y, const char *s, unsigned char a)
{
    for (; *s && x < 80; s++, x++) Screen[y * 80 + x] = (unsigned short)((a << 8) | (unsigned char)*s);
}
static void Fill(int x, int y, int w, int h, char c, unsigned char a)
{
    int i, j;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++) Screen[j * 80 + i] = (unsigned short)((a << 8) | (unsigned char)c);
}
static void Center(int y, const char *s, unsigned char a) { Put((80 - (int)strlen(s)) / 2, y, s, a); }
static void Cursor(int On)
{
    union REGS r;
    r.h.ah = 1;
    r.x.cx = On ? 0x0607 : 0x2000;
    int86(0x10, &r, &r);
}
static void GotoXY(int x, int y)
{
    union REGS r;
    r.h.ah = 2; r.h.bh = 0; r.h.dh = (unsigned char)y; r.h.dl = (unsigned char)x;
    int86(0x10, &r, &r);
}

/* a new page: the title, its double line, and the key bar */
static void Page(const char *Keys)
{
    Fill(0, 0, 80, 25, ' ', BLUE);
    Put(1, 1, PRODUCT " Setup", BLUE);
    Fill(1, 2, (int)strlen(PRODUCT " Setup"), 1, '\xCD', BLUE);
    Fill(0, 24, 80, 1, ' ', BAR);
    Put(2, 24, Keys, BAR);
}

/* lines of text from y, a bullet for lines starting with '*' */
static int Text(int y, const char *s)
{
    char line[80];
    while (*s) {
        int n = 0, x = 6;
        while (s[n] && s[n] != '\n') n++;
        if (n > 72) n = 72;
        memcpy(line, s, n);
        line[n] = 0;
        if (line[0] == '*') { Put(8, y, "\x07", BLUE); Put(10, y, line + 2, BLUE); }
        else if (line[0] == '!') Put(x, y, line + 1, BLUE_BRIGHT);
        else Put(x, y, line, BLUE);
        y++;
        s += n;
        if (*s == '\n') s++;
    }
    return y;
}

static unsigned Key(void)
{
    unsigned k = _bios_keybrd(_KEYBRD_READ);
    if ((k & 0xFF) == 0xE0) k &= 0xFF00;     /* the grey arrow keys */
    return k;
}

/* a list of choices from y; returns the chosen one (or -1 for F3) */
static int Choose(int y, const char * const *Items, int Count, int Start)
{
    int i, at = Start;
    for (;;) {
        for (i = 0; i < Count; i++) {
            Fill(8, y + i, 64, 1, ' ', i == at ? SEL : BLUE);
            Put(10, y + i, Items[i], i == at ? SEL : BLUE);
        }
        switch (Key()) {
        case K_UP: if (at > 0) at--; break;
        case K_DOWN: if (at < Count - 1) at++; break;
        case K_ENTER: return at;
        case K_F3: return -1;
        }
    }
}

/* a grey box in the middle of the screen with a line or two */
static void Box(const char *Title, const char *Line1, const char *Line2)
{
    int w = 60, x = 10, y = 9;
    Fill(x, y, w, 7, ' ', BOX);
    Fill(x + 1, y, w - 2, 1, '\xC4', BOX);
    Fill(x + 1, y + 6, w - 2, 1, '\xC4', BOX);
    Fill(x, y + 1, 1, 5, '\xB3', BOX);
    Fill(x + w - 1, y + 1, 1, 5, '\xB3', BOX);
    Put(x, y, "\xDA", BOX); Put(x + w - 1, y, "\xBF", BOX);
    Put(x, y + 6, "\xC0", BOX); Put(x + w - 1, y + 6, "\xD9", BOX);
    if (Title) Put(x + (w - (int)strlen(Title)) / 2, y, Title, BOX);
    if (Line1) Put(x + 3, y + 2, Line1, BOX);
    if (Line2) Put(x + 3, y + 4, Line2, BOX);
    Fill(x + 2, y + 7, w, 1, ' ', 0x08);         /* its shadow */
    Fill(x + w, y + 1, 2, 7, ' ', 0x08);
}

/* ------------------------------------------------------------------ exiting, restarting */
static void Quit(int Code)
{
    Fill(0, 0, 80, 25, ' ', 0x07);
    GotoXY(0, 0);
    Cursor(1);
    exit(Code);
}

static void ConfirmExit(void)
{
    static const char * const items[] = { "Continue Setup", "Exit Setup" };
    Page("ENTER=Continue");
    Text(5, "APEX-DOS is not completely set up on your computer.\n"
            "If you exit Setup now, you'll need to run Setup again to set up\n"
            "APEX-DOS on this computer.");
    if (Choose(11, items, 2, 0) == 1) Quit(1);
}

static void Restart(void)
{
    void (__far *reset)(void) = (void (__far *)(void))MK_FP(0xFFFF, 0);
    *(unsigned short __far *)MK_FP(0x40, 0x72) = 0x1234;      /* a warm start: no memory test */
    _disable();
    reset();
}

/* ------------------------------------------------------------------ helpers */
static int __far CritFail(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    (void)deverr; (void)errcode; (void)devhdr;
    return _HARDERR_FAIL;
}

static int Exists(const char *Path) { return access(Path, 0) == 0; }

/* runs a program with its output hidden; returns its exit code (-1: it couldn't run) */
static int Run(const char *Prog, const char *A1, const char *A2, const char *A3, const char *A4)
{
    int out = dup(1), err = dup(2), nul = open("NUL", O_WRONLY), rc;
    char path[80];
    sprintf(path, "%s\\%s", Source, Prog);
    if (nul >= 0) { dup2(nul, 1); dup2(nul, 2); }
    rc = spawnl(P_WAIT, path, path, A1, A2, A3, A4, NULL);
    if (nul >= 0) { dup2(out, 1); dup2(err, 2); close(nul); }
    close(out); close(err);
    return rc;
}

static unsigned char Sector[512];
static unsigned long FirstStart;        /* where the first partition starts (an LBA) */

/* reads one sector of the first hard disk: by LBA if the BIOS can, otherwise by cylinder/head/sector */
static int ReadSector(unsigned long Lba)
{
    union REGS r;
    struct SREGS s;
    int i;
    static struct { unsigned char Size, Zero; unsigned short Count; void __far *Buf; unsigned long Lo, Hi; } dap;
    r.h.ah = 0x41; r.x.bx = 0x55AA; r.h.dl = 0x80;
    int86(0x13, &r, &r);
    if (!r.x.cflag && r.x.bx == 0xAA55 && (r.x.cx & 1)) {
        dap.Size = 16; dap.Zero = 0; dap.Count = 1; dap.Buf = (void __far *)Sector; dap.Lo = Lba; dap.Hi = 0;
        for (i = 0; i < 3; i++) {
            segread(&s);
            r.h.ah = 0x42; r.h.dl = 0x80;
            s.ds = FP_SEG((void __far *)&dap); r.x.si = FP_OFF((void __far *)&dap);
            int86x(0x13, &r, &r, &s);
            if (!r.x.cflag) return 1;
        }
        return 0;
    }
    {
        unsigned spt, heads, cyl, head, sec;
        r.h.ah = 8; r.h.dl = 0x80;
        int86(0x13, &r, &r);
        if (r.x.cflag) return 0;
        spt = r.h.cl & 63;
        heads = r.h.dh + 1u;
        if (!spt) return 0;
        cyl = (unsigned)(Lba / ((unsigned long)spt * heads));
        head = (unsigned)((Lba / spt) % heads);
        sec = (unsigned)(Lba % spt) + 1;
        if (cyl > 1023) return 0;
        for (i = 0; i < 3; i++) {
            segread(&s);
            r.x.ax = 0x0201;
            r.h.ch = (unsigned char)cyl; r.h.cl = (unsigned char)(sec | ((cyl >> 2) & 0xC0));
            r.h.dh = (unsigned char)head; r.h.dl = 0x80;
            s.es = FP_SEG((void __far *)Sector); r.x.bx = FP_OFF((void __far *)Sector);
            int86x(0x13, &r, &r, &s);
            if (!r.x.cflag) return 1;
            r.h.ah = 0; r.h.dl = 0x80;
            int86(0x13, &r, &r);
        }
        return 0;
    }
}

/* the first hard disk's partitions: -1 no disk, 0 none, or how many */
static int Partitions(void)
{
    union REGS r;
    int i, n = 0;
    r.h.ah = 8; r.h.dl = 0x80;
    int86(0x13, &r, &r);
    if (r.x.cflag || r.h.dl == 0) return -1;
    if (!ReadSector(0)) return -1;
    if (Sector[510] != 0x55 || Sector[511] != 0xAA) return 0;
    FirstStart = 0;
    for (i = 0; i < 4; i++)
        if (Sector[446 + i * 16 + 4]) {
            if (!n) FirstStart = *(unsigned long *)&Sector[446 + i * 16 + 8];
            n++;
        }
    return n;
}

/* drive C: 0 there and formatted, 1 there but not formatted, 2 not there. The partition's boot
   sector is read straight from the disk: asking DOS about an unformatted drive makes it read
   a FAT that isn't there */
static int DriveC(void)
{
    union REGS r;
    r.h.ah = 0x44; r.h.al = 0x09; r.h.bl = 3;         /* is there a drive C at all */
    intdos(&r, &r);
    if (r.x.cflag && r.x.ax == 0x0F) return 2;
    if (Partitions() <= 0 || !ReadSector(FirstStart)) return 1;
    if (Sector[510] != 0x55 || Sector[511] != 0xAA) return 1;
    if (*(unsigned short *)&Sector[11] != 512 || Sector[13] == 0) return 1;
    if (memcmp(&Sector[0x36], "FAT", 3) && memcmp(&Sector[0x52], "FAT", 3)) return 1;
    return 0;
}

static unsigned long FreeOnC(void)
{
    struct diskfree_t d;
    if (_dos_getdiskfree(3, &d) != 0) return 0;
    return (unsigned long)d.avail_clusters * d.sectors_per_cluster * d.bytes_per_sector;
}

/* ------------------------------------------------------------------ the pages */
static void Help(void)
{
    Page("ENTER=Continue  ESC=Return");
    Text(4, "!Setup Help\n"
            "\n"
            "Setup installs APEX-DOS on your hard disk (drive C). You'll need the\n"
            "APEX-DOS disks: Setup tells you when to put in each one.\n"
            "\n"
            "* If the hard disk is new, Setup sets it up for you. This uses the\n"
            "  whole disk, and Setup restarts your computer once while it does so.\n"
            "* If drive C isn't formatted yet, Setup formats it.\n"
            "* The APEX-DOS programs go in a folder on drive C (C:\\APEXDOS unless\n"
            "  you change it); Setup makes drive C start APEX-DOS.\n"
            "* Your old CONFIG.SYS and AUTOEXEC.BAT are kept as CONFIG.OLD and\n"
            "  AUTOEXEC.OLD.\n"
            "\n"
            "To use Setup, follow the instructions on each screen. Use the UP and\n"
            "DOWN ARROW keys to pick an option, and press ENTER to choose it.\n"
            "\n"
            "To start Setup again later, type A:SETUP at the command prompt.");
    for (;;) { unsigned k = Key(); if (k == K_ENTER || k == K_ESC) return; }
}

static void Welcome(void)
{
    for (;;) {
        Page("ENTER=Continue  F1=Help  F3=Exit");
        Text(4, "Welcome to Setup.\n"
                "\n"
                "The Setup program prepares " PRODUCT " to run on your\n"
                "computer.\n"
                "\n"
                "* To set up APEX-DOS now, press ENTER.\n"
                "\n"
                "* To learn more about Setup before continuing, press F1.\n"
                "\n"
                "* To exit Setup without installing APEX-DOS, press F3.\n"
                "\n"
                "\n"
                "Note: If you have not backed up your files recently, you might\n"
                "want to do so before installing APEX-DOS. To back up your files,\n"
                "press F3 to quit Setup now. Then, back up your files by using a\n"
                "backup program.\n"
                "\n"
                "To continue Setup, press ENTER.");
        switch (Key()) {
        case K_ENTER: return;
        case K_F1: Help(); break;
        case K_F3: Quit(0);
        }
    }
}

/* the hard disk: partition it (and restart), or format drive C */
static void HardDisk(void)
{
    int parts = Partitions(), c = DriveC();
    if (parts < 0) {
        Page("ENTER=Exit");
        Text(5, "Setup could not find a hard disk on your computer.\n"
                "\n"
                "Check that the hard disk is connected and turned on in your\n"
                "computer's setup program (or in the virtual machine's settings),\n"
                "and then run Setup again.\n"
                "\n"
                "You can still use APEX-DOS from this floppy disk.");
        while (Key() != K_ENTER) ;
        Quit(1);
    }
    if (parts == 0 && c == 2) {
        static const char * const items[] = { "Configure unallocated disk space (recommended).", "Exit Setup." };
        for (;;) {
            Page("ENTER=Continue  F1=Help  F3=Exit");
            Text(4, "Setup needs to configure the unallocated space on your hard disk\n"
                    "for use with APEX-DOS. None of your existing files will be affected.\n"
                    "\n"
                    "To have Setup configure the space for you, choose the recommended\n"
                    "option.\n");
            switch (Choose(11, items, 2, 0)) {
            case 0: goto partition;
            case 1: case -1: ConfirmExit(); break;
            }
        }
partition:
        Page("");
        Box("Setup", "Setup is configuring your hard disk...", NULL);
        Run("FDISK.EXE", "/AUTO", NULL, NULL, NULL);
        Run("FDISK.EXE", "/ACTIVATE:1", NULL, NULL, NULL);
        Run("FDISK.EXE", "/MBR", NULL, NULL, NULL);
        if (Partitions() <= 0) {
            Page("ENTER=Exit");
            Text(5, "Setup couldn't set up your hard disk.\n\nYou can use FDISK to do it yourself, then run Setup again.");
            while (Key() != K_ENTER) ;
            Quit(1);
        }
        Page("ENTER=Restart computer");
        Text(5, "Setup will restart your computer now.\n"
                "\n"
                "!Leave Disk 1 in drive A.\n"
                "\n"
                "Setup continues by itself once the computer has restarted.\n"
                "\n"
                "To restart your computer, press ENTER.");
        while (Key() != K_ENTER) ;
        Restart();
    }
    if (c != 0) {
        static const char * const items[] = { "Format drive C (recommended).", "Exit Setup." };
        for (;;) {
            Page("ENTER=Continue  F1=Help  F3=Exit");
            Text(4, "Drive C on your computer needs to be formatted before APEX-DOS can\n"
                    "be installed on it.\n"
                    "\n"
                    "!Formatting erases everything on drive C.\n");
            switch (Choose(10, items, 2, 0)) {
            case 0: goto format;
            case 1: case -1: ConfirmExit(); break;
            }
        }
format:
        Page("");
        Box("Setup", "Setup is formatting drive C...", "This can take a minute or two.");
        Run("FORMAT.EXE", "C:", "/Q", "/V:APEXDOS", "/Z:seriously");
        if (DriveC() != 0) {
            Page("ENTER=Exit");
            Text(5, "Setup couldn't format drive C.\n\nYou can use FORMAT C: yourself, then run Setup again.");
            while (Key() != K_ENTER) ;
            Quit(1);
        }
    }
}

/* an edit field for the folder */
static void EditFolder(void)
{
    char buf[64];
    int n;
    strcpy(buf, Dest);
    n = (int)strlen(buf);
    Page("ENTER=Continue  ESC=Cancel");
    Text(5, "Setup will put the APEX-DOS files in the following folder.\n"
            "\n"
            "To use this folder, press ENTER. To use a different one, type its\n"
            "name (it must be on drive C) and then press ENTER.");
    Cursor(1);
    for (;;) {
        unsigned k;
        Fill(8, 11, 50, 1, ' ', BOX);
        Put(9, 11, buf, BOX);
        GotoXY(9 + n, 11);
        k = Key();
        if (k == K_ESC) break;
        if (k == K_ENTER) {
            if (n > 3 && toupper(buf[0]) == 'C' && buf[1] == ':' && buf[2] == '\\') { strcpy(Dest, buf); break; }
            continue;
        }
        if ((k & 0xFF) == 8) { if (n > 0) buf[--n] = 0; continue; }
        if ((k & 0xFF) > ' ' && (k & 0xFF) < 127 && n < 60) { buf[n++] = (char)toupper(k & 0xFF); buf[n] = 0; }
    }
    Cursor(0);
}

static void Settings(void)
{
    for (;;) {
        char line[3][72];
        const char *items[4];
        int pick;
        struct dosdate_t d;
        struct dostime_t t;
        _dos_getdate(&d);
        _dos_gettime(&t);
        sprintf(line[0], "Date/Time:         %02u-%02u-%04u %2u:%02u", d.month, d.day, d.year, t.hour, t.minute);
        sprintf(line[1], "Install to:        %s", Dest);
        sprintf(line[2], "Mouse driver:      %s", Mouse ? "Load the mouse driver (CTMOUSE)" : "Don't load a mouse driver");
        items[0] = "The settings are correct.";
        items[1] = line[0];
        items[2] = line[1];
        items[3] = line[2];
        Page("ENTER=Continue  F1=Help  F3=Exit");
        Text(4, "Setup will use the following system settings:\n"
                "\n"
                "To accept the settings, press ENTER.\n"
                "\n"
                "To change a setting, press the UP or DOWN ARROW key until the setting\n"
                "is selected. Then press ENTER to see alternatives.");
        pick = Choose(12, items, 4, 0);
        if (pick == -1) { ConfirmExit(); continue; }
        if (pick == 0) return;
        if (pick == 1) {
            Page("ENTER=Continue");
            Text(5, "To change the date or time, use the DATE and TIME commands after\n"
                    "Setup has finished.");
            while (Key() != K_ENTER) ;
        }
        if (pick == 2) EditFolder();
        if (pick == 3) Mouse = !Mouse;
    }
}

/* ------------------------------------------------------------------ copying */
typedef struct { unsigned char Disk; char Name[13]; char Folder; } SETUP_FILE;   /* Folder: 'R' root, 'D' the folder */
static SETUP_FILE Files[96];
static int FileCount;
static unsigned long TotalBytes, DoneBytes;
static unsigned long FileSize[96];

/* SETUP.INF: lines "disk,NAME.EXT,R|D,size" */
static int ReadInf(void)
{
    char path[32], line[80];
    FILE *f;
    sprintf(path, "%s\\SETUP.INF", Source);
    f = fopen(path, "r");
    if (!f) return 0;
    while (fgets(line, sizeof(line), f) && FileCount < 96) {
        unsigned disk;
        char name[14], folder;
        unsigned long size;
        if (line[0] == ';' || line[0] == '[') continue;
        if (sscanf(line, "%u,%13[^,],%c,%lu", &disk, name, &folder, &size) != 4) continue;
        Files[FileCount].Disk = (unsigned char)disk;
        strcpy(Files[FileCount].Name, name);
        Files[FileCount].Folder = (char)toupper(folder);
        FileSize[FileCount] = size;
        TotalBytes += size;
        FileCount++;
    }
    fclose(f);
    return FileCount;
}

static void Progress(const char *Name)
{
    char pct[8];
    int w = 50, fill = TotalBytes ? (int)(DoneBytes * w / TotalBytes) : 0;
    Fill(15, 12, w, 1, '\xB1', BOX);
    Fill(15, 12, fill, 1, '\xDB', FILL);
    sprintf(pct, "%3lu%%", TotalBytes ? DoneBytes * 100 / TotalBytes : 0);
    Put(38, 13, pct, BOX);
    Fill(13, 15, 54, 1, ' ', BLUE);
    if (Name) {
        char line[64];
        sprintf(line, "Copying file %s...", Name);
        Put(13, 15, line, BLUE);
    }
}

static void CopyScreen(void)
{
    Page("");
    Text(4, "Setup is copying files...");
    Fill(12, 10, 56, 5, ' ', BOX);
    Put(14, 10, PRODUCT, BOX);
    Fill(15, 12, 50, 1, '\xB1', BOX);
}

/* asks for disk N until its tag file is in drive A */
static void InsertDisk(int Disk)
{
    char tag[24];
    sprintf(tag, "%s\\DISK%d.TAG", Source, Disk);
    while (!Exists(tag)) {
        char line[64];
        Page("ENTER=Continue  F3=Exit");
        sprintf(line, "Please insert the following disk in drive %c:", Source[0]);
        Text(6, line);
        sprintf(line, "!     APEX-DOS Disk %d", Disk);
        Text(8, line);
        Text(10, "When you're ready to continue, press ENTER.");
        for (;;) {
            unsigned k = Key();
            if (k == K_ENTER) break;
            if (k == K_F3) ConfirmExit();
        }
    }
    CopyScreen();
}

static int CopyOne(const char *From, const char *To, unsigned long *Bytes)
{
    static char buf[8192];
    int in = open(From, O_RDONLY | O_BINARY), out;
    unsigned n;
    if (in < 0) return 0;
    out = open(To, O_WRONLY | O_BINARY | O_CREAT | O_TRUNC, S_IREAD | S_IWRITE);
    if (out < 0) { close(in); return 0; }
    for (;;) {
        int r = read(in, buf, sizeof(buf));
        if (r <= 0) break;
        n = (unsigned)r;
        if ((unsigned)write(out, buf, n) != n) { close(in); close(out); return 0; }
        *Bytes += n;
    }
    {   /* the copy keeps the original's date and time */
        unsigned date, time;
        _dos_getftime(in, &date, &time);
        _dos_setftime(out, date, time);
    }
    close(in);
    close(out);
    return 1;
}

/* drive C starts APEX-DOS: SYS puts the kernel, COMMAND.COM and the boot sector there */
static int Bootable;
static void MakeBootable(void)
{
    Fill(13, 15, 54, 1, ' ', BLUE);
    Put(13, 15, "Making drive C able to start APEX-DOS...", BLUE);
    Run("SYS.COM", Source, "C:", NULL, NULL);
    Bootable = 1;
}

static void CopyFiles(void)
{
    int i, disk = 1;
    char from[40], to[96];
    _mkdir(Dest);
    CopyScreen();
    for (i = 0; i < FileCount; i++) {
        SETUP_FILE *f = &Files[i];
        unsigned long got = 0;
        if (f->Disk != disk) {
            if (disk == 1) MakeBootable();          /* while Disk 1 (with the kernel) is still in the drive */
            InsertDisk(f->Disk);
            disk = f->Disk;
        }
        Progress(f->Name);
        sprintf(from, "%s\\%s", Source, f->Name);
        if (f->Folder == 'R') sprintf(to, "C:\\%s", f->Name);
        else sprintf(to, "%s\\%s", Dest, f->Name);
        while (!CopyOne(from, to, &got)) {
            static const char * const items[] = { "Try again.", "Skip this file.", "Exit Setup." };
            char line[80];
            Page("ENTER=Continue");
            sprintf(line, "Setup could not copy the file %s.", f->Name);
            Text(5, line);
            Text(7, "Check that the right disk is in the drive and that drive C has\nspace left.");
            switch (Choose(11, items, 3, 0)) {
            case 1: goto next;
            case 2: case -1: ConfirmExit(); break;
            }
            CopyScreen();
            got = 0;
        }
next:
        DoneBytes += FileSize[i];
        Progress(NULL);
    }
    if (!Bootable) {
        if (disk != 1) InsertDisk(1);
        MakeBootable();
    }
}

/* ------------------------------------------------------------------ CONFIG.SYS, AUTOEXEC.BAT */
static void Backup(const char *Name, const char *Old)
{
    if (Exists(Name)) { remove(Old); rename(Name, Old); }
}

static void WriteStartup(void)
{
    FILE *f;
    char temp[80];
    Backup("C:\\CONFIG.SYS", "C:\\CONFIG.OLD");
    Backup("C:\\AUTOEXEC.BAT", "C:\\AUTOEXEC.OLD");
    f = fopen("C:\\CONFIG.SYS", "w");
    if (f) {
        fprintf(f, "DEVICE=%s\\HIMEMX.EXE\n", Dest);
        fprintf(f, "DOS=HIGH\n");
        fprintf(f, "FILES=40\n");
        fprintf(f, "BUFFERS=20\n");
        fprintf(f, "LASTDRIVE=Z\n");
        fprintf(f, "SHELL=C:\\COMMAND.COM C:\\ /E:1024 /P\n");
        fclose(f);
    }
    sprintf(temp, "%s\\TEMP", Dest);
    _mkdir(temp);
    f = fopen("C:\\AUTOEXEC.BAT", "w");
    if (f) {
        fprintf(f, "@ECHO OFF\n");
        fprintf(f, "PROMPT $P$G\n");
        fprintf(f, "PATH %s\n", Dest);
        fprintf(f, "SET TEMP=%s\n", temp);
        fprintf(f, "SET DIRCMD=/OGN\n");
        if (Mouse) fprintf(f, "LH %s\\CTMOUSE.COM\n", Dest);
        fclose(f);
    }
}

static void Done(void)
{
    Page("ENTER=Restart computer");
    Text(5, PRODUCT " Setup is complete.\n"
            "\n"
            "!Remove any disks from your floppy disk drives.\n"
            "\n"
            "Then press ENTER to restart your computer and start APEX-DOS.\n"
            "\n"
            "Type HELP at the command prompt for a list of commands.");
    while (Key() != K_ENTER) ;
    Restart();
}

int main(int argc, char **argv)
{
    int i, skipDisk = 0;
    char cwd[80];
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '/' && toupper((unsigned char)argv[i][1]) == 'S') skipDisk = 1;
        else if (argv[i][0] == '/' && argv[i][1] == '?') {
            printf("Installs APEX-DOS on your hard disk.\n\nSETUP [/S]\n\n  /S   Leaves the hard disk as it is (drive C is already set up).\n");
            return 0;
        }
    }
    /* the disks are in the drive Setup was started from */
    if (argv[0] && argv[0][1] == ':') Source[0] = (char)toupper((unsigned char)argv[0][0]);
    else if (getcwd(cwd, sizeof(cwd))) Source[0] = (char)toupper((unsigned char)cwd[0]);
    _harderr(CritFail);
    {
        union REGS r;
        r.x.ax = 0x0003;            /* 80x25 colour text */
        int86(0x10, &r, &r);
    }
    Screen = (unsigned short __far *)MK_FP(0xB800, 0);
    Cursor(0);
    if (!ReadInf()) {
        Page("ENTER=Exit");
        Text(5, "Setup can't find SETUP.INF on this disk.\n\nRun Setup from APEX-DOS Disk 1.");
        while (Key() != K_ENTER) ;
        Quit(1);
    }
    /* after the restart that partitioning needs, Setup carries on where it was */
    if (skipDisk || !(Partitions() > 0 && DriveC() == 1)) Welcome();
    if (!skipDisk) HardDisk();
    Settings();
    if (FreeOnC() < TotalBytes + 65536L) {
        Page("ENTER=Exit");
        Text(5, "There isn't enough free space on drive C for APEX-DOS.");
        while (Key() != K_ENTER) ;
        Quit(1);
    }
    CopyFiles();
    WriteStartup();
    Done();
    return 0;
}
