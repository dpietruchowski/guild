add_executable(guild-worker
    main.cpp
)

target_link_libraries(guild-worker
    PRIVATE
        guildcore
)
