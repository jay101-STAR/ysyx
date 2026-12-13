#include "../include/common.h"
#include "../include/difftest.h"
#include "../include/isa.h"
#include "../include/utils.h"
#include "Vysyx_24090013_top__Dpi.h"
#include "svdpi.h"
#include "verilated_dpi.h"
#include "verilated_vcd_c.h"
#include <Vysyx_24090013_top.h>
#include <assert.h>
#include <cstdint>
#include <cstdio>
#include <numeric>
#include <stdlib.h>
#include <verilated.h>

#define HIT_TRAP 0
#define HIT_GOOD_TRAP 1
#define HIT_BAD_TRAP 2
#define ABORT 3

// 导出VCD波形需要加这一句
VerilatedVcdC *tfp = new VerilatedVcdC();
vluint64_t main_time = 0; // initial 仿真时间
Vysyx_24090013_top *ysyx_24090013_top =
    new Vysyx_24090013_top("ysyx_24090013_top");

extern void sdb_mainloop();
void init_monitor(int, char *[]);
riscv32_CPU_state npc{};

void single_cycle(Vysyx_24090013_top *ysyx_24090013_top) {
  ysyx_24090013_top->clk = 0;
  ysyx_24090013_top->eval();
  tfp->dump(main_time);
  main_time++;
  ysyx_24090013_top->clk = 1;
  ysyx_24090013_top->eval();
  tfp->dump(main_time);
  main_time++;
}

void reset(int n, Vysyx_24090013_top *ysyx_24090013_top) {
  ysyx_24090013_top->rst = 1;
  while (n-- > 0)
    single_cycle(ysyx_24090013_top);
  ysyx_24090013_top->rst = 0;
}

int pc_value;
extern "C" void get_pc_value(int pc_value_from_pcmodule) {
  pc_value = pc_value_from_pcmodule;
}

uint32_t *cpu_gpr = NULL;
extern "C" void set_gpr_ptr(const svOpenArrayHandle r) {
  cpu_gpr = (uint32_t *)(((VerilatedDpiOpenVar *)r)->datap());
}

void update_npc_state() {
  assert(cpu_gpr != nullptr);
  memcpy(npc.gpr, cpu_gpr, sizeof(npc.gpr));
  npc.pc = static_cast<uint32_t>(pc_value);
}

// 一个输出RTL中通用寄存器的值的示例
void dump_gpr() {
  int i;
  for (i = 0; i < 32; i++) {
    printf("gpr[%d] = 0x%x\n", i, cpu_gpr[i]);
  }
}

/* int target_value[32]; */
/* extern "C" void initialize_target_value() { */
/*     for (int i = 0; i < 32; ++i) { */
/*         target_value[i] = 1; */
/*     } */
/* } */
/* extern "C" void get_register_value(int reg_num,int source_value){ */
/* 	if( reg_num >=0 && reg_num <=31) { */
/* 		target_value[reg_num] = source_value; */
/*         printf(" Invalid register number %x\n", target_value[28]); */
/* 	} */
/* 	else  { */
/*         printf("Error: Invalid register number %d\n", reg_num); */
/*     } */
/* } */

int a = 0;
extern "C" void ebreak(int situation, int inst) {
  npc_state.halt_pc = pc_value;
  npc_state.halt_ret = cpu_gpr[10];
  dump_gpr();
  if (a == 0) {
    switch (situation) {
    case HIT_TRAP:
      if (cpu_gpr[10] == 0) {
        printf("\33[1;32m HIT GOOD TRAP \33[0m at inst = 0x%08x   \n", inst);
      } else {
        printf("\33[1;31m HIT BAD TRAP \33[0m at inst = 0x%08x   \n", inst);
      }
      npc_state.state = NPC_END;
      break;
    case HIT_BAD_TRAP:
      printf("\33[1;31m HIT BAD TRAP \33[0m at inst = 0x%08x   \n", inst);
      break;

    case ABORT:
      npc_state.state = NPC_ABORT;

    default:
      printf("\33[1;31m ABORT \33[0m at inst = 0x%08x   \n", inst);
      break;
    }
    a = 1;
  } else {
    a = 1;
  }
  Verilated::gotFinish(true);
}

static void init_verilator() {

  Verilated::traceEverOn(true);
  ysyx_24090013_top->trace(tfp, 99);
  tfp->open("wave.vcd");
}
int main(int argc, char **argv) {

  init_verilator();

  init_monitor(argc, argv);

  /* initialize_target_value(); */
  sdb_mainloop();

  // while (!Verilated::gotFinish()) {
  //   /* contextp->timeInc(1); */
  //   ysyx_24090013_top->eval();
  //   single_cycle(ysyx_24090013_top);
  // }
  // single_cycle(ysyx_24090013_top);
  ysyx_24090013_top->final();
  tfp->close();
  /* delete contextp; */
  delete tfp;
  close_log();
  return (npc_state.state == NPC_ABORT ||
          (npc_state.state == NPC_END && npc_state.halt_ret != 0))
             ? 1
             : 0;
}

/* #include<stdio.h> */
/* #include<stdlib.h> */
/* #include<assert.h> */
/* #include<Vysyx_24090013_top.h> */
/* #include<verilated.h> */
/* #include"verilated_fst_c.h" */
/* #include"svdpi.h" */
/* #include"Vysyx_24090013_top__Dpi.h" */

/* #define HIT_GOOD_TRAP 1 */
/* #define HIT_BAD_TRAP  2 */
/* #define ABORT         3 */

/*  VerilatedFstC* tfp = new VerilatedFstC(); */
/*  vluint64_t main_time = 0;  //initial 仿真时间 */
/* void single_cycle(Vysyx_24090013_top* ysyx_24090013_top){ */
/* 	ysyx_24090013_top->clk = 0;
 * ysyx_24090013_top->eval();tfp->dump(main_time);  main_time++; */
/* 	ysyx_24090013_top->clk = 1;
 * ysyx_24090013_top->eval();tfp->dump(main_time);  main_time++; */
/* } */

/* void reset(int n,Vysyx_24090013_top* ysyx_24090013_top){ */
/* 	ysyx_24090013_top->rst = 1; */
/* 	while(n -- >0) single_cycle(ysyx_24090013_top); */
/* 	ysyx_24090013_top->rst = 0; */
/* } */
/* extern void ebreak(int situation,int inst) { */
/* 	switch(situation){ */
/* 	    case HIT_GOOD_TRAP: */
/* 	      printf("\33[1;32m HIT GOOD TRAP \33[0m at inst = 0x%08x   ",
 * inst); */
/* 	      break; */

/* 	    case HIT_BAD_TRAP: */
/* 	      printf("\33[1;32m HIT GOOD TRAP \33[0m at inst = 0x%08x   ",
 * inst); */
/* 	      break; */

/* 	    case ABORT: */

/* 	    default: */
/* 	      printf("\33[1;32m HIT GOOD TRAP \33[0m at inst = 0x%08x   ",
 * inst); */
/* 	      break; */
/* 	} */
/* 	Verilated::gotFinish(true); */

/* } */
/* int main(int argc,char** argv){ */
/*  VerilatedContext* contextp = new VerilatedContext; */
/*  contextp->commandArgs(argc,argv); */
/*  Vysyx_24090013_top* ysyx_24090013_top = new Vysyx_24090013_top{contextp}; */
/*  Verilated::traceEverOn(true); */
/*  ysyx_24090013_top->trace(tfp,99); */
/*  tfp->open("wave.fst"); */
/*  reset(10,ysyx_24090013_top); */
/*  /1* contextp->debug(0); *1/ */
/* while(!Verilated::gotFinish()){ */
/* 	/1* contextp->timeInc(1); *1/ */
/* 	ysyx_24090013_top->eval(); */
/* 	single_cycle(ysyx_24090013_top); */

/*  } */
/* single_cycle(ysyx_24090013_top); */
/* tfp->close(); */
/* delete contextp; */
/* delete tfp; */
/* return 0; */
/* } */
