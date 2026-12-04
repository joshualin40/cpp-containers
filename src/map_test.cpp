#include <gtest/gtest.h>
#include "map.h"

#include <algorithm>
#include <random>
#include <set>
#include <vector>

using namespace ft;

TEST(map_test, search_empty) {
    Tree<int> t;
    EXPECT_EQ(t.search(1), nullptr);
}

TEST(map_test, insert_first_into_empty) {
    Tree<int> t;
    EXPECT_TRUE(t.insert(4));
    ASSERT_NE(t.search(4), nullptr);
    EXPECT_EQ(t.search(4)->val, 4);
}

TEST(map_test, insert_and_search_many) {
    Tree<int> t;
    for (int v : {50, 30, 70, 20, 40, 60, 80})
        EXPECT_TRUE(t.insert(v));
    for (int v : {50, 30, 70, 20, 40, 60, 80}) {
        auto* n = t.search(v);
        ASSERT_NE(n, nullptr);
        EXPECT_EQ(n->val, v);
    }
    EXPECT_EQ(t.search(10), nullptr);
    EXPECT_EQ(t.search(55), nullptr);
    EXPECT_EQ(t.search(90), nullptr);
}

TEST(map_test, insert_duplicate) {
    Tree<int> t;
    EXPECT_TRUE(t.insert(5));
    EXPECT_FALSE(t.insert(5));
    EXPECT_NE(t.search(5), nullptr);
}

TEST(map_test, bst_shape) {
    Tree<int> t;
    t.insert(50);
    t.insert(30);
    t.insert(70);
    auto* root = t.search(50);
    ASSERT_NE(root, nullptr);
    ASSERT_NE(root->left, nullptr);
    ASSERT_NE(root->right, nullptr);
    EXPECT_EQ(root->left->val, 30);
    EXPECT_EQ(root->right->val, 70);
}

// ---------- erase helpers ----------

using Node = Tree<int>::Node;

// Walk up from any node to the root.
static Node* root_of(Tree<int>& t, int any) {
    Node* n = t.search(any);
    while (n && n->parent) n = n->parent;
    return n;
}

// In-order walk that also checks every child points back at its parent
// and that values are strictly increasing.
static void walk(Node* n, std::vector<int>& out) {
    if (!n) return;
    if (n->left) {
        EXPECT_EQ(n->left->parent, n) << "bad parent ptr on " << n->left->val;
        EXPECT_LT(n->left->val, n->val);
    }
    if (n->right) {
        EXPECT_EQ(n->right->parent, n) << "bad parent ptr on " << n->right->val;
        EXPECT_GT(n->right->val, n->val);
    }
    walk(n->left, out);
    out.push_back(n->val);
    walk(n->right, out);
}

// Assert the tree holds exactly `expected` (any order) with valid structure.
static void expect_tree(Tree<int>& t, std::vector<int> expected) {
    std::sort(expected.begin(), expected.end());
    if (expected.empty()) return;
    Node* root = root_of(t, expected.front());
    ASSERT_NE(root, nullptr);
    EXPECT_EQ(root->parent, nullptr);
    std::vector<int> got;
    walk(root, got);
    EXPECT_EQ(got, expected);
    for (int v : expected) {
        Node* n = t.search(v);
        ASSERT_NE(n, nullptr) << v << " missing";
        EXPECT_EQ(n->val, v);
    }
}

static void fill(Tree<int>& t, std::initializer_list<int> vals) {
    for (int v : vals) ASSERT_TRUE(t.insert(v));
}

/*
 Base tree used by many tests:
                50
            /        \
          30          70
         /  \        /  \
       20    40    60    80
      /        \     \     \
    10          45    65    90
                     /
                   62
*/
static void fill_base(Tree<int>& t) {
    fill(t, {50, 30, 70, 20, 40, 60, 80, 10, 45, 65, 90, 62});
}
static const std::vector<int> BASE = {50, 30, 70, 20, 40, 60, 80, 10, 45, 65, 90, 62};

static std::vector<int> without(std::vector<int> v, std::initializer_list<int> drop) {
    for (int d : drop) v.erase(std::remove(v.begin(), v.end(), d), v.end());
    return v;
}

// ---------- erase: missing values ----------

TEST(map_erase, missing_on_empty) {
    Tree<int> t;
    EXPECT_FALSE(t.erase(1));
    EXPECT_EQ(t.search(1), nullptr);
}

TEST(map_erase, missing_value_leaves_tree_untouched) {
    Tree<int> t;
    fill_base(t);
    for (int v : {0, 5, 35, 55, 63, 100})
        EXPECT_FALSE(t.erase(v));
    expect_tree(t, BASE);
}

TEST(map_erase, same_value_twice) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(40));
    EXPECT_FALSE(t.erase(40));
    expect_tree(t, without(BASE, {40}));
}

// ---------- erase: leaf nodes ----------

TEST(map_erase, only_node) {
    Tree<int> t;
    t.insert(5);
    EXPECT_TRUE(t.erase(5));
    EXPECT_EQ(t.search(5), nullptr);
    EXPECT_FALSE(t.erase(5));
}

TEST(map_erase, leaf_left_child) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(10));
    EXPECT_EQ(t.search(20)->left, nullptr);
    expect_tree(t, without(BASE, {10}));
}

TEST(map_erase, leaf_right_child) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(90));
    EXPECT_EQ(t.search(80)->right, nullptr);
    expect_tree(t, without(BASE, {90}));
}

// ---------- erase: one child ----------

TEST(map_erase, one_left_child_node_is_left_of_parent) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(20));            // 20 has only left child 10
    Node* p = t.search(30);
    ASSERT_NE(p->left, nullptr);
    EXPECT_EQ(p->left->val, 10);
    EXPECT_EQ(p->left->parent, p);
    expect_tree(t, without(BASE, {20}));
}

TEST(map_erase, one_right_child_node_is_right_of_parent) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(40));            // 40 has only right child 45
    Node* p = t.search(30);
    ASSERT_NE(p->right, nullptr);
    EXPECT_EQ(p->right->val, 45);
    EXPECT_EQ(p->right->parent, p);
    expect_tree(t, without(BASE, {40}));
}

TEST(map_erase, one_right_child_node_is_left_of_parent) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(60));            // 60 is left of 70, has only right subtree 65->62
    Node* p = t.search(70);
    ASSERT_NE(p->left, nullptr);
    EXPECT_EQ(p->left->val, 65);
    EXPECT_EQ(p->left->parent, p);
    EXPECT_EQ(p->left->left->val, 62);   // subtree carried along intact
    expect_tree(t, without(BASE, {60}));
}

TEST(map_erase, one_left_child_node_is_right_of_parent) {
    Tree<int> t;
    fill(t, {50, 70, 60, 55});           // 70 is right of 50, only left child 60
    EXPECT_TRUE(t.erase(70));
    Node* p = t.search(50);
    ASSERT_NE(p->right, nullptr);
    EXPECT_EQ(p->right->val, 60);
    EXPECT_EQ(p->right->parent, p);
    expect_tree(t, {50, 60, 55});
}

TEST(map_erase, root_with_only_left_child) {
    Tree<int> t;
    fill(t, {50, 30, 20, 40});
    EXPECT_TRUE(t.erase(50));
    Node* root = root_of(t, 30);
    EXPECT_EQ(root->val, 30);
    EXPECT_EQ(root->parent, nullptr);
    expect_tree(t, {30, 20, 40});
}

TEST(map_erase, root_with_only_right_child) {
    Tree<int> t;
    fill(t, {50, 70, 60, 80});
    EXPECT_TRUE(t.erase(50));
    Node* root = root_of(t, 70);
    EXPECT_EQ(root->val, 70);
    EXPECT_EQ(root->parent, nullptr);
    expect_tree(t, {70, 60, 80});
}

// ---------- erase: two children ----------

TEST(map_erase, two_children_successor_is_direct_right_child) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(30));            // successor 40 is 30's right child; 40 has right child 45
    expect_tree(t, without(BASE, {30}));
    Node* p = t.search(50)->left;
    EXPECT_EQ(p->val, 40);
    EXPECT_EQ(p->right->val, 45);
    EXPECT_EQ(p->left->val, 20);
}

TEST(map_erase, two_children_successor_deep_with_right_child) {
    Tree<int> t;
    fill(t, {50, 30, 80, 60, 90, 55, 57});
    // 50's successor is 55 (leftmost of right subtree), which has right child 57
    EXPECT_TRUE(t.erase(50));
    Node* root = root_of(t, 30);
    EXPECT_EQ(root->val, 55);
    Node* sixty = t.search(60);
    ASSERT_NE(sixty->left, nullptr);
    EXPECT_EQ(sixty->left->val, 57);
    EXPECT_EQ(sixty->left->parent, sixty);
    expect_tree(t, {30, 80, 60, 90, 55, 57});
}

TEST(map_erase, two_children_successor_deep_leaf) {
    Tree<int> t;
    fill(t, {50, 30, 80, 60, 90, 55});
    // 50's successor is 55, a leaf two levels down the right subtree
    EXPECT_TRUE(t.erase(50));
    EXPECT_EQ(root_of(t, 30)->val, 55);
    EXPECT_EQ(t.search(60)->left, nullptr);
    expect_tree(t, {30, 80, 60, 90, 55});
}

TEST(map_erase, root_two_children_in_base_tree) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(50));            // successor 60 has right subtree 65->62
    EXPECT_EQ(root_of(t, 10)->val, 60);
    EXPECT_EQ(t.search(70)->left->val, 65);
    expect_tree(t, without(BASE, {50}));
}

TEST(map_erase, two_children_non_root) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(70));            // successor 80 is direct right child
    expect_tree(t, without(BASE, {70}));
    EXPECT_EQ(t.search(50)->right->val, 80);
}

TEST(map_erase, root_repeatedly) {
    Tree<int> t;
    fill_base(t);
    std::vector<int> left = BASE;
    while (!left.empty()) {
        Node* root = root_of(t, left.front());
        ASSERT_NE(root, nullptr);
        int r = root->val;
        ASSERT_TRUE(t.erase(r)) << "erasing root " << r;
        left = without(left, {r});
        expect_tree(t, left);
    }
    EXPECT_EQ(t.search(50), nullptr);
}

// ---------- erase: degenerate shapes ----------

TEST(map_erase, right_chain) {
    Tree<int> t;
    fill(t, {1, 2, 3, 4, 5});
    EXPECT_TRUE(t.erase(3));
    expect_tree(t, {1, 2, 4, 5});
    EXPECT_TRUE(t.erase(1));
    expect_tree(t, {2, 4, 5});
    EXPECT_TRUE(t.erase(5));
    expect_tree(t, {2, 4});
}

TEST(map_erase, left_chain) {
    Tree<int> t;
    fill(t, {5, 4, 3, 2, 1});
    EXPECT_TRUE(t.erase(3));
    expect_tree(t, {5, 4, 2, 1});
    EXPECT_TRUE(t.erase(5));
    expect_tree(t, {4, 2, 1});
    EXPECT_TRUE(t.erase(1));
    expect_tree(t, {4, 2});
}

// ---------- erase: interaction with insert ----------

TEST(map_erase, then_reinsert) {
    Tree<int> t;
    t.insert(5);
    EXPECT_TRUE(t.erase(5));
    EXPECT_FALSE(t.erase(5));
    EXPECT_TRUE(t.insert(5));
    EXPECT_NE(t.search(5), nullptr);
}

TEST(map_erase, reinsert_after_erasing_internal_node) {
    Tree<int> t;
    fill_base(t);
    EXPECT_TRUE(t.erase(30));
    EXPECT_TRUE(t.insert(30));
    EXPECT_FALSE(t.insert(30));
    expect_tree(t, BASE);
}

TEST(map_erase, all_then_rebuild) {
    Tree<int> t;
    fill_base(t);
    for (int v : BASE) EXPECT_TRUE(t.erase(v));
    for (int v : BASE) EXPECT_EQ(t.search(v), nullptr);
    fill_base(t);
    expect_tree(t, BASE);
}

// ---------- erase: orderings ----------

static void erase_in_order(std::vector<int> order) {
    Tree<int> t;
    fill_base(t);
    std::vector<int> left = BASE;
    for (int v : order) {
        ASSERT_TRUE(t.erase(v)) << "erasing " << v;
        left = without(left, {v});
        EXPECT_EQ(t.search(v), nullptr);
        expect_tree(t, left);
    }
}

TEST(map_erase, all_in_insertion_order) { erase_in_order(BASE); }

TEST(map_erase, all_in_reverse_insertion_order) {
    std::vector<int> v = BASE;
    std::reverse(v.begin(), v.end());
    erase_in_order(v);
}

TEST(map_erase, all_ascending) {
    std::vector<int> v = BASE;
    std::sort(v.begin(), v.end());
    erase_in_order(v);
}

TEST(map_erase, all_descending) {
    std::vector<int> v = BASE;
    std::sort(v.rbegin(), v.rend());
    erase_in_order(v);
}

// ---------- erase: randomized against std::set ----------

TEST(map_erase, randomized_against_std_set) {
    std::mt19937 rng(12345);
    for (int round = 0; round < 20; ++round) {
        Tree<int> t;
        std::set<int> ref;
        std::uniform_int_distribution<int> dist(0, 200);
        for (int i = 0; i < 150; ++i) {
            int v = dist(rng);
            EXPECT_EQ(t.insert(v), ref.insert(v).second);
        }
        for (int i = 0; i < 300; ++i) {
            int v = dist(rng);
            bool expected = ref.erase(v) > 0;
            ASSERT_EQ(t.erase(v), expected) << "round " << round << " value " << v;
            expect_tree(t, std::vector<int>(ref.begin(), ref.end()));
            if (HasFatalFailure()) return;
        }
    }
}
