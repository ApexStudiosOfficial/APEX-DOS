/* msghlpr.h - paged message helpers (missing from upstream; written for APEX-DOS) */
#ifndef MSGHLPR_H
#define MSGHLPR_H
#include "kitten.h"
void Key_For_Next_Page(void);
void Print_Messages_With_Pauses(nl_catd cat, int set, char const * const *lines);
#endif
