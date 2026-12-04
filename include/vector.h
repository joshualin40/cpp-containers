#pragma once 

#include <cstddef>
#include <exception> 
#include <limits> 
#include <utility> 
#include <type_traits>
#include "allocator.h"
#include "../iterators/vector_iterator.h"

namespace ft
{
    template <typename T, typename Allocator = ft::Allocator<T>>
    class Vector
    {
    public:
        using reference = T&; 
        using const_reference = const T&;
        using value_type = T;
        using size_type = std::size_t;
        using iterator = VectorIterator<T>;
        using const_iterator = VectorIterator<T>;

        Vector() = default; 

        explicit Vector(size_type count,
                        const Allocator &alloc = Allocator()) {
            m_allocator = alloc; 
            for (int i = 0; i < count; ++i)
                push_back(T()); 
        }
        Vector(size_type count, const T& value,
               const Allocator &alloc = Allocator()) {
            for (int i = 0; i < count; ++i)
                push_back(T(value)); 
        }

        Vector(const Vector& other) {
            m_first = m_allocator.allocate(other.capacity());
            for (int i = 0; i < other.size(); ++i) {
                m_allocator.construct(m_first + i, other[i]);
            }
            m_last = m_first + other.size();
            m_end = m_first + other.capacity();
        }
        Vector& operator=(const Vector& other) {
            if (this == &other)
                return (*this);
            
            for (int i = 0; i < size(); ++i) {
                m_allocator.destroy(m_first + i);
            }
            m_allocator.deallocate(m_first, size()); 

            m_first = m_allocator.allocate(other.capacity());
            for (int i = 0; i < other.size(); ++i) {
                m_allocator.construct(m_first + i, std::move_if_noexcept(other[i]));
            }
            m_last = m_first + other.size();
            m_end = m_first + other.capacity();

            return (*this);
        }

        Vector(Vector&& other) noexcept {
            if (this == &other)
                return; 
            
            m_first = other.m_first; 
            m_last = other.m_last; 
            m_end = other.m_end; 

            other.m_first = nullptr; 
            other.m_last = nullptr; 
            other.m_end = nullptr;
        }
        Vector& operator=(Vector&& other) noexcept {
            if (this == &other)
                return (*this); 
            
            for (int i = 0; i < size(); ++i) {
                m_allocator.destroy(m_first + i);
            }
            m_allocator.deallocate(m_first, size()); 
            
            m_first = other.m_first; 
            m_last = other.m_last; 
            m_end = other.m_end; 

            other.m_first = nullptr; 
            other.m_last = nullptr; 
            other.m_end = nullptr;

            return (*this); 
        }
        
        // Element access
        reference at(std::size_t pos ) {
            if (pos >= size()) // remember it is zero indexed
                throw std::out_of_range("Out of range"); 
            return *(m_first + pos); 
        }
        const_reference at(std::size_t pos) const {
            if (pos >= size()) // remember it is zero indexed
                throw std::out_of_range("Out of range"); 
            return *(m_first + pos); 
        }
        reference operator[]( std::size_t pos ) {
            return *(m_first + pos); 
        }
        const_reference operator[](std::size_t pos) const {
            return *(m_first + pos); 
        }
        reference front() {
            return *(m_first); 
        }
        const_reference front() const {
            return *(m_first); 
        }
        reference back() {
            return *(m_last - 1); 
        }
        const_reference back() const {
            return *(m_last - 1); 
        }

        // Iterators
        iterator begin() {
            return iterator(m_first); 
        }
        const_iterator begin() const {
            return const_iterator(m_first);
        }
        iterator end() {
            return iterator(m_last); 
        }
        const_iterator end() const {
            return const_iterator(m_last); 
        }

        // Lookup (not a std::vector member; behaves like std::find, returns end() if not found)
        iterator find(const T& value) {
            for (int i = 0; i < size(); ++i) {
                if (m_first[i] == value)
                    return iterator(m_first + i);
            }
            return iterator(m_end); 
        }
        const_iterator find(const T& value) const {
            for (int i = 0; i < size(); ++i) {
                if (m_first[i] == value)
                    return const_iterator(m_first + i);
            }
            return const_iterator(m_end); 
        }

        // Capacity
        bool empty() const
        {
            return m_first == m_last;
        }
        std::size_t size() const
        {
            if (m_first == nullptr) return 0;
            return m_last - m_first;
        }
        std::size_t capacity() const
        {
            if (m_first == nullptr) return 0;
            return m_end - m_first;
        }

        // Modifiers
        // Erases all elements from the container, leaves the capacity of the unchanged
        void clear() {
            for (int i = 0; i < size(); ++i) {
                m_allocator.destroy(m_first + i);
            }
            m_last = m_first; 
        }

        iterator insert(const_iterator pos, const T& value) {
            T temp = value; 
            size_type index = (pos - const_iterator(m_first)); 

            if (size() == capacity()) {
                (capacity() == 0) ? reallocate(1) : reallocate(capacity() * 2); 
                
                for (size_type i = size(); i > index; --i) {
                    m_allocator.construct(m_first + i, std::move_if_noexcept(m_first[i - 1])); 
                    m_allocator.destroy(m_first + i -1); 
                }
                m_allocator.construct(m_first + index, std::move_if_noexcept(temp)); 
                m_last++; 
                return iterator(m_first + index); 
            }
            else {
                for (size_type i = size(); i > index; --i) {
                    m_allocator.construct(m_first + i, std::move_if_noexcept(m_first[i - 1])); 
                    m_allocator.destroy(m_first + i -1); 
                }
                m_allocator.construct(m_first + index, std::move_if_noexcept(temp)); 
                m_last++; 
                return iterator(m_first + index); 
            }
        }
        iterator insert(const_iterator pos, T&& value) {
        {
            T temp = value; 
            size_type index = (pos - const_iterator(m_first)); 

            if (size() == capacity()) 
                (capacity() == 0) ? reallocate(1) : reallocate(capacity() * 2); 
                
            for (size_type i = size(); i > index; --i) {
                m_allocator.construct(m_first + i, std::move_if_noexcept(m_first[i - 1])); 
                m_allocator.destroy(m_first + i -1); 
            }
            m_allocator.construct(m_first + index, std::move_if_noexcept(temp)); 
            m_last++; 
            return iterator(m_first + index); 
        }
        }
        iterator insert(const_iterator pos, size_type count, const T& value) {
            size_type index = (pos - const_iterator(m_first));
            if (count == 0)
                return iterator(m_first + index);

            T temp = value;

            if (size() + count > capacity()) {
                size_type new_cap = (capacity() == 0) ? 1 : capacity() * 2;
                if (new_cap < size() + count)
                    new_cap = size() + count;
                reallocate(new_cap);
            }

            for (size_type i = size(); i > index; --i) {
                m_allocator.construct(m_first + i - 1 + count, std::move_if_noexcept(m_first[i - 1]));
                m_allocator.destroy(m_first + i - 1);
            }

            for (size_type i = 0; i < count; ++i)
                m_allocator.construct(m_first + index + i, temp);

            m_last += count;
            return iterator(m_first + index);
        }

        iterator erase(const_iterator pos) {
            size_type index = (pos - const_iterator(m_first)); 

            m_allocator.destroy(m_first + index);

            for (int i = index; i < size() - 1; ++i) {
                m_allocator.construct(m_first + i, std::move_if_noexcept(m_first[i + 1]));
                m_allocator.destroy(m_first + i + 1); 
            }
            m_last--; 
            return iterator(m_first + index); 
        }
 
        iterator erase(const_iterator first, const_iterator last) {
            size_type first_index = (first - const_iterator(m_first));
            size_type last_index = (last - const_iterator(m_first));
            size_type difference = (last - first);

            if (difference == 0)
                return iterator(m_first + first_index);

            for (size_type i = first_index; i < last_index; ++i)
                m_allocator.destroy(m_first + i);

            size_type new_size = size() - difference;
            for (size_type i = first_index; i < new_size; ++i) {
                m_allocator.construct(m_first + i, std::move_if_noexcept(m_first[i + difference]));
                m_allocator.destroy(m_first + i + difference);
            }

            m_last -= difference;
            return iterator(m_first + first_index);
        }

        void push_back(const T& value)
        {
            emplace_back(value); 
        }
        void push_back(T&& value) {
            emplace_back(std::move(value)); 
        }

        template <typename... Args>
        T& emplace_back(Args&&... args) {
            if (size() == capacity()) {
                T temp(std::forward<Args>(args)...); //perfectly forward args that were passed in
                                                    //  to invoke correct constructor
                size() == 0 ? reallocate(1) : reallocate(size() * 2);
                m_allocator.construct(m_last++, std::move_if_noexcept(temp));
            }
            else {
                m_allocator.construct(m_last++,  T(std::forward<Args>(args)...)); // preserves value category what we're emplacing
            }
            return *std::prev(m_last);
        }

        void pop_back() {
            m_last--; 
            m_last->~T(); 
        }
        
        ~Vector() {
            for (int i = 0; i < size(); ++i)
            {
                m_allocator.destroy(m_first + i); 
            }
            m_allocator.deallocate(m_first, size()); 
        }
    private:

        void reallocate(size_t mem) 
        {       
            T* prev_buffer = m_first;
            size_t prev_size = size(); 

            m_first = m_allocator.allocate(mem); // using ft::Allocator
            m_last = m_first + prev_size; // size stays the same
            m_end = m_first + mem;

            for (int i = 0; i < prev_size; ++i)
            {
                m_allocator.construct(m_first + i, std::move_if_noexcept(prev_buffer[i])); // move old contents into new buffer
            }

            if (prev_buffer == nullptr) // there were no elements previously
                return;

            for (int i = 0; i < prev_size; ++i)
            {
                m_allocator.destroy(prev_buffer+i); // destroy all previous elements
            }
            m_allocator.deallocate(prev_buffer, prev_size * sizeof(T)); 
        }
        T *m_first = nullptr;
        T *m_last = nullptr; // points one past the last element
        T *m_end = nullptr; // points one past the total allocated memory 
        [[no_unique_address]] Allocator m_allocator; 
    };
} 