#ifndef SRC_LIST_LIST_H
#define SRC_LIST_LIST_H
class List
{
public:
    List() = default;
    ~List()
    {
        while (head != nullptr)
        {
            Node *temp = head;
            head = head->next;
            delete temp;
        }

        tail = nullptr;
    }

    std::string RPUSH(std::vector<std::string> value)
    {
        isExisted();
        for (int i = 0; i < value.size(); ++i)
        {
            tail->next = new Node(value[i], tail);
            tail = tail->next;
            length++;
        }

        return std::to_string(length);
    }

private:
    void isExisted()
    {
        if (head == nullptr)
        {
            head = new Node();
            tail = head;
            return;
        }
        return;
    }
    struct Node
    {
        Node *next{nullptr};
        Node *prev{nullptr};
        std::string value{};
        Node() {}
        Node(std::string value, Node *old) : value(value)
        {
            next = nullptr;
            prev = old;
        }
    };
    Node *head{nullptr};
    Node *tail{nullptr};
    int length{0};
};

class ListManager
{
public:
    std::string RPUSH(std::string name, std::vector<std::string> value)
    {
        return m_lists[name].RPUSH(value);
    }

private:
    std::unordered_map<std::string, List> m_lists{};
};

#endif