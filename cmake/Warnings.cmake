# Compiler warnings for the game's own targets: /W4 for MSVC, -Wall -Wextra for GCC and Clang. Code in
# third_party sets its own flags.
#
# Two kinds are off, the code has hundreds of each:
# - unused parameters (C4100, -Wunused-parameter);
# - a name that hides a class member (C4458, a part of -Wshadow).
# A name that hides another local or global one is reported by MSVC, a local one also by GCC; Clang checks
# this only together with class members.
function(pewiku_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /wd4100 /wd4458)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)
        target_compile_options(${target} PRIVATE $<$<CXX_COMPILER_ID:GNU>:-Wshadow=local>)
    endif()
endfunction()
