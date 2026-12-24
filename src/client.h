#ifndef SRC_CLIENT_H
#define SRC_CLIENT_H
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <atomic>

#include "util.h"
#include "handler/handler.h"
#include "data/data.h"

class Client
{
public:
    Client(int fd, std::shared_ptr<Handler> handler, std::shared_ptr<Data> db) : m_fd(fd), m_manager(handler), m_dataBase(db)
    {
        m_work = std::thread([this]()
                             { m_manager->HandlerRead(m_fd,buffer,m_dataBase);m_done=true; });
    }
    ~Client()
    {
        if (m_work.joinable())
        {
            m_work.join();
        }
        close(m_fd);
    }
    auto Getdone() const
    {
        return m_done.load();
    }

private:
    int m_fd{};
    std::thread m_work{};
    std::atomic<bool> m_done{false};
    std::string buffer;
    std::shared_ptr<Handler> m_manager{};
    std::shared_ptr<Data> m_dataBase;
};

#endif