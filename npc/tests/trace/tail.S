.section .text
.option norvc
.option norelax
.globl _start
.type _start, @function
_start:
  jal ra, caller
  jal t0, alternate
  addi a0, zero, 0
  ebreak
.size _start, .-_start

.type caller, @function
caller:
  jal zero, direct_tail
.size caller, .-caller

.type direct_tail, @function
direct_tail:
  jal zero, .Linside
  addi a0, zero, 99
.Linside:
  lui t1, %hi(indirect_tail)
  addi t1, t1, %lo(indirect_tail)
  addi t1, t1, -4
  jalr zero, t1, 4
.size direct_tail, .-direct_tail

.type indirect_tail, @function
indirect_tail:
  ret
.size indirect_tail, .-indirect_tail

.type alternate, @function
alternate:
  jalr zero, t0, 0
.size alternate, .-alternate
