#include "../include/isa.h"
extern uint32_t *cpu_gpr;
extern int pc_value;
const char *regs[] = {"$0", "ra", "sp",  "gp",  "tp", "t0", "t1", "t2",
                      "s0", "s1", "a0",  "a1",  "a2", "a3", "a4", "a5",
                      "a6", "a7", "s2",  "s3",  "s4", "s5", "s6", "s7",
                      "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};

void isa_reg_display() {
  printf("\33[1;31mRegName  Hex_Value       Dec_Value\n\33[0m");
  printf("\33[1;33m$%s\t\33[0m 0x%08x\t %010u\n", "pc", pc_value, pc_value);
  for (int i = 0; i < 32; i++) {
    printf("\33[1;33m$%s\t \33[0m", regs[i]);
    printf("0x%08x\t %010u\n", cpu_gpr[i], cpu_gpr[i]);
  }
}
