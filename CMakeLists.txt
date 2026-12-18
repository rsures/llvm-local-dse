cmake_minimum_required(VERSION 3.13.4)
project(llvm-local-dse)

find_package(LLVM REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

list(APPEND CMAKE_MODULE_PATH ${LLVM_CMAKE_DIR})
include(AddLLVM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_definitions(${LLVM_DEFINITIONS})
include_directories(${LLVM_INCLUDE_DIRS})

add_library(DSEPass MODULE src/DeadStoreElim.cpp)

set_target_properties(DSEPass PROPERTIES
  COMPILE_FLAGS "-fno-rtti"
)


#on macOS symbols are resolved at load time by the host process (opt) 
if(APPLE)
  set_target_properties(DSEPass PROPERTIES
    LINK_FLAGS "-undefined dynamic_lookup"
  )
endif()
