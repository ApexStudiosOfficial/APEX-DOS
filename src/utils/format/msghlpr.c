/* msghlpr.c - print a NULL-ended list of (catalog) lines, pausing every screenful */
#include <stdio.h>
#include <conio.h>
#include "msghlpr.h"

static int lines_shown = 0;

void Key_For_Next_Page(void)
{
  printf("-- Press any key to continue --");
  if (getch() == 0) getch();
  printf("\r                               \r");
  lines_shown = 0;
}

void Print_Messages_With_Pauses(nl_catd cat, int set, char const * const *lines)
{
  int i;
  for (i = 0; lines[i] != NULL; i++) {
    if (lines_shown >= 23) Key_For_Next_Page();
    printf("%s", catgets(cat, set, i, lines[i]));
    lines_shown++;
  }
}
