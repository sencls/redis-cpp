#ifndef SRC_DATA_DATA_H
#define SRC_DATA_DATA_H
#include <unordered_map>
#include <string>
#include <unordered_map>
#include <chrono>
#include <optional>

#include "../list/list.h"

class Data
{
public:
    Data()
    {
        m_lists = std::make_unique<ListManager>();
    }
    struct Value
    {
        std::string m_value;
        std::optional<std::chrono::steady_clock::time_point> expiry_at;
    };

    std::unordered_map<std::string, Value> m_map{};

    std::unique_ptr<ListManager> m_lists{};
};
#endif