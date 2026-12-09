project(broadcast_chat)

add_executable(chat4_server server.cpp)
add_executable(chat4_client client.cpp)

if(WIN32)
    target_link_libraries(chat4_server ws2_32)
    target_link_libraries(chat4_client ws2_32)
endif()
