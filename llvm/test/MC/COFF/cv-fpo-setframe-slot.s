# RUN: llvm-mc -filetype=asm < %s -triple i686-windows-msvc | FileCheck %s --check-prefix=ASM
# RUN: llvm-mc -filetype=obj < %s -triple i686-windows-msvc | llvm-readobj --codeview - | FileCheck %s --check-prefix=OBJ

# The second value of .cv_fpo_setframe means that the frame register points to
# copies of the old frame pointer and the return address. The address of the
# originals is stored this number of bytes below the frame register.

.globl _foo
_foo:
	.cv_fpo_proc _foo 4
	pushl	%ebp
	.cv_fpo_pushreg %ebp
	movl	%esp, %ebp
	.cv_fpo_setframe %ebp
	andl	$-64, %esp
	pushl	4(%ebp)
	pushl	(%ebp)
	pushl	%ebp
	leal	4(%esp), %ebp
	.cv_fpo_setframe %ebp, 4
	.cv_fpo_stackalloc 4
	pushl	%ebx
	.cv_fpo_pushreg %ebx
	.cv_fpo_endprologue

	# ASM:      movl	%esp, %ebp
	# ASM-NEXT: .cv_fpo_setframe	%ebp{{$}}
	# ASM:      leal	4(%esp), %ebp
	# ASM-NEXT: .cv_fpo_setframe	%ebp, 4{{$}}

	popl	%ebx
	movl	-4(%ebp), %esp
	popl	%ebp
	retl
	.cv_fpo_endproc

	.section	.debug$S,"dr"
	.p2align	2
	.long	4                       # Debug section magic
	.cv_fpo_data _foo
	.cv_stringtable

	# OBJ:      $T0 $ebp 4 + =
	# OBJ-NEXT: $eip $T0 ^ =
	# OBJ-NEXT: $esp $T0 4 + =
	# OBJ-NEXT: $ebp $T0 4 - ^ =
	# OBJ:      $T0 $ebp 4 + =
	# OBJ-NEXT: $eip $T0 ^ =
	# OBJ-NEXT: $esp $ebp 4 - ^ 8 + =
	# OBJ-NEXT: $ebp $T0 4 - ^ =
	# OBJ:      $T0 $ebp 4 + =
	# OBJ-NEXT: $eip $T0 ^ =
	# OBJ-NEXT: $esp $ebp 4 - ^ 8 + =
	# OBJ-NEXT: $ebp $T0 4 - ^ =
	# OBJ-NEXT: $ebx $T0 12 - ^ =
