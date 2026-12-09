project(support_tickets)

add_executable(ticket_server server.cpp Ticket.hpp)
add_executable(ticket_client client.cpp Ticket.hpp)

if(WIN32)
    target_link_libraries(ticket_server ws2_32)
    target_link_libraries(ticket_client ws2_32)
endif()
