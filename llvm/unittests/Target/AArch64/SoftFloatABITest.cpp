//===- SoftFloatABITest.cpp -----------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "AArch64Subtarget.h"
#include "AArch64TargetMachine.h"
#include "llvm/AsmParser/Parser.h"
#include "llvm/IR/Module.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/TargetSelect.h"
#include "gtest/gtest.h"

using namespace llvm;

namespace {

// A target machine shared by modules with different float ABIs must not hand
// one module the subtarget it built for another.
TEST(AArch64SoftFloatABITest, SubtargetFollowsModule) {
  LLVMInitializeAArch64TargetInfo();
  LLVMInitializeAArch64Target();
  LLVMInitializeAArch64TargetMC();

  Triple TT("aarch64-unknown-linux-gnu");
  std::string Error;
  const Target *T = TargetRegistry::lookupTarget(TT, Error);
  ASSERT_TRUE(T) << Error;
  std::unique_ptr<TargetMachine> TM(
      T->createTargetMachine(TT, "", "", TargetOptions(), std::nullopt,
                             std::nullopt, CodeGenOptLevel::Default));
  ASSERT_TRUE(TM);

  LLVMContext Ctx;
  auto Parse = [&](bool Soft) {
    std::string IR = "define void @f() #0 { ret void }\n"
                     "attributes #0 = { \"target-features\"=\"+neon\" }\n";
    if (Soft)
      IR += "!llvm.module.flags = !{!0}\n"
            "!0 = !{i32 1, !\"float-abi\", !\"soft\"}\n";
    SMDiagnostic Err;
    std::unique_ptr<Module> M = parseAssemblyString(IR, Err, Ctx);
    EXPECT_TRUE(M);
    M->setTargetTriple(TT);
    return M;
  };
  std::unique_ptr<Module> Hard = Parse(false), Soft = Parse(true);
  auto UsesSoftABI = [&](Module &M) {
    return TM->getSubtarget<AArch64Subtarget>(*M.getFunction("f"))
        .useSoftFloatABI();
  };

  EXPECT_FALSE(UsesSoftABI(*Hard));
  EXPECT_TRUE(UsesSoftABI(*Soft));
  EXPECT_FALSE(UsesSoftABI(*Hard));
  EXPECT_TRUE(UsesSoftABI(*Soft));
}

} // namespace
