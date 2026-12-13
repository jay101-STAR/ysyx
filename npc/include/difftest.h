#ifndef NPC_DIFFTEST_H
#define NPC_DIFFTEST_H

#include "common.h"

enum { DIFFTEST_TO_DUT, DIFFTEST_TO_REF };

void init_difftest(char *ref_so_file, long img_size, int port);
void difftest_step(vaddr_t pc);

#endif
