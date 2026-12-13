# Sanitizers: the compiler adds run-time checks to the code, and when one fails the program prints a report
# with the call stack. The program gets several times slower, so the options are off by default. They apply to
# every target, third_party included.
#
# PEWIKU_ASAN, AddressSanitizer: out-of-bounds access, use after free, double free. With GCC and Clang it also
# reports memory still allocated when the program exits (LeakSanitizer). MSVC's ASan does not look for leaks:
# on Windows that is Visual Leak Detector's job, see cmake/VisualLeakDetector.cmake.
# PEWIKU_UBSAN, UndefinedBehaviorSanitizer (GCC and Clang): undefined behaviour such as signed overflow,
# a shift past the width of the type, a misaligned or null pointer. It reports and lets the program go on.

option(PEWIKU_ASAN "Build with AddressSanitizer" OFF)
option(PEWIKU_UBSAN "Build with UndefinedBehaviorSanitizer (GCC, Clang)" OFF)

if(PEWIKU_ASAN)
    if(MSVC)
        add_compile_options(/fsanitize=address)
        # Microsoft's documentation calls the run-time checks (/RTC1, in CMake's Debug flags) and incremental
        # linking incompatible with ASan.
        foreach(lang C CXX)
            string(REPLACE "/RTC1" "" CMAKE_${lang}_FLAGS_DEBUG "${CMAKE_${lang}_FLAGS_DEBUG}")
        endforeach()
        add_link_options(/INCREMENTAL:NO)
    else()
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
endif()

if(PEWIKU_UBSAN)
    if(MSVC)
        message(FATAL_ERROR "PEWIKU_UBSAN needs GCC or Clang: MSVC has no UndefinedBehaviorSanitizer")
    endif()
    add_compile_options(-fsanitize=undefined)
    add_link_options(-fsanitize=undefined)
endif()

# With MSVC the program loads the ASan runtime from a DLL that lies next to cl.exe. Started outside a Visual
# Studio environment, it would not find it, so the DLL is copied next to the exe.
# The targets must share one output folder: the DLL is copied once, before any of them links.
function(pewiku_copy_asan_runtime target)
    if(NOT (MSVC AND PEWIKU_ASAN))
        return()
    endif()
    get_filename_component(compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set(runtime "${compiler_dir}/clang_rt.asan_dynamic-x86_64.dll")
    if(NOT EXISTS "${runtime}")
        message(FATAL_ERROR "ASan runtime not found: ${runtime}")
    endif()
    add_custom_command(OUTPUT asan_runtime.stamp
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${runtime}" "$<TARGET_FILE_DIR:${target}>"
        COMMAND "${CMAKE_COMMAND}" -E touch asan_runtime.stamp
        DEPENDS "${runtime}"
    )
    add_custom_target(pewiku_asan_runtime DEPENDS asan_runtime.stamp)
    foreach(dependent ${target} ${ARGN})
        add_dependencies(${dependent} pewiku_asan_runtime)
    endforeach()
endfunction()
