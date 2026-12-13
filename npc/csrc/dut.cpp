#include <dlfcn.h>

#include "../include/difftest.h"
#include "../include/isa.h"
#include "../include/paddr.h"
#include "../include/utils.h"

extern riscv32_CPU_state npc;

void (*ref_difftest_memcpy)(paddr_t addr, void *buf, size_t n,
                            bool direction) = NULL;
void (*ref_difftest_regcpy)(void *dut, bool direction) = NULL;
void (*ref_difftest_exec)(uint64_t n) = NULL;

void init_difftest(char *ref_so_file, long img_size, int port) {
  if (ref_so_file == nullptr) {
    return;
  }

  void *handle;
  handle = dlopen(ref_so_file, RTLD_LAZY);
  Assert(handle != nullptr, "failed to load REF '%s': %s", ref_so_file,
         dlerror());

  ref_difftest_memcpy = reinterpret_cast<decltype(ref_difftest_memcpy)>(
      dlsym(handle, "difftest_memcpy"));
  assert(ref_difftest_memcpy);

  ref_difftest_regcpy = reinterpret_cast<decltype(ref_difftest_regcpy)>(
      dlsym(handle, "difftest_regcpy"));
  assert(ref_difftest_regcpy);

  ref_difftest_exec = reinterpret_cast<decltype(ref_difftest_exec)>(
      dlsym(handle, "difftest_exec"));
  assert(ref_difftest_exec);

  // ref_difftest_raise_intr = dlsym(handle, "difftest_raise_intr");
  // assert(ref_difftest_raise_intr);

  void (*ref_difftest_init)(int) = nullptr;
  ref_difftest_init = reinterpret_cast<decltype(ref_difftest_init)>(
      dlsym(handle, "difftest_init"));
  assert(ref_difftest_init);

  Log("Initializing DiffTest reference: %s", ref_so_file);

  ref_difftest_init(port);
  ref_difftest_memcpy(RESET_VECTOR, guest_to_host(RESET_VECTOR), img_size,
                      DIFFTEST_TO_REF);
  ref_difftest_regcpy(&npc, DIFFTEST_TO_REF);
}
const char *ref_regs[] = {"$0", "ra", "sp",  "gp",  "tp", "t0", "t1", "t2",
                          "s0", "s1", "a0",  "a1",  "a2", "a3", "a4", "a5",
                          "a6", "a7", "s2",  "s3",  "s4", "s5", "s6", "s7",
                          "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};

bool isa_difftest_checkregs(riscv32_CPU_state *ref_r, vaddr_t pc) {
  if (ref_r->pc != npc.pc) {
    printf("\33[1;33m[difftest]\33[0m  \33[1;31mpc\33[0m  dut:0x%08x   "
           "ref:0x%08x instruction pc:0x%08x\n",
           npc.pc, ref_r->pc, pc);
    return false;
  }

  // check general purpose registers
  for (int i = 0; i < 32; i++)
    if (npc.gpr[i] != ref_r->gpr[i]) {
      printf("\33[1;33m[difftest]\33[0m  \33[1;31m%s\33[0m  dut:0x%08x   "
             "ref:0x%08x instruction pc:0x%08x\n",
             ref_regs[i], npc.gpr[i], ref_r->gpr[i], pc);
      return false;
    }

  return true;
  /* return false; */
}

static void checkregs(riscv32_CPU_state *ref, vaddr_t pc) {
  if (!isa_difftest_checkregs(ref, pc)) {
    npc_state.state = NPC_ABORT;
    npc_state.halt_pc = pc;
    isa_reg_display();
  }
}

void difftest_step(vaddr_t pc) {
  if (ref_difftest_exec == nullptr) {
    return;
  }
  riscv32_CPU_state ref_r{};

  // if (skip_dut_nr_inst > 0) {
  //   ref_difftest_regcpy(&ref_r, DIFFTEST_TO_DUT);
  //   if (ref_r.pc == npc) {
  //     skip_dut_nr_inst = 0;
  //     checkregs(&ref_r, npc);
  //     return;
  //   }
  //   skip_dut_nr_inst--;
  //   if (skip_dut_nr_inst == 0)
  //     panic("can not catch up with ref.pc = " FMT_WORD " at pc = " FMT_WORD,
  //           ref_r.pc, pc);
  //   return;
  // }
  //
  // if (is_skip_ref) {
  //   // to skip the checking of an instruction, just copy the reg state to
  //   // reference design
  //   ref_difftest_regcpy(&cpu, DIFFTEST_TO_REF);
  //   is_skip_ref = false;
  //   return;
  // }
  //
  ref_difftest_exec(1);
  ref_difftest_regcpy(&ref_r, DIFFTEST_TO_DUT);

  checkregs(&ref_r, pc);
}
