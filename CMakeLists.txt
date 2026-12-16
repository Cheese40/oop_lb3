cmake_minimum_required(VERSION 3.20)
project(oop_lb1)

# after change:
#   "cmake -B build"
#   "cmake -B build -DCMAKE_BUILD_TYPE=Debug"
#   "cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_PROFILING=ON"

# ----- ftxui -----

include(FetchContent)

set(FTXUI_BUILD_EXAMPLES OFF)
set(FTXUI_BUILD_TESTS    OFF)

FetchContent_Declare(ftxui
	GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
	GIT_TAG        v7.0.3
	GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(ftxui)

# ----- nlohmann/json -----

set(JSON_BuildTests OFF CACHE INTERNAL "")

FetchContent_Declare(nlohmann_json
	GIT_REPOSITORY https://github.com/nlohmann/json.git
	GIT_TAG        v3.12.0
	GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# ----- game -----

set(GAME_WARNINGS
	-Wall
	-Wextra
	-Werror
	-Wpedantic
	-Wshadow
	-Wnon-virtual-dtor
	-Wold-style-cast
	-Wcast-align
	-Woverloaded-virtual
	-Wnull-dereference
	-Wdouble-promotion
	-Wformat=2
)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(FILTER SOURCES EXCLUDE REGEX "src/main\\.cpp$")

add_library(game_core STATIC ${SOURCES})

target_include_directories(game_core PUBLIC src)
target_link_libraries(game_core PUBLIC ftxui::ftxui PRIVATE nlohmann_json::nlohmann_json)
target_compile_features(game_core PUBLIC cxx_std_17)
target_compile_options(game_core PRIVATE ${GAME_WARNINGS})

add_custom_target(copy_data ALL
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/data
		${CMAKE_CURRENT_BINARY_DIR}/data
	COMMENT "Copying data directory"
)

add_executable(game src/main.cpp)

target_link_libraries(game PRIVATE game_core)
target_compile_options(game PRIVATE ${GAME_WARNINGS})
add_dependencies(game copy_data)

option(ENABLE_PROFILING "Enable gprof profiling (-pg)" OFF)

if(ENABLE_PROFILING)
	target_compile_options(game_core PRIVATE -pg -no-pie)
	target_compile_options(game PRIVATE -pg -no-pie)
	target_link_options(game PRIVATE -pg -no-pie)
elseif(MINGW)
	target_link_options(game PRIVATE -static)
endif()
