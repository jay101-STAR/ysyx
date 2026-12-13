#ifndef NPC_TRACE_H
#define NPC_TRACE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void trace_inst(int pc, int inst, int next_pc);

#ifdef __cplusplus
}
#endif

void parse_elf(const char *elf_file);
void ftrace_call(uint32_t pc, uint32_t func_addr, bool is_tail);
void ftrace_ret(uint32_t pc);

#endif
