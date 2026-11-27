/*
 * TREE - shows the folders on a drive or under a path as a tree (APEX-DOS).
 *
 *   TREE [drive:][path] [/F] [/A]
 *     /F  also lists the files in each folder
 *     /A  draws the tree with plain ASCII (+, |, \) instead of line characters
 *
 * Written for APEX-DOS; GPL v2 or later, like the rest of APEX-DOS.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dos.h>
#include <direct.h>

static int ShowFiles, Ascii;
static unsigned Folders;
static char Prefix[260];

/* the names under Path that are folders (or, with Files, files): sorted, in a block of 13-byte names */
static char *List(const char *Path, int Files, unsigned *Count)
{
    struct find_t f;
    char spec[270];
    char *names = NULL;
    unsigned n = 0, cap = 0;
    sprintf(spec, "%s%s*.*", Path, Path[strlen(Path) - 1] == '\\' ? "" : "\\");
    if (_dos_findfirst(spec, _A_SUBDIR | _A_HIDDEN | _A_SYSTEM | _A_RDONLY | _A_ARCH, &f) == 0) {
        do {
            int dir = (f.attrib & _A_SUBDIR) != 0;
            if (f.name[0] == '.') continue;
            if (dir == Files) continue;
            if (n == cap) {
                char *more = realloc(names, (cap + 16) * 13);
                if (!more) break;
                names = more;
                cap += 16;
            }
            strcpy(names + n * 13, f.name);
            n++;
        } while (_dos_findnext(&f) == 0);
    }
    qsort(names, n, 13, (int (*)(const void *, const void *))strcmp);
    *Count = n;
    return names;
}

static void Walk(const char *Path)
{
    unsigned nd, nf, i;
    char *dirs = List(Path, 0, &nd);
    size_t plen = strlen(Prefix);
    if (ShowFiles) {
        char *files = List(Path, 1, &nf);
        for (i = 0; i < nf; i++) printf("%s%s   %s\n", Prefix, nd ? (Ascii ? "|" : "\xB3") : " ", files + i * 13);
        if (nf) printf("%s%s\n", Prefix, nd ? (Ascii ? "|" : "\xB3") : "");
        free(files);
    }
    for (i = 0; i < nd; i++) {
        int last = i == nd - 1;
        char sub[270];
        printf("%s%s%s\n", Prefix, Ascii ? (last ? "\\---" : "+---") : (last ? "\xC0\xC4\xC4\xC4" : "\xC3\xC4\xC4\xC4"), dirs + i * 13);
        Folders++;
        sprintf(sub, "%s%s%s", Path, Path[strlen(Path) - 1] == '\\' ? "" : "\\", dirs + i * 13);
        if (plen + 4 < sizeof(Prefix)) {
            strcat(Prefix, last ? "    " : (Ascii ? "|   " : "\xB3   "));
            Walk(sub);
            Prefix[plen] = 0;
        }
    }
    free(dirs);
}

int main(int argc, char **argv)
{
    char path[260] = "";
    char full[270];
    int i;
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '/') {
            char c = (char)toupper((unsigned char)argv[i][1]);
            if (c == 'F') ShowFiles = 1;
            else if (c == 'A') Ascii = 1;
            else if (c == '?') {
                printf("Graphically displays the folder structure of a drive or path.\n\n"
                       "TREE [drive:][path] [/F] [/A]\n\n"
                       "  /F   Displays the names of the files in each folder.\n"
                       "  /A   Uses ASCII instead of extended characters.\n");
                return 0;
            } else {
                printf("Invalid switch - %s\n", argv[i]);
                return 1;
            }
        } else strncpy(path, argv[i], sizeof(path) - 1);
    }
    if (!path[0]) strcpy(path, ".");
    if (!_fullpath(full, path, sizeof(full))) {
        printf("Invalid path - %s\n", path);
        return 1;
    }
    strupr(full);
    {
        struct find_t f;
        char test[280];
        int root = strlen(full) == 3;
        sprintf(test, "%s%s*.*", full, root ? "" : "\\");
        if (!root && (_dos_findfirst(full, _A_SUBDIR | _A_HIDDEN | _A_SYSTEM, &f) != 0 || !(f.attrib & _A_SUBDIR))) {
            printf("Invalid path - %s\n", path);
            return 1;
        }
    }
    {
        char label[16] = "";
        struct find_t f;
        char spec[8];
        sprintf(spec, "%c:\\*.*", full[0]);
        if (_dos_findfirst(spec, _A_VOLID, &f) == 0) {
            char *dot = strchr(f.name, '.');
            if (dot) memmove(dot, dot + 1, strlen(dot));
            strcpy(label, f.name);
        }
        printf("Folder PATH listing%s%s\n", label[0] ? " for Volume " : "", label);
    }
    printf("%s\n", full);
    Walk(full);
    if (!Folders) printf("No subfolders exist\n");
    return 0;
}
