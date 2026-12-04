# 警告はターゲット単位で付ける。消費側のグローバル設定 (CMAKE_CXX_FLAGS など) は変更しない。
# 由来: POLYBRISK / SONOVEIL の core ターゲットの警告設定 (docs/REUSE_LOG.md)。
include_guard(GLOBAL)

function(cheebow_target_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        get_target_property(_type ${target} TYPE)
        if(_type STREQUAL "INTERFACE_LIBRARY")
            set(_scope INTERFACE)
        else()
            set(_scope PRIVATE)
        endif()
        target_compile_options(${target} ${_scope} -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
    endif()
endfunction()
