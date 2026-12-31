// Values that are live across a switch survive, although the other fiber changes
// all registers.

// RUN: %if fiber-switch-x64 %{ %clang_x64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -fcf-protection=full %s -o %t && %t %}
// RUN: %if fiber-switch-x64 %{ %clang_x64 -O2 -mretpoline %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O0 -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fPIC -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fno-omit-frame-pointer -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -fcf-protection=full -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-x86 %{ %clang_x86 -O2 -mretpoline -msse2 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O2 -fomit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-macos-x64 %{ %clang_macos-x64 -O2 -fcf-protection=full %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O2 -fomit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-macos-arm64 %{ %clang_macos-arm64 -O2 -mbranch-protection=standard %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-aarch64 %{ %clang_aarch64 -O2 -mbranch-protection=standard %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O2 -march=rv64gcv %s -o %t && %t %}
// RUN: %if fiber-switch-riscv64 %{ %clang_riscv64 -O2 -fcf-protection=branch -mcf-branch-label-scheme=unlabeled %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 -mlsx %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 -mlasx %s -o %t && %t %}
// RUN: %if fiber-switch-loongarch64 %{ %clang_loongarch64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -march=z13 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -march=z14 %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -mbackchain %s -o %t && %t %}
// RUN: %if fiber-switch-s390x %{ %clang_s390x -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clang_ppc64le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clang_ppc64le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clang_ppc64le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le %{ %clang_ppc64le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64le-power10 %{ %clang_ppc64le -O2 -mcpu=power10 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clang_ppc64be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clang_ppc64be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clang_ppc64be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be %{ %clang_ppc64be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-ppc64be-power10 %{ %clang_ppc64be -O2 -mcpu=power10 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips32le %{ %clang_mips32le -O2 -fno-pic -no-pie %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips32be %{ %clang_mips32be -O2 -fno-pic -no-pie %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clang_mips64le -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clang_mips64le -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clang_mips64le -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips64le %{ %clang_mips64le -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clang_mips64be -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clang_mips64be -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clang_mips64be -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-mips64be %{ %clang_mips64be -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O0 %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O2 %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O2 -fPIC %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O2 -fno-omit-frame-pointer %s -o %t && %t %}
// RUN: %if fiber-switch-sparc64 %{ %clang_sparc64 -O2 -mcpu=ultrasparc %s -o %t && %t %}

#include "Inputs/fiber-switch.h"

static State Main, Fiber;
STACK(Stack);

#ifdef __x86_64__
#define VECTORS(X)                                                             \
  X(0)                                                                         \
  X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14)   \
      X(15)
#define SET_INTEGERS                                                           \
  "mov $-1, %%rax; mov $-1, %%rbx; mov $-1, %%rcx; mov $-1, %%rdx;"            \
  "mov $-1, %%rsi; mov $-1, %%rdi; mov $-1, %%r8; mov $-1, %%r9;"              \
  "mov $-1, %%r10; mov $-1, %%r11; mov $-1, %%r12; mov $-1, %%r13;"            \
  "mov $-1, %%r14; mov $-1, %%r15;"
#define INTEGERS                                                               \
  "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12",   \
      "r13", "r14", "r15"
#elif defined(__aarch64__)
#define VECTORS(X)                                                             \
      X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) \
      X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15) \
      X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23) \
      X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)
// x19 and x29 are preserved by a switch.
#define SET_INTEGERS                                                           \
    "mov x0, #-1; mov x1, #-1; mov x2, #-1; mov x3, #-1;" \
    "mov x4, #-1; mov x5, #-1; mov x6, #-1; mov x7, #-1;" \
    "mov x8, #-1; mov x9, #-1; mov x10, #-1; mov x11, #-1;" \
    "mov x12, #-1; mov x13, #-1; mov x14, #-1; mov x15, #-1;" \
    "mov x16, #-1; mov x17, #-1; mov x18, #-1; mov x20, #-1;" \
    "mov x21, #-1; mov x22, #-1; mov x23, #-1; mov x24, #-1;" \
    "mov x25, #-1; mov x26, #-1; mov x27, #-1; mov x28, #-1;"
#define INTEGERS                                                               \
    "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", \
    "x8", "x9", "x10", "x11", "x12", "x13", "x14", "x15", \
    "x16", "x17", "x18", "x20", "x21", "x22", "x23", "x24", \
    "x25", "x26", "x27", "x28"
#elif defined(__riscv)
#define VECTORS(X)                                                             \
      X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) \
      X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15) \
      X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23) \
      X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)
// s0 and s1 are preserved by a switch.
#ifdef __riscv_vector
#define SET_VR(N) "vmv.v.i v" #N ", -1;"
#define VR(N) , "v" #N
#define SET_VECTORS "vsetvli t0, zero, e8, m1, ta, ma;" VECTORS(SET_VR)
#define CLOBBER_VECTORS VECTORS(VR), "vl", "vtype"
#else
#define SET_VECTORS
#define CLOBBER_VECTORS
#endif
#define SET_INTEGERS                                                           \
    "li ra, -1; li t0, -1; li t1, -1; li t2, -1; li a0, -1; li a1, -1;"       \
    "li a2, -1; li a3, -1; li a4, -1; li a5, -1; li a6, -1; li a7, -1;"       \
    "li s2, -1; li s3, -1; li s4, -1; li s5, -1; li s6, -1; li s7, -1;"       \
    "li s8, -1; li s9, -1; li s10, -1; li s11, -1; li t3, -1; li t4, -1;"     \
    "li t5, -1; li t6, -1;" SET_VECTORS
#define INTEGERS                                                               \
    "ra", "t0", "t1", "t2", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7",   \
    "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "t3", "t4", \
    "t5", "t6" CLOBBER_VECTORS
#elif defined(__loongarch__)
#define VECTORS(X)                                                             \
      X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) \
      X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15) \
      X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23) \
      X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)
// fp (r22) and s8 (r31) are preserved by a switch.
#if defined(__loongarch_asx)
#define SET_VR(N) "xvxor.v $xr" #N ", $xr" #N ", $xr" #N ";"
#define VR(N) , "$xr" #N
#elif defined(__loongarch_sx)
#define SET_VR(N) "vxor.v $vr" #N ", $vr" #N ", $vr" #N ";"
#define VR(N) , "$vr" #N
#else
#define SET_VR(N)
#define VR(N)
#endif
#if defined(__loongarch_sx)
#define SET_VECTORS VECTORS(SET_VR)
#define CLOBBER_VECTORS VECTORS(VR)
#else
#define SET_VECTORS
#define CLOBBER_VECTORS
#endif
#define SET_INTEGERS                                                           \
    "addi.d $r1, $zero, -1; addi.d $r4, $zero, -1; addi.d $r5, $zero, -1;"   \
    "addi.d $r6, $zero, -1; addi.d $r7, $zero, -1; addi.d $r8, $zero, -1;"   \
    "addi.d $r9, $zero, -1; addi.d $r10, $zero, -1; addi.d $r11, $zero, -1;" \
    "addi.d $r12, $zero, -1; addi.d $r13, $zero, -1; addi.d $r14, $zero, -1;"\
    "addi.d $r15, $zero, -1; addi.d $r16, $zero, -1; addi.d $r17, $zero, -1;"\
    "addi.d $r18, $zero, -1; addi.d $r19, $zero, -1; addi.d $r20, $zero, -1;"\
    "addi.d $r23, $zero, -1; addi.d $r24, $zero, -1; addi.d $r25, $zero, -1;"\
    "addi.d $r26, $zero, -1; addi.d $r27, $zero, -1; addi.d $r28, $zero, -1;"\
    "addi.d $r29, $zero, -1; addi.d $r30, $zero, -1;" SET_VECTORS
#define INTEGERS                                                               \
    "r1", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12", "r13",    \
    "r14", "r15", "r16", "r17", "r18", "r19", "r20", "r23", "r24", "r25",    \
    "r26", "r27", "r28", "r29", "r30" CLOBBER_VECTORS
#elif defined(__s390x__)
// r11, r12, r13 and r15 are preserved by a switch.
#ifdef __VX__
#define VECTORS(X)                                                             \
      X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)                                 \
      X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15)                           \
      X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23)                         \
      X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)
#else
#define VECTORS(X)                                                             \
  X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)                                     \
  X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15)
#endif
#define SET_INTEGERS                                                           \
  "lghi 0, -1; lghi 1, -1; lghi 2, -1; lghi 3, -1; lghi 4, -1; lghi 5, -1;"   \
  "lghi 6, -1; lghi 7, -1; lghi 8, -1; lghi 9, -1; lghi 10, -1; lghi 14, -1;"
#define INTEGERS                                                               \
  "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r14"
#elif defined(__powerpc64__)
#define VECTORS(X)                                                             \
  X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)                                      \
  X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15)                                \
  X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23)                              \
  X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)
// r1, r2, r30 and r31 are preserved by a switch. r13 belongs to the thread.
#define SET_INTEGERS                                                           \
  "li 0, -1; li 3, -1; li 4, -1; li 5, -1; li 6, -1; li 7, -1; li 8, -1;"      \
  "li 9, -1; li 10, -1; li 11, -1; li 12, -1; li 14, -1; li 15, -1;"           \
  "li 16, -1; li 17, -1; li 18, -1; li 19, -1; li 20, -1; li 21, -1;"          \
  "li 22, -1; li 23, -1; li 24, -1; li 25, -1; li 26, -1; li 27, -1;"          \
  "li 28, -1; li 29, -1; mtlr 0; mtctr 0; mtcrf 255, 0;"
#define INTEGERS                                                               \
  "r0", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12", "r14",  \
      "r15", "r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23", "r24",    \
      "r25", "r26", "r27", "r28", "r29", "lr", "ctr", "cr0", "cr1", "cr2",     \
      "cr3", "cr4", "cr5", "cr6", "cr7"
#elif defined(__mips__)
#if _MIPS_SIM == _ABI64
#define VECTORS(X)                                                             \
  X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)                                      \
  X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15)                                \
  X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23)                              \
  X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)
#else
// A double needs an even register.
#define VECTORS(X)                                                             \
  X(0) X(2) X(4) X(6) X(8) X(10) X(12) X(14)                                   \
  X(16) X(18) X(20) X(22) X(24) X(26) X(28) X(30)
#endif
#if __mips_isa_rev < 6
#define SET_HILO "mthi $2; mtlo $2;"
#define HILO , "hi", "lo"
#else
#define SET_HILO
#define HILO
#endif
// $23, $28, $29 and $30 are preserved by a switch. $26 and $27 belong to the
// kernel.
#define SET_INTEGERS                                                           \
  ".set push; .set noat; li $1, -1; .set pop;"                                 \
  "li $2, -1; li $3, -1; li $4, -1; li $5, -1; li $6, -1; li $7, -1;"          \
  "li $8, -1; li $9, -1; li $10, -1; li $11, -1; li $12, -1; li $13, -1;"      \
  "li $14, -1; li $15, -1; li $16, -1; li $17, -1; li $18, -1; li $19, -1;"    \
  "li $20, -1; li $21, -1; li $22, -1; li $24, -1; li $25, -1; li $31, -1;"    \
  SET_HILO
#define INTEGERS                                                               \
  "$1", "$2", "$3", "$4", "$5", "$6", "$7", "$8", "$9", "$10", "$11", "$12",   \
      "$13", "$14", "$15", "$16", "$17", "$18", "$19", "$20", "$21", "$22",    \
      "$24", "$25", "$31" HILO
#elif defined(__sparc__) && defined(__arch64__)
// A double needs an even register.
#define VECTORS(X)                                                             \
  X(0) X(2) X(4) X(6) X(8) X(10) X(12) X(14)                                   \
  X(16) X(18) X(20) X(22) X(24) X(26) X(28) X(30)                              \
  X(32) X(34) X(36) X(38) X(40) X(42) X(44) X(46)                              \
  X(48) X(50) X(52) X(54) X(56) X(58) X(60) X(62)
// %sp, %fp and %i7 are preserved by a switch. %g6 and %g7 belong to the system.
#define SET_INTEGERS                                                           \
  "mov -1, %%g1; mov -1, %%g2; mov -1, %%g3; mov -1, %%g4;"                    \
  "mov -1, %%g5; mov -1, %%o0; mov -1, %%o1; mov -1, %%o2;"                    \
  "mov -1, %%o3; mov -1, %%o4; mov -1, %%o5; mov -1, %%o7;"                    \
  "mov -1, %%l0; mov -1, %%l1; mov -1, %%l2; mov -1, %%l3;"                    \
  "mov -1, %%l4; mov -1, %%l5; mov -1, %%l6; mov -1, %%l7;"                    \
  "mov -1, %%i0; mov -1, %%i1; mov -1, %%i2; mov -1, %%i3;"                    \
  "mov -1, %%i4; mov -1, %%i5;"
#define INTEGERS                                                               \
  "g1", "g2", "g3", "g4", "g5", "o0", "o1", "o2", "o3", "o4", "o5",            \
      "o7", "l0", "l1", "l2", "l3", "l4", "l5", "l6", "l7", "i0", "i1",        \
      "i2", "i3", "i4", "i5"
#else
#define VECTORS(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)
#define SET_INTEGERS                                                           \
  "mov $-1, %%eax; mov $-1, %%ebx; mov $-1, %%ecx; mov $-1, %%edx;"            \
  "mov $-1, %%esi; mov $-1, %%edi;"
#define INTEGERS "eax", "ebx", "ecx", "edx", "esi", "edi"
#endif

#ifdef __riscv
#define SET_XMM(N) "fmv.d.x f" #N ", zero;"
#define XMM(N) , "f" #N
#elif defined(__loongarch__)
#define SET_XMM(N) "movgr2fr.d $f" #N ", $zero;"
#define XMM(N) , "f" #N
#elif defined(__aarch64__)
#define SET_XMM(N) "movi v" #N ".16b, #1;"
#define XMM(N) , "v" #N
#elif defined(__s390x__)
#ifdef __VX__
#define SET_XMM(N) "vgbm %%v" #N ", 0xffff;"
#define XMM(N) , "v" #N
#else
#define SET_XMM(N) "ldgr %%f" #N ", %%r0;"
#define XMM(N) , "f" #N
#endif
#elif defined(__powerpc64__)
// With VSX, the floating-point registers are parts of other vector registers.
#ifdef __VSX__
#define SET_FPR(N) "xxlxor " #N "," #N "," #N ";"
#else
#define SET_FPR(N) "fsub " #N "," #N "," #N ";"
#endif
#ifdef __ALTIVEC__
#define SET_XMM(N) SET_FPR(N) "vspltisw " #N ", -1;"
#define XMM(N) , "fr" #N, "v" #N
#else
#define SET_XMM(N) SET_FPR(N)
#define XMM(N) , "fr" #N
#endif
#elif defined(__mips__)
#ifdef __mips_msa
#define SET_XMM(N) "ldi.b $w" #N ", -1;"
#define XMM(N) , "$w" #N
#else
#define SET_XMM(N) "mtc1 $0, $f" #N "; cvt.d.w $f" #N ", $f" #N ";"
#define XMM(N) , "$f" #N
#endif
#elif defined(__sparc__) && defined(__arch64__)
#define SET_XMM(N) "fsubd %%f" #N ", %%f" #N ", %%f" #N ";"
#define XMM(N) , "f" #N
#else
#define SET_XMM(N) "pcmpeqd %%xmm" #N ", %%xmm" #N ";"
#define SET_YMM(N) "vpcmpeqd %%ymm" #N ", %%ymm" #N ", %%ymm" #N ";"
#define XMM(N) , "xmm" #N
#define YMM(N) , "ymm" #N
#endif

#define DEFINE_FIBER(Name, Set, Reg, Attr)                                     \
  ENTRY Attr static void Name(void *Self, void *Value) {                       \
    for (;;) {                                                                 \
      __asm__ volatile(SET_INTEGERS VECTORS(Set)                               \
                       :                                                       \
                       :                                                       \
                       : INTEGERS VECTORS(Reg), "memory", "cc");               \
      Value = __builtin_fiber_switch(Self, Value, 0);                          \
    }                                                                          \
  }

#define NUM_ROUNDS 3
#define EACH(I, N)                                                             \
  _Pragma("clang loop unroll(full)") for (int I = 0; I != N; ++I)

#if defined(__loongarch__)
#if defined(__loongarch_asx)
typedef double Vector __attribute__((vector_size(32)));
#else
typedef int Vector __attribute__((vector_size(16)));
#endif
#elif defined(__aarch64__) || defined(__riscv) || defined(__s390x__) ||         \
    defined(__powerpc64__) || defined(__mips__) || defined(__sparc__)
typedef int Vector __attribute__((vector_size(16)));
#else
typedef double Vector __attribute__((vector_size(32)));
#endif

// The compiler keeps the elements of the arrays in registers. There are not
// enough registers for all of them.
#define DEFINE_WORK(Name, NumIntegers, NumOthers, Attr)                        \
  NOINLINE Attr static void Name(int Seed) {                                   \
    int A[NumIntegers];                                                        \
    long long B[NumOthers];                                                    \
    double C[NumOthers];                                                       \
    long double D[NumOthers];                                                  \
    Vector E[NumOthers];                                                       \
    EACH(I, NumIntegers) A[I] = hide(Seed + I);                                \
    EACH(I, NumOthers) {                                                       \
      B[I] = ((long long)hide(Seed) << 32) + I;                                \
      C[I] = hide(Seed) + 0.5 * I;                                             \
      D[I] = hide(Seed) + 0.25 * I;                                            \
      E[I] = (Vector){I, hide(Seed), I, hide(Seed)};                           \
    }                                                                          \
    for (int Round = 0; Round != NUM_ROUNDS; ++Round) {                        \
      __builtin_fiber_switch(Main, Fiber, Main);                               \
      EACH(I, NumIntegers) A[I] += 3 + I;                                      \
      EACH(I, NumOthers) {                                                     \
        B[I] += 5;                                                             \
        C[I] += 1.5;                                                           \
        D[I] += 2.5;                                                           \
        E[I] += (Vector){1, 2, 3, 4};                                          \
      }                                                                        \
    }                                                                          \
    EACH(I, NumIntegers) CHECK(A[I] == Seed + I + NUM_ROUNDS * (3 + I));       \
    EACH(I, NumOthers) {                                                       \
      CHECK(B[I] == ((long long)Seed << 32) + I + NUM_ROUNDS * 5);             \
      CHECK(C[I] == Seed + 0.5 * I + NUM_ROUNDS * 1.5);                        \
      CHECK(D[I] == Seed + 0.25 * I + NUM_ROUNDS * 2.5);                       \
      CHECK(E[I][0] == I + NUM_ROUNDS && E[I][1] == Seed + 2 * NUM_ROUNDS &&   \
            E[I][2] == I + 3 * NUM_ROUNDS &&                                   \
            E[I][3] == Seed + 4 * NUM_ROUNDS);                                 \
    }                                                                          \
  }

#define AVX2 __attribute__((target("avx2")))
DEFINE_FIBER(fiber, SET_XMM, XMM, )
#if defined(__x86_64__) || defined(__i386__)
DEFINE_FIBER(fiberAVX, SET_YMM, YMM, AVX2)
#endif
DEFINE_WORK(fewValues, 3, 1, )
DEFINE_WORK(manyValues, 14, 6, )
#if defined(__x86_64__) || defined(__i386__)
DEFINE_WORK(fewValuesAVX, 3, 1, AVX2)
DEFINE_WORK(manyValuesAVX, 14, 6, AVX2)
#endif

int main(void) {
  __builtin_fiber_init(Fiber, Stack + sizeof(Stack), (Entry)fiber);
  fewValues(hide(100));
  manyValues(hide(200));
#if defined(__x86_64__) || defined(__i386__)
  if (__builtin_cpu_supports("avx2")) {
    __builtin_fiber_init(Fiber, Stack + sizeof(Stack), (Entry)fiberAVX);
    fewValuesAVX(hide(300));
    manyValuesAVX(hide(400));
  }
#endif
  return 0;
}
