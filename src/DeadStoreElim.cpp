#include "llvm/IR/Function.h" 
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Plugins/PassPlugin.h"
#include "llvm/Support/raw_ostream.h"

using namespace llvm;

namespace {

struct LocalDSEPass : PassInfoMixin<LocalDSEPass> {
  PreservedAnalyses run(Function &F, FunctionAnalysisManager &AM) {
    errs() << "[local-dse] running on function: " << F.getName() << "\n";
    return PreservedAnalyses::all();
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
