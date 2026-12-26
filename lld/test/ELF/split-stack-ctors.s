# REQUIRES: x86
## Up to GCC 11, the constructor of the split-stack runtime in libgcc is in
## .ctors.65535. Move it to .init_array, because the startup files usually do not
## run .ctors. Do not move other .ctors sections.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=x86_64 a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=x86_64 morestack.s -o morestack.o
# RUN: ld.lld a.o morestack.o -o out
# RUN: llvm-readelf -d -x .ctors -x .init_array out | FileCheck %s
# RUN: ld.lld -pie a.o morestack.o -o out.pie
# RUN: llvm-readelf -d -x .ctors -x .init_array out.pie | FileCheck %s --check-prefixes=CHECK,PIE

# RUN: ld.lld -r a.o morestack.o -o out.ro
# RUN: llvm-readelf -S out.ro | FileCheck %s --check-prefix=RELOCATABLE

## The linker script decides if there is one.
# RUN: ld.lld -T ctors.lds a.o morestack.o -o out.lds
# RUN: llvm-readelf -x .ctors -x .init_array out.lds | FileCheck %s --check-prefix=SCRIPT

# PIE:        (INIT_ARRAY)
# PIE:        (INIT_ARRAYSZ) 24 (bytes)
# CHECK:      Hex dump of section '.ctors':
# CHECK-NEXT: 0x{{[0-9a-f]+}} 01000000 00000000 02000000 00000000 .
# CHECK-NOT:  0x
# CHECK:      Hex dump of section '.init_array':
# CHECK-NEXT: 0x{{[0-9a-f]+}} 03000000 00000000 04000000 00000000 .
# CHECK-NEXT: 0x{{[0-9a-f]+}} 05000000 00000000 .
# CHECK-NOT:  0x

# RELOCATABLE:      ] .ctors.65535 PROGBITS   {{[0-9a-f]+}} {{[0-9a-f]+}} 000018
# RELOCATABLE-NEXT: ] .init_array  INIT_ARRAY {{[0-9a-f]+}} {{[0-9a-f]+}} 000008

# SCRIPT:      Hex dump of section '.ctors':
# SCRIPT-NEXT: 0x{{[0-9a-f]+}} 01000000 00000000 02000000 00000000 .
# SCRIPT-NEXT: 0x{{[0-9a-f]+}} 03000000 00000000 04000000 00000000 .
# SCRIPT:      Hex dump of section '.init_array':
# SCRIPT-NEXT: 0x{{[0-9a-f]+}} 05000000 00000000 .

#--- a.s
.globl _start
_start:
  call __stack_split_initialize

.section .ctors,"aw",@progbits
  .quad 1
.section .ctors.65535,"aw",@progbits
  .quad 2
.section .init_array,"aw",@init_array
  .quad 5

#--- morestack.s
.globl __stack_split_initialize
.hidden __stack_split_initialize
__stack_split_initialize:
  ret

.section .ctors.65535,"aw",@progbits
  .quad 3
  .quad 4

#--- ctors.lds
SECTIONS {
  .ctors : { *(.ctors .ctors.*) }
}
