// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Prototypes for DPI import and export functions.
//
// Verilator includes this file in all generated .cpp files that use DPI functions.
// Manually include this file where DPI .c import functions are declared to ensure
// the C functions match the expectations of the DPI imports.

#ifndef VERILATED_VYSYX_24090013_TOP__DPI_H_
#define VERILATED_VYSYX_24090013_TOP__DPI_H_  // guard

#include "svdpi.h"

#ifdef __cplusplus
extern "C" {
#endif


    // DPI IMPORTS
    // DPI import at /home/jay/Desktop/ics2024/ysyx-workbench/npc/vsrc/ysyx_24090013_id.v:22:32
    extern void ebreak(int station, int inst);
    // DPI import at /home/jay/Desktop/ics2024/ysyx-workbench/npc/vsrc/ysyx_24090013_pc.v:13:32
    extern void get_pc_value(int station);
    // DPI import at /home/jay/Desktop/ics2024/ysyx-workbench/npc/vsrc/ysyx_24090013_registerfile.v:32:39
    extern void set_gpr_ptr(const svOpenArrayHandle a);

#ifdef __cplusplus
}
#endif

#endif  // guard
