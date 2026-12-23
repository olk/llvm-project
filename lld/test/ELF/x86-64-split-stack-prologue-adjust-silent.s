# REQUIRES: x86
# RUN: llvm-mc -filetype=obj -triple=x86_64-unknown-linux %s -o %t1.o
# RUN: llvm-mc -filetype=obj -triple=x86_64-unknown-linux %p/Inputs/x86-64-split-stack-main.s -o %t2.o

# RUN: ld.lld --defsym __morestack=0x100 --defsym __morestack_non_split=0x200 %t1.o %t2.o -o %t
# RUN: llvm-objdump -d %t 2>&1 | FileCheck %s

# An unknown prologue ordinarily gives a match failure, except that this
# object file includes a .note.GNU-no-split-stack section, which tells the
# linker to expect functions without a stack check, and therefore not error.

# CHECK:      <no_split_stack>:
# CHECK-NEXT:   pushq %rbp

	.text

	.global	no_split_stack
	.type	no_split_stack,@function
no_split_stack:
	push %rbp
	mov %rsp,%rbp
	callq non_split
	leaveq
	retq

	.size no_split_stack,. - no_split_stack
	.section .note.GNU-split-stack,"",@progbits
	.section .note.GNU-no-split-stack,"",@progbits
