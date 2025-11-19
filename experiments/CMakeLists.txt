cmake_minimum_required(VERSION 3.16)
project(SpaceShooter LANGUAGES CXX)

# C++ version
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSYS2 MinGW path
set(CMAKE_SYSTEM_NAME Windows)

# Location of SFML 3 from MSYS2
set(SFML_DIR "C:/msys64/mingw64/lib/cmake/SFML")

# Find SFML 3
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)

# Your game source file
add_executable(SpaceShooter
    SpaceShooter.cpp
)

# Link SFML 3 libraries
target_link_libraries(SpaceShooter
    sfml-graphics
    sfml-window
    sfml-system
)

# Copy dll files automatically after building
add_custom_command(TARGET SpaceShooter POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "C:/msys64/mingw64/bin"
        "$<TARGET_FILE_DIR:SpaceShooter>"
)
