#pragma once

#ifndef SERIALIZED_DATA_HPP
#define SERIALIZED_DATA_HPP

#include <network_common.hpp>

#include <cstdint>
#include <cstring>
#include <ostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

class Data
{
public:
    Data(std::string nickname, std::string text, const std::string& colorName)
        : m_nickname(std::move(nickname))
        , m_text(std::move(text))
        , m_color(ColorFromString(colorName))
    {
    }

    Data(std::string nickname, std::string text, int colorCode)
        : m_nickname(std::move(nickname))
        , m_text(std::move(text))
        , m_color(colorCode)
    {
    }

    std::vector<uint8_t> Serialize() const
    {
        const size_t nickLen = m_nickname.size();
        const size_t textLen = m_text.size();
        const size_t payloadLen = sizeof(size_t) + nickLen + sizeof(int) + textLen;

        std::vector<uint8_t> buffer(sizeof(size_t) + payloadLen);
        size_t offset = 0;

        std::memcpy(buffer.data() + offset, &payloadLen, sizeof(size_t));
        offset += sizeof(size_t);

        std::memcpy(buffer.data() + offset, &nickLen, sizeof(size_t));
        offset += sizeof(size_t);

        if (nickLen > 0)
        {
            std::memcpy(buffer.data() + offset, m_nickname.data(), nickLen);
            offset += nickLen;
        }

        std::memcpy(buffer.data() + offset, &m_color, sizeof(int));
        offset += sizeof(int);

        if (textLen > 0)
        {
            std::memcpy(buffer.data() + offset, m_text.data(), textLen);
        }

        return buffer;
    }

    static Data Deserialize(const std::vector<uint8_t>& buffer)
    {
        if (buffer.size() < sizeof(size_t) * 2 + sizeof(int))
        {
            throw std::runtime_error("Buffer too small");
        }

        size_t offset = sizeof(size_t); // пропускаем общую длину пакета
        size_t nickLen = 0;
        int colorCode = 0;

        std::memcpy(&nickLen, buffer.data() + offset, sizeof(size_t));
        offset += sizeof(size_t);

        if (buffer.size() < offset + nickLen + sizeof(int))
        {
            throw std::runtime_error("Incomplete nickname data");
        }

        std::string nickname(reinterpret_cast<const char*>(buffer.data() + offset), nickLen);
        offset += nickLen;

        std::memcpy(&colorCode, buffer.data() + offset, sizeof(int));
        offset += sizeof(int);

        const size_t textLen = buffer.size() - offset;
        std::string text(reinterpret_cast<const char*>(buffer.data() + offset), textLen);

        return Data(std::move(nickname), std::move(text), colorCode);
    }

    static std::vector<uint8_t> ReadRawFrom(socket_t sock)
    {
        size_t payloadLen = 0;
        ssize_t headerBytes = recv(sock, reinterpret_cast<char*>(&payloadLen), static_cast<netsize_t>(sizeof(payloadLen)), 0);
        if (headerBytes <= 0)
        {
            throw std::runtime_error("Connection closed");
        }

        std::vector<uint8_t> data(sizeof(size_t) + payloadLen, 0);
        std::memcpy(data.data(), &payloadLen, sizeof(size_t));

        size_t totalRead = 0;
        while (totalRead < payloadLen)
        {
            ssize_t bytes = recv(
                sock,
                reinterpret_cast<char*>(data.data() + sizeof(size_t) + totalRead),
                static_cast<netsize_t>(payloadLen - totalRead),
                0
            );
            if (bytes <= 0)
            {
                throw std::runtime_error("Connection closed during payload");
            }
            totalRead += static_cast<size_t>(bytes);
        }

        return data;
    }

    friend std::ostream& operator<<(std::ostream& os, const Data& data)
    {
        if (data.m_color != 0)
        {
            os << "\033[" << data.m_color << "m[" << data.m_nickname << "]: " << data.m_text << "\033[0m";
        }
        else
        {
            os << "[" << data.m_nickname << "]: " << data.m_text;
        }
        return os;
    }

private:
    static int ColorFromString(const std::string& name)
    {
        static const std::unordered_map<std::string, int> colors = {
            {"default", 0},
            {"black",   30},
            {"red",     31},
            {"green",   32},
            {"yellow",  33},
            {"blue",    34},
            {"magenta", 35},
            {"cyan",    36},
            {"white",   37}
        };

        auto it = colors.find(name);
        return it != colors.end() ? it->second : 0;
    }

    std::string m_nickname;
    std::string m_text;
    int m_color = 0;
};

#endif // SERIALIZED_DATA_HPP
