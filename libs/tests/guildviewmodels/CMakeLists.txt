file(GLOB_RECURSE SOURCES "*.cpp")

add_executable(guildviewmodels_tests ${SOURCES})

target_link_libraries(guildviewmodels_tests
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Test
        gtest
        guildviewmodels
)

target_include_directories(guildviewmodels_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/tmp)

target_compile_definitions(guildviewmodels_tests
    PRIVATE
        GUILD_TEST_SCRATCH_DIR="${CMAKE_SOURCE_DIR}/tmp"
        GUILD_QML_DIR="${CMAKE_SOURCE_DIR}/apps/gui/qml"
)

add_test(NAME guildviewmodels_tests COMMAND guildviewmodels_tests)
set_tests_properties(guildviewmodels_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
