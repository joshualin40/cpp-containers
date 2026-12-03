#include <gtest/gtest.h>
#include <memory>
#include <stdexcept>
#include <string>
#include "vector.h"
#include "allocator.h"


using namespace ft;

namespace {
    // Counts live instances and copies so tests can check construction/destruction.
    struct Counted {
        static int alive, copies;
        int value;
        explicit Counted(int v) : value(v) { ++alive; }
        Counted(const Counted& o) : value(o.value) { ++alive; ++copies; }
        Counted(Counted&& o) noexcept : value(o.value) { ++alive; }
        ~Counted() { --alive; }
    };
    int Counted::alive = 0;
    int Counted::copies = 0;
}

TEST(vector_test, default_constructor) {
    Vector<int> v;
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.size(), 0u);
    EXPECT_EQ(v.capacity(), 0u);
    EXPECT_THROW(v.at(0), std::out_of_range);
}

TEST(vector_test, push_back) {
    Vector<int> v;
    const std::size_t caps[] = {1, 2, 4, 4, 8};
    for (int i = 0; i < 5; ++i) {
        v.push_back(i);
        EXPECT_EQ(v.size(), i + 1u);
        EXPECT_EQ(v.capacity(), caps[i]);
    }
    for (int i = 0; i < 5; ++i)
        EXPECT_EQ(v[i], i); // values survive reallocation
}

TEST(vector_test, push_back_rvalue_moves) {
    Counted::copies = 0;
    Vector<Counted> v;
    v.push_back(Counted(1));
    v.push_back(Counted(2)); // includes a reallocation
    EXPECT_EQ(Counted::copies, 0);
}

TEST(vector_test, push_back_own_element_when_full) {
    // the reference points into the buffer that's about to be reallocated
    Vector<std::string> v;
    v.push_back(std::string(64, 'a'));
    v.push_back(std::string(64, 'b'));
    ASSERT_EQ(v.size(), v.capacity());
    v.push_back(v[0]); // v[0] is a const_reference, ie const T& 
                    // if we need to resize, first need to save element 
    EXPECT_EQ(v[2], std::string(64, 'a'));
}

TEST(vector_test, at_and_subscript) {
    Vector<std::string> v;
    for (int i = 0; i < 5; ++i)
        v.push_back("item" + std::to_string(i));

    EXPECT_EQ(v[0], "item0");
    EXPECT_EQ(v.at(4), "item4");
    EXPECT_EQ(&v[2], &v.at(2));
    EXPECT_THROW(v.at(5), std::out_of_range); // past size, though within capacity
    EXPECT_THROW(v.at(static_cast<std::size_t>(-1)), std::out_of_range);

    v[1] = "x";
    v.at(3) = "y";
    EXPECT_EQ(v.at(1), "x");
    EXPECT_EQ(v[3], "y");

    const Vector<std::string>& cv = v;
    EXPECT_EQ(cv[1], "x");
    EXPECT_EQ(cv.at(3), "y");
    EXPECT_THROW(cv.at(5), std::out_of_range);
}

TEST(vector_test, front_and_back) {
    Vector<int> v;
    v.push_back(42);
    EXPECT_EQ(&v.front(), &v.back()); // single element

    v.push_back(1);
    v.push_back(2);
    EXPECT_EQ(v.front(), 42);
    EXPECT_EQ(v.back(), 2);
    EXPECT_EQ(v.back(), 2); // repeatable, doesn't modify
    EXPECT_EQ(v.size(), 3u);

    v.front() = 7;
    v.back() = 9;
    EXPECT_EQ(v[0], 7);
    EXPECT_EQ(v[2], 9);

    const Vector<int>& cv = v;
    EXPECT_EQ(cv.front(), 7);
    EXPECT_EQ(cv.back(), 9);
}

TEST(vector_test, pop_back) {
    Vector<int> v;
    for (int i = 0; i < 5; ++i)
        v.push_back(i);

    v.pop_back();
    EXPECT_EQ(v.size(), 4u);
    EXPECT_EQ(v.back(), 3);
    EXPECT_EQ(v.capacity(), 8u); // never shrinks
    EXPECT_THROW(v.at(4), std::out_of_range);

    while (!v.empty())
        v.pop_back();
    EXPECT_EQ(v.capacity(), 8u);

    v.push_back(10); // reuses the buffer
    EXPECT_EQ(v.front(), 10);
    EXPECT_EQ(v.capacity(), 8u);
}

TEST(vector_test, destroys_every_element_once) {
    Counted::alive = 0;
    {
        Vector<Counted> v;
        for (int i = 0; i < 5; ++i)
            v.push_back(Counted(i));
        EXPECT_EQ(Counted::alive, 5); // reallocation destroyed the old copies

        v.pop_back();
        EXPECT_EQ(Counted::alive, 4);
    }
    EXPECT_EQ(Counted::alive, 0);
}

TEST(vector_test, zero_size) {
    Vector<int> v;
    ASSERT_EQ(v.size(), 0);
    ASSERT_EQ(v.capacity(), 0); 
}

TEST(vector_test, push_back_lvalue_copies) {
    Counted::copies = 0;
    Vector<Counted> v;
    Counted c(5);
    v.push_back(c);
    EXPECT_EQ(Counted::copies, 1); // exactly one copy, none on reallocation
    EXPECT_EQ(c.value, 5);         // source untouched
    EXPECT_EQ(v[0].value, 5);
}

TEST(vector_test, push_back_move_only_type) {
    // must compile and work for types with no copy constructor
    Vector<std::unique_ptr<int>> v;
    for (int i = 0; i < 5; ++i)
        v.push_back(std::make_unique<int>(i));
    for (int i = 0; i < 5; ++i)
        EXPECT_EQ(*v[i], i);
}

TEST(vector_test, push_back_many) {
    Vector<std::string> v;
    for (int i = 0; i < 1000; ++i)
        v.push_back(std::to_string(i));
    EXPECT_EQ(v.size(), 1000u);
    EXPECT_GE(v.capacity(), 1000u);
    for (int i = 0; i < 1000; ++i)
        EXPECT_EQ(v[i], std::to_string(i));
}

TEST(vector_test, elements_are_contiguous) {
    Vector<int> v;
    for (int i = 0; i < 10; ++i)
        v.push_back(i);
    for (std::size_t i = 0; i < v.size(); ++i)
        EXPECT_EQ(&v[i], &v[0] + i);
}

TEST(vector_test, no_reallocation_within_capacity) {
    Vector<int> v;
    for (int i = 0; i < 3; ++i)
        v.push_back(i);
    ASSERT_EQ(v.capacity(), 4u);
    int* before = &v[0];
    v.push_back(3); // fills the last free slot
    EXPECT_EQ(&v[0], before); // references stay valid
}

TEST(vector_test, empty_after_push_and_pop) {
    Vector<int> v;
    v.push_back(1);
    EXPECT_FALSE(v.empty());
    v.pop_back();
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.size(), 0u);
    EXPECT_THROW(v.at(0), std::out_of_range);
}

TEST(vector_test, const_capacity_queries) {
    Vector<int> v;
    v.push_back(1);
    const Vector<int>& cv = v;
    EXPECT_FALSE(cv.empty());
    EXPECT_EQ(cv.size(), 1u);
    EXPECT_EQ(cv.capacity(), 1u);
}

// ---------- Constructors & assignment ----------

TEST(vector_test, count_constructor) {
    Vector<int> v(3);
    EXPECT_EQ(v.size(), 3u);
    EXPECT_GE(v.capacity(), 3u);
    for (std::size_t i = 0; i < v.size(); ++i)
        EXPECT_EQ(v[i], 0); // value-initialized

    Vector<int> empty(0);
    EXPECT_TRUE(empty.empty());
}

TEST(vector_test, count_value_constructor) {
    Vector<std::string> v(4, "hi");
    EXPECT_EQ(v.size(), 4u);
    for (std::size_t i = 0; i < v.size(); ++i)
        EXPECT_EQ(v[i], "hi");
}

TEST(vector_test, copy_constructor) {
    Vector<std::string> a;
    a.push_back("x");
    a.push_back("y");
    Vector<std::string> b(a);
    EXPECT_EQ(b.size(), 2u);
    EXPECT_EQ(b[0], "x");
    EXPECT_EQ(b[1], "y");
    EXPECT_NE(&b[0], &a[0]); // deep copy

    b[0] = "changed";
    EXPECT_EQ(a[0], "x"); // independent
}

TEST(vector_test, copy_assignment) {
    Vector<std::string> a;
    a.push_back("x");
    a.push_back("y");
    Vector<std::string> b;
    b.push_back("old");
    b = a;
    EXPECT_EQ(b.size(), 2u);
    EXPECT_EQ(b[0], "x");
    EXPECT_EQ(b[1], "y");
    EXPECT_NE(&b[0], &a[0]);

    // b = b; // self-assignment is a no-op
    // EXPECT_EQ(b.size(), 2u);
    // EXPECT_EQ(b[1], "y");
}

TEST(vector_test, move_constructor) {
    Counted::copies = 0;
    Vector<Counted> a;
    a.push_back(Counted(1));
    a.push_back(Counted(2));
    Counted* buffer = &a[0];

    Vector<Counted> b(std::move(a));
    EXPECT_EQ(b.size(), 2u);
    EXPECT_EQ(&b[0], buffer); // steals the buffer
    EXPECT_EQ(Counted::copies, 0);
    EXPECT_TRUE(a.empty()); // guaranteed empty by std::vector
}

TEST(vector_test, move_assignment) {
    Counted::alive = 0;
    {
        Vector<Counted> a;
        a.push_back(Counted(1));
        a.push_back(Counted(2));
        Counted* buffer = &a[0];

        Vector<Counted> b;
        b.push_back(Counted(9));
        b = std::move(a);
        EXPECT_EQ(b.size(), 2u);
        EXPECT_EQ(&b[0], buffer);
        EXPECT_EQ(b[1].value, 2);
        EXPECT_EQ(Counted::alive, 2); // b's old element was destroyed
    }
    EXPECT_EQ(Counted::alive, 0);
}

// ---------- Operations ----------

TEST(vector_test, emplace_back) {
    Vector<std::pair<int, std::string>> v;
    auto& ref = v.emplace_back(1, "one"); // constructs in place from args
    EXPECT_EQ(&ref, &v.back());
    v.emplace_back(2, "two"); // triggers reallocation
    EXPECT_EQ(v[0].second, "one");
    EXPECT_EQ(v[1].first, 2);
}

TEST(vector_test, begin_end) {
    Vector<int> v;
    EXPECT_EQ(v.begin(), v.end()); // empty range

    for (int i = 0; i < 4; ++i)
        v.push_back(i);
    EXPECT_EQ(v.end() - v.begin(), 4);
    EXPECT_EQ(&*v.begin(), &v.front());

    int expected = 0;
    for (int& x : v) // range-for works
        EXPECT_EQ(x, expected++);

    *v.begin() = 10;
    EXPECT_EQ(v[0], 10);

    const Vector<int>& cv = v;
    EXPECT_EQ(cv.size(), v.size()); 
    EXPECT_EQ(cv.end() - cv.begin(), 4);
    EXPECT_EQ(*cv.begin(), 10);
}

TEST(vector_test, clear) {
    Counted::alive = 0;
    Vector<Counted> v;
    for (int i = 0; i < 3; ++i)
        v.push_back(Counted(i));
    std::size_t cap = v.capacity();

    v.clear();
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(Counted::alive, 0);  // elements destroyed
    EXPECT_EQ(v.capacity(), cap);  // memory kept

    v.push_back(Counted(7)); // still usable
    EXPECT_EQ(v[0].value, 7);
}

TEST(vector_test, insert_single) {
    Vector<std::string> v;
    v.insert(v.begin(), std::string("b"));      // into empty
    // ASSERT_EQ(v.size(), 1u);

    // const std::string a = "a";
    // auto it = v.insert(v.begin(), a);           // front, lvalue
    // EXPECT_EQ(*it, "a");
    // EXPECT_EQ(a, "a");                          // source untouched

    // it = v.insert(v.begin() + 1, std::string("mid")); // middle, rvalue
    // EXPECT_EQ(it, v.begin() + 1);

    // v.insert(v.begin() + v.size(), std::string("end")); // past last element
    // ASSERT_EQ(v.size(), 4u);
    // const char* expected[] = {"a", "mid", "b", "end"};
    // for (std::size_t i = 0; i < v.size(); ++i)
    //     EXPECT_EQ(v[i], expected[i]);
}

TEST(vector_test, erase_single) {
    Counted::alive = 0;
    {
        Vector<Counted> v;
        for (int i = 0; i < 4; ++i)
            v.push_back(Counted(i)); // 0 1 2 3

        auto it = v.erase(v.begin() + 1); // 0 2 3
        EXPECT_EQ(it->value, 2);          // points to the next element
        ASSERT_EQ(v.size(), 3u);
        EXPECT_EQ(v[0].value, 0);
        EXPECT_EQ(v[2].value, 3);
        EXPECT_EQ(Counted::alive, 3);     // exactly one destroyed

        it = v.erase(v.begin() + 2);      // last element
        EXPECT_EQ(it, v.begin() + 2);     // one past the new last
        EXPECT_EQ(v.size(), 2u);
    }
    EXPECT_EQ(Counted::alive, 0);
}

// TODO: uncomment once insert(pos, count, value) and erase(first, last) are implemented
// TEST(vector_test, insert) {
//     Vector<std::string> v;
//     v.push_back("a");
//     v.push_back("c");

//     auto it = v.insert(v.begin() + 1, std::string("b")); // middle, rvalue
//     EXPECT_EQ(*it, "b");
//     EXPECT_EQ(it, v.begin() + 1);

//     const std::string front = "start";
//     v.insert(v.begin(), front);      // front, lvalue
//     v.insert(v.end(), "end");        // back
//     ASSERT_EQ(v.size(), 5u);
//     const char* expected[] = {"start", "a", "b", "c", "end"};
//     for (std::size_t i = 0; i < v.size(); ++i)
//         EXPECT_EQ(v[i], expected[i]);

//     it = v.insert(v.begin() + 2, 3, "x"); // count overload
//     EXPECT_EQ(it, v.begin() + 2);
//     EXPECT_EQ(v.size(), 8u);
//     EXPECT_EQ(v[2], "x");
//     EXPECT_EQ(v[4], "x");
//     EXPECT_EQ(v[5], "b");

//     v.insert(v.begin(), v[7]); // own element, may reallocate
//     EXPECT_EQ(v[0], "end");
// }

// TEST(vector_test, erase) {
//     Counted::alive = 0;
//     Vector<Counted> v;
//     for (int i = 0; i < 6; ++i)
//         v.push_back(Counted(i)); // 0 1 2 3 4 5

//     auto it = v.erase(v.begin() + 1); // 0 2 3 4 5
//     EXPECT_EQ(it->value, 2);          // points to the next element
//     EXPECT_EQ(v.size(), 5u);
//     EXPECT_EQ(Counted::alive, 5);

//     it = v.erase(v.begin() + 1, v.begin() + 3); // 0 4 5
//     EXPECT_EQ(it->value, 4);
//     ASSERT_EQ(v.size(), 3u);
//     EXPECT_EQ(v[0].value, 0);
//     EXPECT_EQ(v[2].value, 5);
//     EXPECT_EQ(Counted::alive, 3);

//     it = v.erase(v.end() - 1); // erasing the last returns end()
//     EXPECT_EQ(it, v.end());

//     it = v.erase(v.begin(), v.begin()); // empty range is a no-op
//     EXPECT_EQ(v.size(), 2u);
// }

TEST(vector_test, find) {
    Vector<int> v;
    EXPECT_EQ(v.find(1), v.end()); // empty

    v.push_back(5);
    v.push_back(7);
    v.push_back(5);
    auto it = v.find(5);
    EXPECT_EQ(it, v.begin()); // first match
    EXPECT_EQ(v.find(7), v.begin() + 1);
    EXPECT_EQ(v.find(42), v.end());

    const Vector<int>& cv = v;
    EXPECT_EQ(cv.find(7), cv.begin() + 1);
}
