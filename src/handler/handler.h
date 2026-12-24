#ifndef SRC_HANDLER_HANDLER_H
#define SRC_HANDLER_HANDLER_H

#include <iostream>
#include <sys/socket.h>
#include <vector>
#include <string>
#include <cerrno>

#include "../data/data.h"

class Handler
{
public:
    enum class Result
    {
        None,
        Error,
        Less,
        Complete,
    };
    struct ParseResult
    {

        Result m_result{Result::None};
        size_t m_consumed{0};
        std::vector<std::string> args{};
        std::string error{};
    };
    void HandlerRead(int m_fd, std::string &buffer, std::shared_ptr<Data> db)
    {
        char msg[1024];
        while (true)
        {
            ssize_t n = read(m_fd, msg, sizeof(msg));
            if (n > 0)
            {
                buffer.append(msg, n);
                while (true)
                {
                    auto parseResult = Parse(buffer);
                    if (parseResult.m_result == Result::Less)
                    {
                        break;
                    }
                    if (parseResult.m_result == Result::Error)
                    {
                        std::cerr << parseResult.error << "\n";
                        return;
                    }
                    std::cout << "HandlerSend()...\n";
                    HandlerSend(m_fd, parseResult.args, db);
                    buffer.erase(0, parseResult.m_consumed);
                }
                continue;
            }
            if (n == 0)
            {
                break;
            }
            if (errno == EINTR)
            {
                continue;
            }

            std::cerr << "read error: handlerRead error\n";
            return;
        }
    }
    void HandlerSend(int m_fd, std::vector<std::string> &buffer, std::shared_ptr<Data> db)
    {
        for (const auto &t : buffer)
        {
            std::cout << t << " ";
        }
        std::cout << std::endl;
        if (buffer[0] == "PING")
        {
            const char *msg = "+PONG\r\n";
            send(m_fd, msg, strlen(msg), 0);
        }
        else if (buffer[0] == "ECHO")
        {
            int length = buffer[1].size();
            std::string prefix = "$" + std::to_string(length) + "\r\n";
            send(m_fd, (prefix + buffer[1] + "\r\n").c_str(), strlen((prefix + buffer[1]).c_str()) + 2, 0);
        }
        else if (buffer[0] == "SET")
        {
            if (buffer.size() == 3)
            {
                db->m_map[buffer[1]].m_value = buffer[2];
                db->m_map[buffer[1]].expiry_at = std::nullopt;
                const char *msg = "+OK\r\n";
                send(m_fd, msg, strlen(msg), 0);
            }
            else if (buffer.size() == 5)
            {
                std::cout << "time ex\n";
                db->m_map[buffer[1]].m_value = buffer[2];
                if (buffer[3] == "EX")
                {
                    using namespace std::chrono_literals;
                    int time = ToNumber(buffer[4]);
                    std::chrono::nanoseconds interval = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::seconds(time));
                    db->m_map[buffer[1]].expiry_at = std::chrono::steady_clock::now() + interval;
                    const char *msg = "+OK\r\n";
                    send(m_fd, msg, strlen(msg), 0);
                }
                else if (buffer[3] == "PX")
                {
                    using namespace std::chrono_literals;
                    int time = ToNumber(buffer[4]);
                    std::chrono::nanoseconds interval = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::milliseconds(time));
                    db->m_map[buffer[1]].expiry_at = std::chrono::steady_clock::now() + interval;
                    const char *msg = "+OK\r\n";
                    send(m_fd, msg, strlen(msg), 0);
                }
            }
        }
        else if (buffer[0] == "GET")
        {
            if (db->m_map.find(buffer[1]) != db->m_map.end())
            {
                if (db->m_map[buffer[1]].expiry_at && db->m_map[buffer[1]].expiry_at < std::chrono::steady_clock::now())
                {
                    db->m_map.erase(buffer[1]);
                    const char *msg = "$-1\r\n";
                    send(m_fd, msg, strlen(msg), 0);
                    return;
                }
                int length = db->m_map[buffer[1]].m_value.size();
                std::string str = db->m_map[buffer[1]].m_value;
                std::string prefix = "$" + std::to_string(length) + "\r\n";
                send(m_fd, (prefix + str + "\r\n").c_str(), strlen((prefix + str).c_str()) + 2, 0);
            }
            else
            {
                const char *msg = "$-1\r\n";
                send(m_fd, msg, strlen(msg), 0);
            }
        }
        else if (buffer[0] == "RPUSH")
        {
            std::vector<std::string> args(buffer.begin() + 2, buffer.end());
            std::string length = db->m_lists->RPUSH(buffer[1], args);
            auto msg = ":" + length + "\r\n";
            send(m_fd, msg.c_str(), strlen(msg.c_str()), 0);
        }
    }

    ParseResult Parse(std::string &buffer)
    {
        auto NextLine = [](const std::string &data, size_t &pos) -> std::string
        {
            size_t end = data.find("\r\n", pos);
            if (end == std::string::npos)
            {
                return {};
            }
            auto subs = data.substr(pos, end - pos);
            pos = end + 2;
            return subs;
        };
        auto GetNumber = [](const std::string &data, const std::string &flag)
        {
            if (flag == "*")
            {
                if (data[0] != '*')
                    return -1;
                int n = 0;
                size_t pos = 1;
                while (pos < data.size())
                {
                    n = n * 10 + data[pos] - '0';
                    pos++;
                }
                return n;
            }
            else if (flag == "$")
            {
                if (data[0] != '$')
                    return -1;
                int n = 0;
                size_t pos = 1;
                while (pos < data.size())
                {
                    n = n * 10 + data[pos] - '0';
                    pos++;
                }
                return n;
            }
            return -1;
        };
        ParseResult result;
        size_t pos = 0;
        auto str = NextLine(buffer, pos);
        if (str.empty())
        {
            result.m_result = Result::Less;
            return result;
        }

        auto cnt = GetNumber(str, "*");
        if (cnt == -1)
        {
            result.m_result = Result::Error;
            result.error = "header is error";
            return result;
        }

        for (int i = 0; i < cnt; ++i)
        {
            auto bulk_line = NextLine(buffer, pos);
            if (bulk_line.empty())
            {
                result.m_result = Result::Less;
                return result;
            }
            int bulk_cnt = GetNumber(bulk_line, "$");
            if (bulk_cnt == -1)
            {
                result.m_result = Result::Error;
                result.error = "bulk header is error";
                return result;
            }
            if (pos + bulk_cnt + 2 > buffer.size())
            {
                result.m_result = Result::Less;
                return result;
            }
            if (buffer[pos + bulk_cnt] != '\r' ||
                buffer[pos + bulk_cnt + 1] != '\n')
            {
                result.m_result = Result::Error;
                result.error = "missing CRLF after bulk string";
                return result;
            }

            result.args.emplace_back(
                std::string(buffer.substr(pos, bulk_cnt)));

            pos += bulk_cnt + 2;
        }
        result.m_result = Result::Complete;
        result.m_consumed = pos;
        return result;
    }
};

#endif