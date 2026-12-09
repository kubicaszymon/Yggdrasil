set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(TC_DIR "${CMAKE_CURRENT_LIST_DIR}/../toolchains/arm-gnu-toolchain-15.3.rel1-mingw-w64-i686-aarch64-none-linux-gnu/bin")
set(CMAKE_C_COMPILER   "${TC_DIR}/aarch64-none-linux-gnu-gcc.exe")
set(CMAKE_CXX_COMPILER "${TC_DIR}/aarch64-none-linux-gnu-g++.exe")

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)