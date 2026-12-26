add_library(guildviewmodels STATIC
    agentlistmodel.h
    agentlistmodel.cpp
    agentviewmodel.h
    agentviewmodel.cpp
    appearance.h
    appearance.cpp
    conversationmodel.h
    conversationmodel.cpp
    guildviewmodel.h
    guildviewmodel.cpp
    richtext.h
    richtext.cpp
    steptext.h
    steptext.cpp
)

target_link_libraries(guildviewmodels
    PUBLIC
        Qt6::Core
        Qt6::Gui
        guildcore
)

target_include_directories(guildviewmodels
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)
