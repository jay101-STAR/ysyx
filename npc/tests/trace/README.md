# NPC 指令与函数跟踪回归测试

在 `npc/` 下执行：

```bash
make test-trace
```

需要 Verilator、LLVM 开发库、`llvm-config`、`rg`、`timeout` 和支持 RV32E
的 RISC-V GCC/objcopy/objdump。默认工具前缀为 `riscv64-linux-gnu-`，可用
`CROSS_COMPILE=/path/to/riscv32-unknown-elf-` 替换。缓存权限受限时，先设置
`CCACHE_DIR` 为工作区内的目录；测试脚本会为自身启动的编译设置默认缓存。

测试结果位于 `npc/build/trace-tests/`，每个用例有独立的输出、文本日志和波形。
不会覆盖平时的 `npc/itrace.log` 或 `npc/wave.vcd`。失败时脚本和 Make 返回非零。

## 覆盖范围

- `dummy`：13 条 itrace 与 ELF 中的机器码匹配，3 条调用/返回记录正确。
- `nested.S`：三层函数调用及逐层返回，精确检查函数名和缩进。
  返回地址保存在 s0/s1，不依赖尚未实现的栈访存；应执行 13 条指令。
- `tail.S`：直接/间接尾调用（含非零 jalr 偏移）、x5 调用与返回，
  普通函数内跳转不被误记为尾调用；应执行 12 条指令。
- 无 ELF：仅 itrace，ftrace 静默关闭。
- 移除符号表的 ELF：程序正常运行，不输出虚构的函数名。
- 不存在的 ELF、非 ELF 文件、截断 ELF：明确报错并以失败状态退出。

这些是跟踪功能测试，不代表完整 RV32E 指令集通过验证。

## 日常使用

在 `am-kernels/tests/cpu-tests/` 下：

```bash
# 默认进入交互调试器，输入 c 执行、q 退出。
# 自动传入当前程序的 ELF，日志默认写入 npc/itrace.log。
make ARCH=riscv32e-npc ALL=dummy run

# 批处理，执行完自动退出。
make ARCH=riscv32e-npc ALL=dummy ARGS="-b -l itrace.log" run
```

命令行的 `ARGS` 会覆盖默认值；传 `ARGS=-b` 时日志输出到终端。
AM 的运行规则仍会自动追加 ELF。若要测试完全不加载 ELF，需要直接调用
NPC，例如在 `npc/` 下：

```bash
make run ARGS="-b -l itrace.log" \
  IMG=../am-kernels/tests/cpu-tests/build/dummy-riscv32e-npc.bin
```

日志文件以写入模式打开，每次运行覆盖旧内容。`Log()` 的普通信息与
`itrace:`、`ftrace:` 共用日志，筛选时可用 `rg '^(itrace|ftrace):' itrace.log`。

## 当前限制

ftrace 使用深度计数，而不是完整调用栈，不校验返回地址。
尾调用仅按“不写链接寄存器且目标匹配已知函数入口”推断，仍可能漏报或误报。
零大小符号可用于入口查找，但无法用于函数内部的范围查找。
无 ELF 或无函数符号时关闭 ftrace；不支持 ELF64 和无节表 ELF。
非法机器码的反汇编失败处理按当前约定暂缓。
