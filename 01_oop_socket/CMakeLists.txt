project(oop_socket)

add_executable(oop_server server.cpp)
add_executable(oop_client client.cpp)

if(WIN32)
    target_link_libraries(oop_server ws2_32)
    target_link_libraries(oop_client ws2_32)
endif()
