#include "../include/common.h"
#include "../include/debug.h"
#include "../include/deocde.h"
#include <Vysyx_24090013_top.h>
#include <cstdio>
#include <locale.h>
#include <verilated.h>

static bool g_print_step = false;
#define MAX_INST_TO_PRINT 100
extern Vysyx_24090013_top *ysyx_24090013_top;
extern void single_cycle(Vysyx_24090013_top *ysyx_24090013_top);
extern int pc_value;

static void exec_once(Decode *s) {
  s->pc = pc_value;
  s->snpc = s->pc + 4;
  single_cycle(ysyx_24090013_top);
  s->dnpc = pc_value;
#ifdef CONFIG_ITRACE
  char *p = s->logbuf;
  p += snprintf(p, sizeof(s->logbuf), FMT_WORD ":", s->pc);
  int ilen = s->snpc - s->pc;
  int i;
  uint8_t *inst = (uint8_t *)&s->isa.inst.val;
  for (i = ilen - 1; i >= 0; i--) {
    p += snprintf(p, 4, " %02x", inst[i]);
  }
  int ilen_max = MUXDEF(CONFIG_ISA_x86, 8, 4);
  int space_len = ilen_max - ilen;
  if (space_len < 0)
    space_len = 0;
  space_len = space_len * 3 + 1;
  memset(p, ' ', space_len);
  p += space_len;

#ifndef CONFIG_ISA_loongarch32r
  void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);
  disassemble(p, s->logbuf + sizeof(s->logbuf) - p,
              MUXDEF(CONFIG_ISA_x86, s->snpc, s->pc),
              (uint8_t *)&s->isa.inst.val, ilen);
#else
  p[0] = '\0'; // the upstream llvm does not support loongarch32r
#endif
#endif
}

static void execute(uint64_t n) {
  Decode s;
  for (; n > 0; n--) {
    exec_once(&s);
    // g_nr_guest_inst++;   use to count the number of total insturtion
    // trace_and_difftest(&s, cpu.pc);
    printf("npc_state=%d\n", npc_state.state);
    if (npc_state.state != NPC_RUNNING)
      break;
    // IFDEF(CONFIG_DEVICE, device_update());
  }
}

void cpu_exec(uint64_t n) {
  g_print_step = (n < MAX_INST_TO_PRINT);
  switch (npc_state.state) {
  case NPC_END:
  case NPC_ABORT:
    printf("Program execution has ended. To restart the program, exit NPC and "
           "run again.\n");
    return;
  default:
    npc_state.state = NPC_RUNNING;
  }

  // uint64_t timer_start = get_time();

  execute(n);

  printf("npc_state.halt_ret=%d\n", npc_state.halt_ret);
  // uint64_t timer_end = get_time();
  // g_timer += timer_end - timer_start;

  switch (npc_state.state) {
  case NPC_RUNNING:
    npc_state.state = NPC_STOP;
    break;

  case NPC_END:
  case NPC_ABORT:
    Log("npc: %s at pc = " FMT_WORD,
        (npc_state.state == NPC_ABORT
             ? ANSI_FMT("ABORT", ANSI_FG_RED)
             : (npc_state.halt_ret == 0
                    ? ANSI_FMT("HIT GOOD TRAP", ANSI_FG_GREEN)
                    : ANSI_FMT("HIT BAD TRAP", ANSI_FG_RED))),
        npc_state.halt_pc);
    if (npc_state.halt_ret != 0)
      IFDEF(CONFIG_ITRACE, display_inst());
    // fall through
  case NPC_QUIT:
    // statistic();
    printf("npc_state=NPC_QUIT\n");
  }
}
