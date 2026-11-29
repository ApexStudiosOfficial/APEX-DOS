/*
 * HELP - lists the APEX-DOS commands, or shows the help for one (APEX-DOS 1.0).
 *
 *   HELP            the commands, a screen at a time
 *   HELP command    that command's own help (the same as "command /?")
 *
 * Written for APEX-DOS; GPL v2 or later, like the rest of APEX-DOS.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <process.h>
#include <bios.h>

static const char * const Lines[] = {
    "APEX-DOS 1.0 commands. Type HELP command (or command /?) for more about one.",
    "",
    "  Files and folders                     Disks",
    "  ATTRIB   file attributes              FDISK    sets up hard disk partitions",
    "  COPY     copies files",
    "  DEL      deletes files                FORMAT   formats a disk",
    "  DELTREE  deletes a folder and all     LABEL    names a disk",
    "           that's in it                 SYS      makes a disk start APEX-DOS",
    "  DIR      lists files                  VOL      shows a disk's name",
    "  MD       makes a folder               SCANDISK checks a disk for problems",
    "  MOVE     moves or renames files       The system",
    "  RD       removes a folder             DATE     shows or sets the date",
    "  REN      renames files                TIME     shows or sets the time",
    "  TREE     shows folders as a tree      MEM      shows the memory in use",
    "  TYPE     shows a text file            VER      shows the APEX-DOS version",
    "  XCOPY    copies folders and files     PATH     where programs are looked for",
    "                                        PROMPT   changes the command prompt",
    "  Text                                  SET      environment variables",
    "  EDIT     the text editor              CLS      clears the screen",
    "  FIND     finds text in files          SETUP    installs APEX-DOS",
    "  MORE     shows text a screen at a",
    "           time                         Batch files",
    "  SORT     sorts lines of text          CALL ECHO FOR GOTO IF PAUSE REM SHIFT",
    "  FC       compares two files           CHOICE   asks a question in a batch file",
    "  COMP     compares files byte by byte",
    "",
    "  Devices: CTMOUSE (the mouse driver), HIMEMX (extended memory, in CONFIG.SYS)",
    NULL
};

int main(int argc, char **argv)
{
    int i, row = 0;
    if (argc > 1) {
        char cmd[100];
        if (argv[1][0] == '/' && argv[1][1] == '?') {
            printf("Lists the APEX-DOS commands, or shows the help for one.\n\nHELP [command]\n");
            return 0;
        }
        sprintf(cmd, "%s /?", argv[1]);
        return system(cmd);
    }
    for (i = 0; Lines[i]; i++) {
        if (row == 23) {
            printf("-- More --");
            _bios_keybrd(_KEYBRD_READ);
            printf("\r          \r");
            row = 0;
        }
        printf("%s\n", Lines[i]);
        row++;
    }
    return 0;
}
