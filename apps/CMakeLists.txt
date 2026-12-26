add_subdirectory(cli)
add_subdirectory(worker)

if(GUILD_BUILD_GUI)
    add_subdirectory(gui)
endif()
