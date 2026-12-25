cmake_minimum_required (VERSION 3.8)
project(RPG)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
	asio
	GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
	GIT_TAG asio-1-38-2
	GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(asio)

add_executable (rpg_server src/server.cpp)
add_executable (rpg_client src/client.cpp)

find_package(Threads REQUIRED)
foreach(target IN ITEMS rpg_server rpg_client)
	target_include_directories(${target} SYSTEM PRIVATE "${asio_SOURCE_DIR}/include")
	target_compile_definitions(${target} PRIVATE ASIO_STANDALONE)
	target_link_libraries(${target} PRIVATE Threads::Threads)
	if(WIN32)
		target_compile_definitions(${target} PRIVATE _WIN32_WINNT=0x0A00)
		target_link_libraries(${target} PRIVATE ws2_32 mswsock)
	endif()
endforeach()

add_library(rpg_game src/game.cpp src/config.cpp)
add_executable(rpg_local src/local.cpp)
target_link_libraries(rpg_local PRIVATE rpg_game)
target_link_libraries(rpg_server PRIVATE rpg_game)