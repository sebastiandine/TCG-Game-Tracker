set(CMAKE_AUTOMOC ON)

add_executable(tracker
    main.cpp
)
set_target_properties(tracker PROPERTIES OUTPUT_NAME tcg-game-tracker)

if(WIN32)
    set_target_properties(tracker PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(tracker
    PRIVATE
        tracker_core
        tracker_ui
        Qt6::Widgets
)

if(TARGET Qt6::EntryPoint)
    target_link_libraries(tracker PRIVATE Qt6::EntryPoint)
elseif(TARGET Qt6::EntryPointImplementation)
    target_link_libraries(tracker PRIVATE Qt6::EntryPointImplementation)
endif()

if(UNIX AND NOT APPLE)
    get_filename_component(_tracker_qt_lib "${Qt6_DIR}/../../" ABSOLUTE)
    set_target_properties(tracker PROPERTIES
        BUILD_RPATH "$ORIGIN:${_tracker_qt_lib}")
endif()

if(WIN32 AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    get_filename_component(_tracker_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(_tracker_rt_dll IN ITEMS libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
        if(EXISTS "${_tracker_mingw_bin}/${_tracker_rt_dll}")
            add_custom_command(TARGET tracker POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${_tracker_mingw_bin}/${_tracker_rt_dll}"
                        "$<TARGET_FILE_DIR:tracker>/${_tracker_rt_dll}"
                VERBATIM)
        endif()
    endforeach()
endif()

if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE
        NAMES windeployqt windeployqt6
        HINTS "${Qt6_DIR}/../../../bin" "${Qt6_DIR}/../../../../bin")
    if(WINDEPLOYQT_EXECUTABLE)
        message(STATUS "[tracker] windeployqt: ${WINDEPLOYQT_EXECUTABLE}")
        add_custom_command(TARGET tracker POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations "$<TARGET_FILE:tracker>"
            VERBATIM)
    endif()
endif()
