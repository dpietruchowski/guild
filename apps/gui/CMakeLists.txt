set(CMAKE_AUTORCC ON)

add_executable(guild-gui
    main.cpp
    qml/gui.qrc
)

target_link_libraries(guild-gui
    PRIVATE
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        guildviewmodels
)
