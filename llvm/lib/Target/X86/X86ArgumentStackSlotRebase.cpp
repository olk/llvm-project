//===---- X86ArgumentStackSlotRebase.cpp - rebase argument stack slot -----===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This pass replace the frame register with a GPR virtual register and set
// the stack offset for each instruction which reference argument from stack.
//
// Without it, a function with a realigned stack and dynamic allocas needs a
// base pointer, but inline assembly or a calling convention may use its
// register. With it, the frame pointer points to the realigned stack, and the
// prologue saves the address of the arguments in the stack frame.
//
//===----------------------------------------------------------------------===//

#include "X86.h"
#include "X86InstrBuilder.h"
#include "X86MachineFunctionInfo.h"
#include "X86RegisterInfo.h"
#include "X86Subtarget.h"
#include "llvm/BinaryFormat/Dwarf.h"
#include "llvm/CodeGen/MachineBasicBlock.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineFunctionPass.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/CodeGen/MachineOperand.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/TargetRegisterInfo.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/IR/Attributes.h"
#include "llvm/IR/DebugInfoMetadata.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Instruction.h"
#include "llvm/IR/Intrinsics.h"
#include "llvm/IR/Module.h"
#include "llvm/Pass.h"

using namespace llvm;

#define DEBUG_TYPE "x86-argument-stack-slot"

namespace {

class X86ArgumentStackSlotLegacy : public MachineFunctionPass {

public:
  static char ID; // Pass identification, replacement for typeid

  explicit X86ArgumentStackSlotLegacy() : MachineFunctionPass(ID) {}

  bool runOnMachineFunction(MachineFunction &MF) override;

  void getAnalysisUsage(AnalysisUsage &AU) const override {
    AU.setPreservesCFG();
    MachineFunctionPass::getAnalysisUsage(AU);
  }
};

} // end anonymous namespace

char X86ArgumentStackSlotLegacy::ID = 0;

INITIALIZE_PASS(X86ArgumentStackSlotLegacy, DEBUG_TYPE, "Argument Stack Rebase",
                false, false)

FunctionPass *llvm::createX86ArgumentStackSlotLegacyPass() {
  return new X86ArgumentStackSlotLegacy();
}

/// Lets a debug instruction find an argument: the address in the slot \p SlotFI
/// plus \p Offset is the address of the argument. \p MO is the frame index of
/// the argument, and \p Size is its size.
static void rebaseDebugValue(MachineInstr &MI, MachineOperand &MO, int SlotFI,
                             int64_t Offset, uint64_t Size) {
  const DIExpression *Expr = MI.getDebugExpression();
  if (MI.isDebugValueList()) {
    const uint64_t Ops[] = {dwarf::DW_OP_deref, dwarf::DW_OP_plus_uconst,
                            uint64_t(Offset)};
    Expr =
        DIExpression::appendOpsToArg(Expr, Ops, MI.getDebugOperandIndex(&MO));
  } else {
    // The cases are those of PEIImpl::replaceFrameIndexDebugInstr.
    unsigned Flags = DIExpression::DerefBefore;
    if (!MI.isDebugOffsetImm()) {
      // The value of the variable is the address of the argument.
      if (!Expr->isComplex())
        Flags |= DIExpression::StackValue;
    } else if (Expr->isImplicit()) {
      // The expression uses the value of the argument, so load it.
      if (Size > MI.getMF()->getDataLayout().getPointerSize()) {
        // DW_OP_deref_size cannot do that.
        MO.ChangeToRegister(Register(), /*isDef=*/false);
        return;
      }
      SmallVector<uint64_t, 2> Ops = {dwarf::DW_OP_deref_size, Size};
      Expr = DIExpression::prependOpcodes(Expr, Ops, /*StackValue=*/true);
      MI.getDebugOffset().ChangeToRegister(Register(), /*isDef=*/false);
    }
    Expr = DIExpression::prepend(Expr, Flags, Offset);
  }
  MO.setIndex(SlotFI);
  MI.getDebugExpressionOp().setMetadata(Expr);
}

static bool argumentStackSlotRebase(MachineFunction &MF) {
  const Function &F = MF.getFunction();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  const X86Subtarget &STI = MF.getSubtarget<X86Subtarget>();
  const X86RegisterInfo *TRI = STI.getRegisterInfo();
  const X86InstrInfo *TII = STI.getInstrInfo();
  X86MachineFunctionInfo *X86FI = MF.getInfo<X86MachineFunctionInfo>();

  if (F.hasFnAttribute(Attribute::Naked))
    return false;
  // The unwind information of 64-bit Windows cannot describe the prologue, and
  // 64-bit macOS has not been tested.
  if (STI.is64Bit() && !STI.isTargetLinux() && !STI.isTargetELF())
    return false;
  if (!TRI->hasBasePointer(MF))
    return false;
  // Don't support X32
  if (STI.isTarget64BitILP32())
    return false;

  // Inline assembly may overwrite the register of the base pointer. On i386,
  // regcall passes an argument and returns a part of the result in it.
  Register BasePtr = TRI->getBaseRegister();
  auto IsBaseRegisterOverwritten = [&]() {
    // The prologue would overwrite the argument.
    if (MF.getRegInfo().isLiveIn(BasePtr))
      return true;
    for (const MachineBasicBlock &MBB : MF)
      for (const MachineInstr &MI : MBB)
        for (const MachineOperand &MO : MI.all_defs())
          if (MO.getReg().isPhysical() &&
              TRI->isSuperOrSubRegisterEq(BasePtr, MO.getReg()))
            return true;
    return false;
  };
  if (!IsBaseRegisterOverwritten())
    return false;

  // The frame pointer holds an argument, or the processor has written the
  // arguments to the stack, and there is no return address.
  CallingConv::ID CC = F.getCallingConv();
  if (CC == CallingConv::GHC || CC == CallingConv::HiPE ||
      CC == CallingConv::X86_INTR)
    return false;
  // Instruction selection has replaced this intrinsic by the base pointer.
  if (const Function *LocalAddress = Intrinsic::getDeclarationIfExists(
          F.getParent(), Intrinsic::localaddress))
    if (any_of(LocalAddress->users(), [&](const User *U) {
          return cast<Instruction>(U)->getFunction() == &F;
        }))
      return false;
  // The slot would be at the same place as the context, or the space for a tail
  // call would be between the arguments and the slot.
  if (X86FI->hasSwiftAsyncContext() || X86FI->getTCReturnAddrDelta())
    return false;

  // The prologue saves the address of the old frame pointer there. The return
  // address and the arguments follow the old frame pointer.
  const int SlotSize = TRI->getSlotSize();
  int FI = MFI.CreateFixedSpillStackObject(SlotSize, -3 * SlotSize,
                                           /*IsImmutable=*/true);
  X86FI->setHasArgBaseSlot(true);

  // Load it after the copies of the arguments in registers.
  MachineBasicBlock &EntryMBB = MF.front();
  MachineBasicBlock::iterator MBBI = EntryMBB.begin();
  while (MBBI != EntryMBB.end() && (MBBI->isCopy() || MBBI->isDebugInstr()))
    ++MBBI;
  MachineRegisterInfo &MRI = MF.getRegInfo();
  Register ArgBaseReg = MRI.createVirtualRegister(
      STI.is64Bit() ? &X86::GR64RegClass : &X86::GR32RegClass);
  addFrameReference(
      BuildMI(EntryMBB, MBBI, DebugLoc(),
              TII->get(STI.is64Bit() ? X86::MOV64rm : X86::MOV32rm),
              ArgBaseReg),
      FI);

  // Returns the distance of an argument from the address in the slot.
  auto GetArgumentOffset = [&](int Idx) -> std::optional<int64_t> {
    if (!MFI.isFixedObjectIndex(Idx) || MFI.getObjectOffset(Idx) < 0)
      return std::nullopt;
    return 2 * SlotSize + MFI.getObjectOffset(Idx);
  };

  for (MachineBasicBlock &MBB : MF) {
    for (MachineInstr &MI : MBB) {
      // The epilogue restores the stack pointer, so a tail call can use it.
      if (MI.isReturn() || (MI.isDebugInstr() && !MI.isDebugValue()))
        continue;
      for (unsigned I = 0, E = MI.getNumOperands(); I != E; ++I) {
        MachineOperand &MO = MI.getOperand(I);
        if (!MO.isFI())
          continue;
        std::optional<int64_t> Offset = GetArgumentOffset(MO.getIndex());
        if (!Offset)
          continue;
        if (MI.isDebugValue()) {
          rebaseDebugValue(MI, MO, FI, *Offset,
                           MFI.getObjectSize(MO.getIndex()));
          continue;
        }
        // Replace frame register with argument base pointer and its offset.
        TRI->eliminateFrameIndex(MI.getIterator(), I, ArgBaseReg, *Offset);
        // Some instructions can only use some of the registers.
        if (const TargetRegisterClass *RC =
                MI.getRegClassConstraint(I, TII, TRI)) {
          RC = MRI.constrainRegClass(ArgBaseReg, RC);
          assert(RC && "No register can hold the address of the arguments");
        }
      }
    }
  }

  for (MachineFunction::VariableDbgInfo &VI :
       MF.getInStackSlotVariableDbgInfo()) {
    if (std::optional<int64_t> Offset = GetArgumentOffset(VI.getStackSlot())) {
      VI.Expr =
          DIExpression::prepend(VI.Expr, DIExpression::DerefBefore, *Offset);
      VI.updateStackSlot(FI);
    }
  }

  return true;
}

bool X86ArgumentStackSlotLegacy::runOnMachineFunction(MachineFunction &MF) {
  return argumentStackSlotRebase(MF);
}

PreservedAnalyses
X86ArgumentStackSlotPass::run(MachineFunction &MF,
                              MachineFunctionAnalysisManager &MFAM) {
  return argumentStackSlotRebase(MF) ? getMachineFunctionPassPreservedAnalyses()
                                           .preserveSet<CFGAnalyses>()
                                     : PreservedAnalyses::all();
}
