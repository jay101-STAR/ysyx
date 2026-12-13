.section .text
.option norvc
.option norelax
.globl _start
.type _start, @function
_start:
  addi a0, zero, 0
  jal ra, outer
  ebreak
.size _start, .-_start

.type outer, @function
outer:
  addi s0, ra, 0
  jal ra, middle
  addi ra, s0, 0
  ret
.size outer, .-outer

.type middle, @function
middle:
  addi s1, ra, 0
  jal ra, leaf
  addi ra, s1, 0
  ret
.size middle, .-middle

.type leaf, @function
leaf:
  addi t1, zero, 7
  ret
.size leaf, .-leaf
