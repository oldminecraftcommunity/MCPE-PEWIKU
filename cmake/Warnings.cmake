# Compiler warnings for the game's own targets: /W4 for MSVC, -Wall -Wextra for GCC and Clang. Code in
# third_party sets its own flags.
#
# Two kinds are off, the code has hundreds of each:
# - unused parameters (C4100, -Wunused-parameter);
# - a name that hides a class member or a name from an outer scope (C4456, C4457, C4458, C4459). GCC and
#   Clang check this only with -Wshadow, which -Wall -Wextra do not include.
function(pewiku_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /wd4100 /wd4456 /wd4457 /wd4458 /wd4459)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)
    endif()
endfunction()
