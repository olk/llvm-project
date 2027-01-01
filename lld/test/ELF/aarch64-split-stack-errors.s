# REQUIRES: aarch64
## A split-stack function that calls code without -fsplit-stack has to have a
## stack check that lld knows, if its file has no .note.GNU-no-split-stack
## section. That section does not excuse functions that call __morestack.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=aarch64 runtime.s -o runtime.o
# RUN: llvm-mc -filetype=obj -triple=aarch64 a.s -o a.o
# RUN: not ld.lld -e 0 a.o runtime.o -o /dev/null 2>&1 | FileCheck %s --implicit-check-not=error: --check-prefixes=CHECK,NOCHECK
# RUN: cat a.s no-split.s > b.s && llvm-mc -filetype=obj -triple=aarch64 b.s -o a.o
# RUN: not ld.lld -e 0 a.o runtime.o -o /dev/null 2>&1 | FileCheck %s --implicit-check-not=error:

# NOCHECK: error: a.o:(.text): no_check (with -fsplit-stack) calls non_split (without -fsplit-stack), but couldn't adjust its prologue
# CHECK: error: a.o:(.text): other_limit (with -fsplit-stack) calls non_split (without -fsplit-stack), but couldn't adjust its prologue
# CHECK: error: a.o:(.text): other_comparison (with -fsplit-stack) calls non_split (without -fsplit-stack), but couldn't adjust its prologue
# CHECK: error: a.o:(.text): other_branch (with -fsplit-stack) calls non_split (without -fsplit-stack), but couldn't adjust its prologue
# CHECK: error: a.o:(.text): late_check (with -fsplit-stack) calls non_split (without -fsplit-stack), but couldn't adjust its prologue
# CHECK: error: a.o:(.text): truncated (with -fsplit-stack) calls non_split (without -fsplit-stack), but couldn't adjust its prologue

## lld does not change functions without a stack check.
# RUN: cat no-check.s no-split.s > c.s && llvm-mc -filetype=obj -triple=aarch64 c.s -o c.o
# RUN: ld.lld -e 0 c.o runtime.o -o out
# RUN: llvm-objdump -d --no-show-raw-insn --no-print-imm-hex out | FileCheck %s --check-prefix=SAME
# SAME-LABEL: <no_check>:
# SAME-NEXT:    sub x10, sp, #32{{$}}
# SAME-NEXT:    mrs x16, TPIDR_EL0
# SAME-NEXT:    ldr x16, [x16, #8]
# SAME-NEXT:    cmp x10, x16
# SAME-NEXT:    b.lo

## A function without a symbol, for example after "strip --strip-unneeded".
# RUN: llvm-mc -filetype=obj -triple=aarch64 no-symbol.s -o no-symbol.o
# RUN: not ld.lld -e 0 no-symbol.o runtime.o -o /dev/null 2>&1 | FileCheck %s --implicit-check-not=error: --check-prefix=NOSYMBOL
# NOSYMBOL: error: no-symbol.o:(.text.split): a function without a symbol (with -fsplit-stack) calls non_split (without -fsplit-stack), so couldn't adjust its prologue

## __morestack_non_split is in the section .text.
# RUN: llvm-mc -filetype=obj -triple=aarch64 small.s -o small.o
# RUN: ld.lld -e 0 small.o runtime.o -o out
# RUN: llvm-nm out | FileCheck %s --check-prefix=CREATED
# CREATED: t __morestack_non_split
# RUN: echo 'SECTIONS { .text : { *(.text.*) } /DISCARD/ : { *(.text) } }' > discard.lds
# RUN: not ld.lld -T discard.lds -e 0 small.o runtime.o -o /dev/null 2>&1 | FileCheck %s --implicit-check-not=error: --check-prefix=DISCARD
# DISCARD: error: the linker script discards the section .text of __morestack_non_split

# RUN: not ld.lld -r a.o runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=RELOCATABLE
# RELOCATABLE: error: {{.*}}cannot mix split-stack and non-split-stack in a relocatable link

#--- no-check.s
.globl no_check
.type no_check,@function
no_check:
  sub x10, sp, #32
  mrs x16, tpidr_el0
  ldr x16, [x16, #8]
  cmp x10, x16
  b.lo 1f
  bl non_split
1:
  ret
.size no_check, .-no_check
.section .note.GNU-split-stack,"",@progbits

#--- a.s
.macro func name, sub, limit, cmp, branch
.globl \name
.type \name,@function
\name:
  \sub
  mrs x16, tpidr_el0
  \limit
  \cmp
  \branch
1:
  bl non_split
  ret
2:
  adr x12, 3f
  b __morestack
3:
  b 1b
.size \name, .-\name
.endm

.globl no_check
.type no_check,@function
no_check:
  bl non_split
  ret
.size no_check, .-no_check

func other_limit, "sub x10, sp, #32", "ldr x16, [x16, #16]", "cmp x10, x16", "b.lo 2f"
func other_comparison, "sub x10, sp, #32", "ldr x16, [x16, #8]", "cmp x16, x10", "b.lo 2f"
func other_branch, "sub x10, sp, #32", "ldr x16, [x16, #8]", "cmp x10, x16", "b.ls 2f"

.globl late_check
.type late_check,@function
late_check:
  cbz x0, 1f
  sub x10, sp, #32
  mrs x16, tpidr_el0
  ldr x16, [x16, #8]
  cmp x10, x16
  b.hs 1f
  adr x12, 1f
  b __morestack
1:
  bl non_split
  ret
.size late_check, .-late_check

.globl truncated
.type truncated,@function
truncated:
  b __morestack
  bl non_split
  sub x10, sp, #32
  mrs x16, tpidr_el0
  ldr x16, [x16, #8]
  cmp x10, x16
.size truncated, .-truncated

.section .note.GNU-split-stack,"",@progbits

#--- no-symbol.s
## Code without a stack check and without a symbol is no problem.
.text
  bl non_split
.section .text.split,"ax",@progbits
  sub x10, sp, #32
  mrs x16, tpidr_el0
  ldr x16, [x16, #8]
  cmp x10, x16
  b.hs 1f
  adr x12, 1f
  b __morestack
1:
  bl non_split
  ret
.section .note.GNU-split-stack,"",@progbits

#--- small.s
.section .text.small,"ax",@progbits
.globl small
.type small,@function
small:
  mrs x16, tpidr_el0
  ldr x16, [x16, #8]
  cmp sp, x16
  b.hs 1f
  sub x10, sp, #32
  adr x12, 1f
  b __morestack
1:
  bl non_split
  ret
.size small, .-small
.section .note.GNU-split-stack,"",@progbits

#--- no-split.s
.section .note.GNU-no-split-stack,"",@progbits

#--- runtime.s
.section .text.runtime,"ax",@progbits
.globl non_split
.type non_split,@function
non_split:
  ret

.globl __morestack
__morestack:
  ret
