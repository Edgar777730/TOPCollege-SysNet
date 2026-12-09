#pragma once

#include <network_common.hpp>
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include <stdexcept>

struct SupportTicket {
    std::string applicant_name;
    std::string issue_description;
    std::string priority;
    double resolution_hours = 0.0;

    std::vector<char> serialize() const {
        std::vector<char> buffer;

        auto writeString = [&buffer](const std::string& str) {
            uint32_t len = htonl(static_cast<uint32_t>(str.size()));
            const char* len_ptr = reinterpret_cast<const char*>(&len);
            buffer.insert(buffer.end(), len_ptr, len_ptr + sizeof(len));
            buffer.insert(buffer.end(), str.begin(), str.end());
            };

        writeString(applicant_name);
        writeString(issue_description);
        writeString(priority);

        uint64_t raw_double = 0;
        std::memcpy(&raw_double, &resolution_hours, sizeof(double));
        const char* dbl_ptr = reinterpret_cast<const char*>(&raw_double);
        buffer.insert(buffer.end(), dbl_ptr, dbl_ptr + sizeof(raw_double));

        return buffer;
    }

    static SupportTicket deserialize(const char* data, size_t size) {
        size_t offset = 0;

        auto readString = [&](std::string& out) {
            if (offset + sizeof(uint32_t) > size) {
                throw std::runtime_error("Corrupted packet: missing string length");
            }
            uint32_t net_len = 0;
            std::memcpy(&net_len, data + offset, sizeof(uint32_t));
            offset += sizeof(uint32_t);

            uint32_t len = ntohl(net_len);
            if (offset + len > size) {
                throw std::runtime_error("Corrupted packet: incomplete string data");
            }
            out.assign(data + offset, len);
            offset += len;
            };

        SupportTicket ticket;
        readString(ticket.applicant_name);
        readString(ticket.issue_description);
        readString(ticket.priority);

        if (offset + sizeof(uint64_t) > size) {
            throw std::runtime_error("Corrupted packet: missing resolution_hours");
        }
        uint64_t raw_double = 0;
        std::memcpy(&raw_double, data + offset, sizeof(uint64_t));
        std::memcpy(&ticket.resolution_hours, &raw_double, sizeof(double));

        return ticket;
    }
};
