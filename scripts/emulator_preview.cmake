# Replace only the Switch input manager's system-button thread startup in
# preview builds. Keep the pinned Borealis submodule and production build intact.
function(pipensx_configure_emulator_preview)
    set(original "${BOREALIS_LIBRARY}/lib/platforms/switch/switch_input.cpp")
    get_target_property(sources borealis SOURCES)
    list(FIND sources "${original}" source_index)
    if (source_index EQUAL -1)
        message(FATAL_ERROR "Preview: Borealis Switch input source not found")
    endif ()

    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}")
    file(READ "${original}" input_source)
    set(start_thread "this->screenshot_button_thread = std::jthread(&SwitchInputManager::screenshot_button_thread_fn, this);")
    string(FIND "${input_source}" "${start_thread}" match_index)
    if (match_index EQUAL -1)
        message(FATAL_ERROR "Preview: Borealis button thread changed; review compatibility patch")
    endif ()
    string(LENGTH "${start_thread}" match_length)
    math(EXPR after_match "${match_index} + ${match_length}")
    string(SUBSTRING "${input_source}" ${after_match} -1 remainder)
    string(FIND "${remainder}" "${start_thread}" duplicate)
    if (NOT duplicate EQUAL -1)
        message(FATAL_ERROR "Preview: ambiguous Borealis button thread startup")
    endif ()
    string(REPLACE "${start_thread}"
        "Logger::info(\"Emulator preview: Home/Capture event thread disabled\");"
        patched_source "${input_source}")

    set(generated "${CMAKE_CURRENT_BINARY_DIR}/preview/switch_input.cpp")
    # Write at configure time so older CMake versions can resolve the source
    # in a target declared by the Borealis subdirectory.
    if (EXISTS "${generated}")
        file(READ "${generated}" existing_source)
    endif ()
    if (NOT EXISTS "${generated}" OR NOT "${existing_source}" STREQUAL "${patched_source}")
        file(WRITE "${generated}" "${patched_source}")
    endif ()
    list(REMOVE_AT sources ${source_index})
    set_property(TARGET borealis PROPERTY SOURCES "${sources}")
    target_sources(borealis PRIVATE "${generated}")
    message(STATUS "Emulator preview: hardware Home/Capture event thread disabled")
endfunction()
