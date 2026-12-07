cmake_minimum_required(VERSION 3.20)
project(sigscan LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
        miniz
        GIT_REPOSITORY https://github.com/richgel999/miniz.git
        GIT_TAG 3.0.2
)
# Эта строчка отключает проверку старой версии CMake внутри miniz
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_MakeAvailable(miniz)

add_executable(sigscan src/main.cpp src/scanner.cpp)
target_link_libraries(sigscan PRIVATE miniz)