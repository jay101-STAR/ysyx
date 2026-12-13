#!/usr/bin/env bash
set -euo pipefail
ulimit -c 0

npc_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
workbench_dir=$(cd -- "$npc_dir/.." && pwd)
test_dir="$npc_dir/tests/trace"
output_dir="$npc_dir/build/trace-tests"
binary="$npc_dir/obj_dir/Vysyx_24090013_top"
prefix=${CROSS_COMPILE:-riscv64-linux-gnu-}
export AM_HOME=${AM_HOME:-"$workbench_dir/abstract-machine"}
export NPC_HOME="$npc_dir"
export CCACHE_DIR=${CCACHE_DIR:-"$workbench_dir/.cache/ccache"}
mkdir -p "$output_dir" "$CCACHE_DIR"

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

for tool in "${prefix}gcc" "${prefix}objcopy" "${prefix}objdump" timeout; do
  command -v "$tool" >/dev/null || fail "missing tool: $tool"
done

compile_test() {
  local name=$1
  "${prefix}gcc" -march=rv32e -mabi=ilp32e -nostdlib -static \
    -Wl,--no-relax,--build-id=none,-Ttext=0x80000000,-e,_start \
    "$test_dir/$name.S" -o "$output_dir/$name.elf"
  "${prefix}objcopy" -O binary "$output_dir/$name.elf" "$output_dir/$name.bin"
}

run_good() {
  local name=$1 image=$2
  shift 2
  mkdir -p "$output_dir/$name"
  if ! (cd "$output_dir/$name" && timeout 10s "$binary" -b \
      -l "$output_dir/$name/trace.log" "$@" "$image") \
      >"$output_dir/$name/output.log" 2>&1; then
    fail "$name: execution failed; see $output_dir/$name/output.log"
  fi
  rg -q 'HIT GOOD TRAP' "$output_dir/$name/output.log" || fail "$name: no GOOD TRAP"
}

check_itrace() {
  local name=$1 elf=$2 count=$3
  test "$(rg -c '^itrace:' "$output_dir/$name/trace.log")" = "$count" ||
    fail "$name: wrong instruction count"
  # Verify each recorded PC/machine-code pair against the compiled ELF.
  "${prefix}objdump" -d "$elf" >"$output_dir/$name/disassembly.txt"
  awk '
    NR == FNR {
      if ($1 ~ /^[0-9a-f]+:$/ && length($2) == 8) {
        addr = $1; sub(/:$/, "", addr); code["0x" addr ":"] = $2;
      }
      next;
    }
    /^itrace:/ { if (!($2 in code) || code[$2] != $3) exit 1; }
  ' "$output_dir/$name/disassembly.txt" "$output_dir/$name/trace.log" ||
    fail "$name: PC/instruction mismatch"
  rg -q '^itrace: .*  ebreak$' "$output_dir/$name/trace.log" || fail "$name: no EBREAK record"
}

echo 'Building dummy image...'
make -s -C "$workbench_dir/am-kernels/tests/cpu-tests" ARCH=riscv32e-npc ALL=dummy \
  >"$output_dir/dummy-build.log" 2>&1 || fail 'dummy build failed'
if rg -q '\*\*\*FAIL\*\*\*' "$workbench_dir/am-kernels/tests/cpu-tests/.result"; then
  fail "dummy build failed; see $output_dir/dummy-build.log"
fi
dummy="$workbench_dir/am-kernels/tests/cpu-tests/build/dummy-riscv32e-npc"
run_good dummy "$dummy.bin" -e "$dummy.elf"
check_itrace dummy "$dummy.elf" 13
diff -u <(printf '%s\n' \
  'ftrace: 0x8000000c: call [_trm_init@0x80000018]' \
  'ftrace: 0x80000028:   call [main@0x80000010]' \
  'ftrace: 0x80000014:   ret [main]') \
  <(rg '^ftrace:' "$output_dir/dummy/trace.log") || fail 'dummy: wrong ftrace'
echo 'PASS: dummy itrace/ftrace'

for name in nested tail; do
  compile_test "$name"
  run_good "$name" "$output_dir/$name.bin" -e "$output_dir/$name.elf"
  count=13
  if [[ "$name" == tail ]]; then count=12; fi
  check_itrace "$name" "$output_dir/$name.elf" "$count"
  diff -u "$test_dir/$name.expected" <(rg '^ftrace:' "$output_dir/$name/trace.log") ||
    fail "$name: wrong function sequence or indentation"
  echo "PASS: $name"
done

run_good no-elf "$output_dir/nested.bin"
check_itrace no-elf "$output_dir/nested.elf" 13
if rg -q '^ftrace:' "$output_dir/no-elf/trace.log"; then fail 'no-elf: unexpected ftrace'; fi
echo 'PASS: no ELF'

"${prefix}objcopy" --strip-all "$output_dir/nested.elf" "$output_dir/stripped.elf"
run_good stripped "$output_dir/nested.bin" -e "$output_dir/stripped.elf"
check_itrace stripped "$output_dir/nested.elf" 13
if rg -q '^ftrace:' "$output_dir/stripped/trace.log"; then fail 'stripped: unexpected ftrace'; fi
echo 'PASS: ELF without symbols'

run_bad() {
  local name=$1 elf=$2 message=$3 status
  mkdir -p "$output_dir/$name"
  if (cd "$output_dir/$name" && timeout 10s "$binary" -b -e "$elf" \
      "$output_dir/nested.bin") >"$output_dir/$name/output.log" 2>&1; then
    fail "$name: invalid ELF accepted"
  else
    status=$?
  fi
  test "$status" -ne 124 && test "$status" -ne 137 || fail "$name: timeout"
  rg -q "$message" "$output_dir/$name/output.log" || fail "$name: missing useful error message"
  if rg -q 'HIT GOOD TRAP' "$output_dir/$name/output.log"; then fail "$name: false success"; fi
  echo "PASS: $name"
}

run_bad missing-elf "$output_dir/does-not-exist.elf" 'Can not open ELF'
run_bad invalid-elf "$output_dir/nested.bin" 'Expected a little-endian RISC-V ELF32'
head -c 20 "$output_dir/nested.elf" >"$output_dir/truncated.elf"
run_bad truncated-elf "$output_dir/truncated.elf" 'ELF section outside file'
echo "All 8 trace checks passed. Logs: $output_dir"
