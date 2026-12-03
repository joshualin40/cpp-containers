#pragma once

namespace ft {

    template<typename T>
    class List; 

    struct NodeBase
    {
        NodeBase *prev;
        NodeBase *next;
    };

    template <typename T>
    struct Node : NodeBase // Node "is-a" NodeBase
    {
        T val;

        Node(const T &val, NodeBase *prev = nullptr, NodeBase *next = nullptr) : val(val), NodeBase(prev, next) {}
    };

    template <typename U>
    class ListIterator
        {
        public:
            template <typename T> 
            friend class List;
            
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = U;
            using difference_type = std::ptrdiff_t;
            using pointer = U*;
            using reference = U&;

            explicit ListIterator(NodeBase *node = nullptr) : m_node(node) {}

            reference operator*() const { return static_cast<Node<U> *>(m_node)->val; }
            pointer operator->() const { return &(static_cast<Node<U> *>(m_node)->val); }

            // Pre-increment & Post-increment
            ListIterator &operator++() // pre: returns reference to incremented object
            {
                m_node = static_cast<Node<U>*>(m_node)->next;
                return *this;
            }
            ListIterator operator++(int) // post: returns object
            {
                auto tmp = *this;
                ++(*this);
                return tmp;
            }

            // Pre-decrement & Post-decrement
            ListIterator &operator--()
            {
                m_node = static_cast<Node<U> *>(m_node)->prev;
                return *this;
            }
            ListIterator operator--(int)
            {
                auto tmp = *this;
                --(*this);
                return tmp;
            }

            // Arithmetic
            friend ListIterator operator+(ListIterator lhs, const int increment)
            {
                for (int i = 0; i < increment; ++i)
                {
                    lhs++;
                }
                return lhs;
            }

            friend ListIterator operator-(ListIterator lhs, const int increment)
            {
                for (int i = 0; i < increment; ++i)
                {
                    lhs--;
                }
                return lhs;
            }
            bool operator==(const ListIterator &other) const { return m_node == other.m_node; }
            bool operator!=(const ListIterator &other) const { return m_node != other.m_node; }

        private:
            NodeBase *m_node;
    };
}