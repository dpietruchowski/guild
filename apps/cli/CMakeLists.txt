add_executable(guild
    main.cpp
    eventprinter.h
    eventprinter.cpp
)

target_link_libraries(guild
    PRIVATE
        guildcore
)
