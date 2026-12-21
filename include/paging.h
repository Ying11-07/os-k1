#ifndef PAGING_H
#define PAGING_H

#include "types.h"

void paging_init(void);   /* build 2-level page tables, identity-map first 24 MB, enable CR0.PG */

#endif /* PAGING_H */
