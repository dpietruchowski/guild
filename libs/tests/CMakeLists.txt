add_subdirectory(claudecpp)
add_subdirectory(guildcore)

if(GUILD_BUILD_GUI)
    add_subdirectory(guildviewmodels)
endif()
