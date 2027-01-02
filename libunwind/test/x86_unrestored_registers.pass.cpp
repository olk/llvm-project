//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// Some calling conventions preserve registers that the library does not restore,
// for example vector registers. The unwinder has to ignore the rules of these
// registers instead of giving up.

// REQUIRES: target={{(i.86|x86_64)-.+}}
// UNSUPPORTED: target={{.*-windows.*}}
// UNSUPPORTED: target={{.*-apple.*}}

// Inline assembly is incompatible with MSAN.
// UNSUPPORTED: msan

// ADDITIONAL_COMPILE_FLAGS: -D_LIBUNWIND_IS_NATIVE_ONLY

// Disable internal tracing, which depends on private library symbols.
#ifndef NDEBUG
#  define NDEBUG
#endif
#include "../src/AddressSpace.hpp"
#include "../src/DwarfParser.hpp"
#undef NDEBUG
#include <assert.h>
#include <libunwind.h>
#include <stdint.h>

using namespace libunwind;
using Parser = CFI_Parser<LocalAddressSpace>;

#ifdef __x86_64__
using Registers = Registers_x86_64;
#else
using Registers = Registers_x86;
#endif

static bool accepts(uint8_t opcode, unsigned reg) {
  // The operand of the register can need two bytes.
  const uint8_t instructions[] = {opcode, uint8_t(reg | 0x80), uint8_t(reg >> 7), 1};
  LocalAddressSpace addressSpace;
  Parser::CIE_Info cie = {};
  cie.codeAlignFactor = 1;
  cie.dataAlignFactor = -int(sizeof(void *));
  Parser::FDE_Info fde = {};
  fde.fdeInstructions = fde.fdeStart = reinterpret_cast<uintptr_t>(instructions);
  fde.fdeLength = sizeof(instructions);
  Parser::PrologInfo prolog;
  return Parser::parseFDEInstructions<Registers>(addressSpace, fde, cie, 1, Registers::getArch(), &prolog);
}

static void testNumbers() {
  struct Range {
    unsigned first, last;
  };
#ifdef __x86_64__
  // XMM0 to XMM15, XMM16 to XMM31, K0 to K7, R16 to R31
  const Range saved[] = {{17, 32}, {67, 82}, {118, 125}, {130, 145}};
  const unsigned reserved[] = {60, 61, 83, 117, 126, 129};
  const unsigned noCFA = 67;
#else
  // XMM0 to XMM7, K0 to K7
  const Range saved[] = {{21, 28}, {93, 100}};
  const unsigned reserved[] = {10, 19, 20, 50, 92};
  const unsigned noCFA = 21;
#endif
  const uint8_t opcodes[] = {DW_CFA_offset_extended, DW_CFA_offset_extended_sf, DW_CFA_val_offset};
  for (uint8_t opcode : opcodes) {
    for (const Range& range : saved)
      for (unsigned reg = range.first; reg <= range.last; ++reg)
        assert(accepts(opcode, reg));
    for (unsigned reg : reserved)
      assert(!accepts(opcode, reg));
  }
  // The CFA cannot depend on a register that the library does not know.
  assert(!accepts(DW_CFA_def_cfa, noCFA));
}

// Called by the function with the rules. Its caller must be found, and the rule
// of its other register has to work.
extern "C" __attribute__((used)) void check(uintptr_t return_address, uintptr_t saved_register) {
  unw_context_t context;
  unw_cursor_t cursor;
  assert(unw_getcontext(&context) == UNW_ESUCCESS);
  assert(unw_init_local(&cursor, &context) == UNW_ESUCCESS);
  assert(unw_step(&cursor) > 0); // to function_with_rules
  assert(unw_step(&cursor) > 0); // to main
  unw_word_t value;
  assert(unw_get_reg(&cursor, UNW_REG_IP, &value) == UNW_ESUCCESS);
  assert(value == return_address);
#ifdef __x86_64__
  assert(unw_get_reg(&cursor, UNW_X86_64_RBX, &value) == UNW_ESUCCESS);
#else
  assert(unw_get_reg(&cursor, UNW_X86_EBX, &value) == UNW_ESUCCESS);
#endif
  assert(value == saved_register);
}

// Rules for one register with all instructions that can have one.
#define ALL_RULES(REG, HEX, BREG_SP)                                                                                   \
  ".cfi_offset " #REG ", -32\n"                                                                                        \
  ".cfi_restore " #REG "\n"                                                                                            \
  ".cfi_undefined " #REG "\n"                                                                                          \
  ".cfi_same_value " #REG "\n"                                                                                         \
  ".cfi_register " #REG ", 0\n"                                                                                        \
  ".cfi_escape 0x10, " #HEX ", 0x02, " #BREG_SP ", 0x00\n" /* DW_CFA_expression */                                     \
  ".cfi_escape 0x11, " #HEX ", 0x02\n"                     /* DW_CFA_offset_extended_sf */                             \
  ".cfi_escape 0x14, " #HEX ", 0x02\n"                     /* DW_CFA_val_offset */                                     \
  ".cfi_escape 0x15, " #HEX ", 0x02\n"                     /* DW_CFA_val_offset_sf */                                  \
  ".cfi_escape 0x16, " #HEX ", 0x02, " #BREG_SP ", 0x00\n" /* DW_CFA_val_expression */                                 \
  ".cfi_escape 0x2f, " #HEX ", 0x02\n"                     /* DW_CFA_GNU_negative_offset_extended */                   \
  ".cfi_offset " #REG ", -32\n"

extern "C" void function_with_rules();
__asm__(".text\n"
        "function_with_rules:\n"
        ".cfi_startproc\n"
#ifdef __x86_64__
        "pushq %rbx\n"
        ".cfi_adjust_cfa_offset 8\n"
        "movq 8(%rsp), %rdi\n"
        "movq %rbx, %rsi\n"
        "movq $-1, %rbx\n"
        ALL_RULES(17, 0x11, 0x77) // XMM0
        ALL_RULES(32, 0x20, 0x77) // XMM15
        ALL_RULES(67, 0x43, 0x77) // XMM16
        ALL_RULES(125, 0x7d, 0x77) // K7
        ".cfi_offset 130, -32\n"   // R16
        ".cfi_offset 145, -32\n"   // R31
        ".cfi_offset %rbx, -16\n"
        "callq check\n"
        "popq %rbx\n"
        ".cfi_adjust_cfa_offset -8\n"
        "retq\n"
#else
        "pushl %ebx\n"
        ".cfi_adjust_cfa_offset 4\n"
        "movl 4(%esp), %eax\n"
        "pushl %ebx\n"
        "pushl %eax\n"
        ".cfi_adjust_cfa_offset 8\n"
        "movl $-1, %ebx\n"
        ALL_RULES(21, 0x15, 0x74) // XMM0
        ALL_RULES(28, 0x1c, 0x74) // XMM7
        ALL_RULES(93, 0x5d, 0x74) // K0
        ".cfi_offset %ebx, -8\n"
        "calll check\n"
        "addl $8, %esp\n"
        ".cfi_adjust_cfa_offset -8\n"
        "popl %ebx\n"
        ".cfi_adjust_cfa_offset -4\n"
        "retl\n"
#endif
        ".cfi_endproc\n");

int main(int, char**) {
  testNumbers();
  function_with_rules();
  return 0;
}
