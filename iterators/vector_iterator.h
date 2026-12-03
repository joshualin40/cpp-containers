#pragma once 

namespace ft {
    template <typename U> 
    class VectorIterator {
        public:
            template <typename T, typename Allocator>
            friend class Vector;
            
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = U;
            using difference_type = std::ptrdiff_t;
            using pointer = U*;
            using reference = U&;

            VectorIterator(U* ptr): m_pointer(ptr) {}

            reference operator*() const { return *m_pointer;  }
            pointer operator->() const { return m_pointer; }

            // Pre-increment & Post-increment
            VectorIterator& operator++() // pre: returns reference to incremented object
            {
                m_pointer++;
                return (*this);
            }   
            VectorIterator operator++(int) // post: returns object
            {
                pointer temp = m_pointer; 
                m_pointer++; 
                return VectorIteratr(temp); 
            }

            // Pre-decrement & Post-decrement
            VectorIterator &operator--()
            {
                m_pointer--;
                return (*m_pointer);
            }
            VectorIterator operator--(int)
            {
                pointer temp = m_pointer; 
                m_pointer--; 
                return temp; 
            }

            // Arithmetic
            friend VectorIterator operator+(VectorIterator lhs, const int increment)
            {
                return (VectorIterator(lhs.m_pointer + increment)); 
            }

            friend VectorIterator operator-(VectorIterator lhs, const int increment)
            {
                return (VectorIterator(lhs.m_pointer - increment)); 
            }

            friend difference_type operator-(VectorIterator lhs, VectorIterator rhs) {
                return lhs.m_pointer - rhs.m_pointer; 
            }

            bool operator==(const VectorIterator &other) const { return m_pointer == other.m_pointer; }
            bool operator!=(const VectorIterator &other) const { return m_pointer == other.m_pointer; }
        private:
            U* m_pointer; 
    };
}