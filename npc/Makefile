MODULE = ysyx_24090013_top
CSRCS = $(shell find $(abspath ./csrc) -name "*.cpp")
VSRCS = $(shell find $(abspath ./vsrc) -name "*.v")
VSRCS += $(shell find $(abspath ./vsrc/*) -name "*.v")
INC_PATH = $(NPC_HOME)/include/
YOSYS_STA_HOME ?= $(abspath ../yosys-sta)
CLK_FREQ_MHZ ?= 10
YOSYS_SDC ?= $(abspath ./constraints/ysyx_24090013_top.sdc)
YOSYS_RTL_FILES := \
  $(abspath ./vsrc/ysyx_24090013_top.v) \
  $(abspath ./vsrc/ysyx_24090013_openmips.v) \
  $(abspath ./vsrc/ysyx_24090013_id.v) \
  $(abspath ./vsrc/ysyx_24090013_ex.v) \
  $(abspath ./vsrc/ysyx_24090013_registerfile.v) \
  $(abspath ./vsrc/ysyx_24090013_instrom.v)
BINARY := ./obj_dir/V$(MODULE)
LIBS = -lreadline   # link the <readline> lib
LIBS += -ldl        # link the <dlfcn> lib
# Verilator already defines this macro in its headers.
LLVM_CXXFLAGS := $(filter-out -D__STDC_FORMAT_MACROS,$(shell llvm-config --cxxflags)) -fPIE
LLVM_LDFLAGS := $(shell llvm-config --ldflags --libs --system-libs)

ARGS ?= -l itrace.log
# IMG from npc.mk
IMG ?=
# Enable with `make run DIFF=1` or `make run-diff`.
DIFF ?= 0
REF_SO ?= $(abspath ../nemu/build/riscv32-nemu-interpreter-so)
REF_ASAN_LIB = $(shell readelf -d "$(REF_SO)" 2>/dev/null | sed -n 's/.*Shared library: \[\(libasan\.so[^]]*\)\].*/\1/p')
# Preload only in the simulator process, never in Make or build tools.
DIFF_ENV = $(if $(filter 1,$(DIFF)),$(if $(REF_ASAN_LIB),env LD_PRELOAD="$(REF_ASAN_LIB)$(if $(LD_PRELOAD),:$(LD_PRELOAD))"))
ARGS_DIFF = $(if $(filter 1,$(DIFF)),-d "$(REF_SO)")
NPC_EXEC = $(DIFF_ENV) $(BINARY) $(ARGS) $(ARGS_DIFF) $(IMG)
.PHONY:sim
sim: waveform.vcd


.PHONY:verilate
verilate: .stamp.verilate


.PHONY:build
build: obj_dir/V$(MODULE)

run-env: $(BINARY) 


.PHONY:run
run: run-env
	@$(if $(filter 1,$(DIFF)),test -f "$(REF_SO)" || { echo "REF library not found: $(REF_SO)" >&2; exit 1; },:)
	$(NPC_EXEC)
	@# gtkwave wave.fst

.PHONY: run-diff
run-diff: override DIFF = 1
run-diff: override ARGS += -b
run-diff: run

.PHONY: test-trace
test-trace: $(BINARY)
	bash tests/trace/run.sh
	
.PHONY:yosys
yosys:
	$(MAKE) -C $(YOSYS_STA_HOME) sta DESIGN=$(MODULE) SDC_FILE=$(YOSYS_SDC) RTL_FILES="$(YOSYS_RTL_FILES)" CLK_FREQ_MHZ=$(CLK_FREQ_MHZ)



waveform.vcd: ./obj_dir/V$(MODULE)
	@echo
	@echo "### SIMULATING ###"
	@./obj_dir/V$(MODULE) #+verilator+rand+reset+2


#This builds our simulation executable from the testbench and the converted sources.
#We tell Make to change the working directory to obj_dir, 
#use the build file named Valu.mk and build the target named Valu
#----------------------------------------------------------------------------------
./obj_dir/V$(MODULE): .stamp.verilate
	@echo
	@echo "### BUILDING SIM ###"
	make -C obj_dir -f V$(MODULE).mk V$(MODULE)


#This converts our .v source to C++ and generates build files 
#for building the simulation executable. 
#We use -Wall to enable all C++ errors, 
#--trace to enable waveform tracing, 
#-cc .v to convert our .v module to C++, 
#and --exe tb_alu.cpp to tell Verilator which file is our C++ testbench.
# -Wno-STMTDLY 避免弹出所有warning
# -Wno-MODDUP 避免“Duplicate declaration”报错
# --top-module $(MODULE) 确定底层模块，否则会将$(VSRCS)中的第一个文件前缀当成顶层模块
#----------------------------------------------------------------------------------
.stamp.verilate: $(VSRCS) $(CSRCS) Makefile
	@echo
	@echo "### VERILATING ###"
	verilator -Wno-STMTDLY -Wno-MODDUP --trace --top-module $(MODULE) -cc $(VSRCS) --exe $(CSRCS) -I$(INC_PATH) -I/home/jay/Desktop/ics2024/ysyx-workbench/npc/vsrc -CFLAGS "$(LLVM_CXXFLAGS)" -LDFLAGS "$(LLVM_LDFLAGS)"
	@echo "LIBS +=$(LIBS)" >> ./obj_dir/V$(MODULE).mk   
	@touch .stamp.verilate


#Note that there is an aditional make lint target, 
#which calls Verilator with --lint-only. 
#This is useful to quickly parse your Verilog/SystemVerilog source files 
#and check for problems. 
#This can be used to check over your sources even if you’re not using Verilator for simulating.
#----------------------------------------------------------------------------------
.PHONY:lint
lint: $(MODULE).v
	#-lint-only- 告诉 Verilator 进行 lint 但不生成任何仿真输出]
	verilator --lint-only $(MODULE).v


.PHONY: clean
clean:
	rm -rf .stamp.*;
	rm -rf ./obj_dir
	rm -rf wave.vcd
	rm -rf wave.fst.hier
	rm -rf wave.fst	
