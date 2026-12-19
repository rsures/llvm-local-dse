#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/InstrTypes.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Plugins/PassPlugin.h"
#include "llvm/Support/raw_ostream.h"

using namespace llvm;

namespace {

struct LocalDSEPass : PassInfoMixin<LocalDSEPass> {
  PreservedAnalyses run(Function &F, FunctionAnalysisManager &AM) {
    bool Changed = false;

    for (BasicBlock &BB : F) { // walk each basic block in order 
      DenseMap<Value *, StoreInst *> LastStore;
      SmallVector<Instruction *, 8> ToErase;

      for (Instruction &I : BB) {
        if (auto *SI = dyn_cast<StoreInst>(&I)) { //track last store to each exact Value*
          Value *Ptr = SI->getPointerOperand();
          auto It = LastStore.find(Ptr);
        
          if (It != LastStore.end() && !It->second->isVolatile()) { // ensure volatile store is not erased 
            errs() << "[local-dse] eliminating dead store: " << *It->second
                   << "\n";
            ToErase.push_back(It->second);
          }

          //ensure volatile store is not a future option to remvoce (don't track as last store)
          if (SI->isVolatile()) 
            LastStore.erase(Ptr);
          else
            LastStore[Ptr] = SI;
          continue;
        }
        //deleted only if there no load of that exact pointer 
        if (auto *LI = dyn_cast<LoadInst>(&I)) {
          LastStore.erase(LI->getPointerOperand());
          continue;
        }

        if (isa<CallBase>(I)) { // and delete if no call/invoke of any kind 
          LastStore.clear();
          continue;
        }
      }

      for (Instruction *Dead : ToErase) {
        Dead->eraseFromParent();
        Changed = true;
      }
    }

    return Changed ? PreservedAnalyses::none() : PreservedAnalyses::all();
  }
};

} // namespace

PassPluginLibraryInfo getLocalDSEPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "LocalDSE", LLVM_VERSION_STRING,
          [](PassBuilder &PB) {
            PB.registerPipelineParsingCallback(
                [](StringRef Name, FunctionPassManager &FPM,
                   ArrayRef<PassBuilder::PipelineElement>) {
                  if (Name == "local-dse") {
                    FPM.addPass(LocalDSEPass());
                    return true;
                  }
                  return false;
                });
          }};
}

extern "C" LLVM_ATTRIBUTE_WEAK PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return getLocalDSEPluginInfo();
}
