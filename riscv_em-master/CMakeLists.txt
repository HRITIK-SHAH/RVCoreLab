cmake_minimum_required(VERSION 3.12)

project (RVCoreLab)
set(CMAKE_BUILD_TYPE Release)
add_definitions ("-Wall -Werror -Wextra -Wpedantic")

option(RV_ARCH "RISC-V architecture (32 or 64)" "64")
if(RV_ARCH STREQUAL "64")
    add_compile_definitions(RV64)
elseif(NOT RV_ARCH STREQUAL "32")
    message(FATAL_ERROR "RV_ARCH must be 32 or 64")
endif()

option(RISCV_EM_DEBUG "Enable emulator register debugging" "1")
if(RISCV_EM_DEBUG STREQUAL "1")
    add_compile_definitions(RISCV_EM_DEBUG)
else()
    add_compile_definitions(USE_SIMPLE_UART)
endif()

set(SRC_HELPER 
    src/common/circular_buffer.c
    src/common/file_loader.c
)

set(INC_HELPER
    src/common
)

set(SRC_CORE 
    src/cpu/cpu.c
    src/cpu/csr/csr.c
    src/cpu/pmp/pmp.c
    src/cpu/trap/trap.c
    src/cpu/mmu/mmu.c
)

set(INC_CORE
    src/cpu
    src/cpu/csr
    src/cpu/pmp
    src/cpu/trap
    src/cpu/mmu
)

set(SRC_PERIPH
    src/devices/clint/clint.c
    src/devices/plic/plic.c
    src/devices/uart/simple_uart.c
    src/devices/uart/ns8250_uart.c
)

set(INC_PERIPH
    src/devices/clint
    src/devices/plic
    src/devices/uart
)

set(SRC_SOC 
    src/platform/example_soc.c
)

set(INC_SOC
    src/platform
)

add_executable(rvcorelab ${SRC_HELPER} ${SRC_CORE} ${SRC_PERIPH} ${SRC_SOC} src/app/main.c)
target_include_directories(rvcorelab PUBLIC . ${INC_HELPER} ${INC_CORE} ${INC_PERIPH} ${INC_SOC})
target_compile_options(rvcorelab PRIVATE -Wall -Wextra -pedantic -Werror)
target_link_libraries(rvcorelab pthread)

install (TARGETS rvcorelab
         ARCHIVE DESTINATION lib
         LIBRARY DESTINATION lib
         RUNTIME DESTINATION bin)

### Debian Package generation
set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_VERSION "0.1.0")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Hritik")
include(CPack)
