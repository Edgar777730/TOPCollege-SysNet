project(server_chat)

add_executable(chat3_server server.cpp)
add_executable(chat3_client client.cpp)

if(WIN32)
    target_link_libraries(chat3_server ws2_32)
    target_link_libraries(chat3_client ws2_32)
endif()
