project(rps_game)

add_executable(rps_server server.cpp)
add_executable(rps_client client.cpp)

if(WIN32)
    target_link_libraries(rps_server ws2_32)
    target_link_libraries(rps_client ws2_32)
endif()
