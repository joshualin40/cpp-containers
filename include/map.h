#include <cstddef>
#include <initializer_list>
#include <utility> 
#include <iostream>

namespace ft {
    template <typename T>
    class Tree {
        public:
            struct Node {
                T val;
                Node* parent{}; 
                Node* left{};
                Node* right{};

                Node(T val_): val(val_) {}
            };
            // Constructors, destructors
            Tree() {
                m_root = nullptr;
                m_size = 0; 
            };

            ~Tree() {
                destroy(m_root);
            };

            Tree(const Tree& other) {
                m_root = other.m_root; 
            }
            Tree& operator=(const Tree& other) {
                std::swap(m_root, other.m_root);
                return (*this); 
            }
            Tree(Tree&& other) noexcept; 
            Tree& operator=(Tree&& other) noexcept;
            Tree(std::initializer_list<T> init);

            // Modifiers
            bool insert(T value) {
                Node* toInsert = new Node(value);
                Node* curr = m_root;

                if (curr == nullptr) {
                    m_root = toInsert;
                    return true;
                }
                while (curr) {
                    if (value < curr->val) {
                        if (!curr->left) {
                            toInsert->parent = curr; 
                            curr->left = toInsert; 
                            return true;
                        }
                        curr = curr->left;
                    }
                    else if (value > curr->val) {
                        if (!curr->right) {
                            toInsert->parent = curr; 
                            curr->right = toInsert; 
                            return true;
                        }
                        curr = curr->right;
                    }
                    else // duplicate
                    {
                        delete toInsert;
                        return false;
                    }
                }
                delete toInsert;
                return false;
            }
            /*
            Leaf Node: Remove the node and set its parent's pointer to null.
            1 child: Bypass the target node by connecting its parent directly to its only child.
            2 children: Copy the in-order successor (smallest node in the right subtree) into the target 
            node, then delete that successor from the right subtree.
            */
            bool erase(const T& value) {
                Node* toDelete = search(value); 
                if (toDelete == nullptr) 
                    return false; 
                Node* parent = toDelete->parent; 
                
                if (!toDelete->left && !toDelete->right) { // leaf node
                    if (parent == nullptr) {// root node 
                        delete toDelete; 
                        m_root = nullptr;
                    }
                    else if (parent->left == toDelete) {
                        delete toDelete; 
                        parent->left = nullptr; 
                    }
                    else {
                        delete toDelete; 
                        parent->right = nullptr; 
                    }
                }
                else if (!toDelete->left && toDelete->right) { // right child
                    if (parent == nullptr) {// root node
                        Node* newRoot = toDelete->right;
                        delete toDelete;
                        m_root = newRoot; 
                        newRoot->parent = nullptr; 
                    }
                    else if (parent->left == toDelete) {
                        parent->left = toDelete->right; 
                        toDelete->right->parent = parent; 
                        delete toDelete; 
                    }
                    else {
                        parent->right = toDelete->right; 
                        toDelete->right->parent = parent; 
                        delete toDelete; 
                    }
                }
                else if (toDelete->left && !toDelete->right) { // left child
                    if (parent == nullptr) {// root node
                        Node* newRoot = toDelete->left;
                        delete toDelete;
                        m_root = newRoot; 
                        newRoot->parent = nullptr; 
                    }
                    else if (parent->left == toDelete) {
                        parent->left = toDelete->left; 
                        toDelete->left->parent = parent; 
                        delete toDelete; 
                    }
                    else {
                        parent->right = toDelete->left; 
                        toDelete->left->parent = parent; 
                        delete toDelete; 
                    }
                }
                else { // both children
                    Node* parent = toDelete;
                    Node* successor = toDelete->right;
                    while (successor->left) {
                        parent = successor;
                        successor = successor->left;
                    }

                    toDelete->val = std::move_if_noexcept(successor->val);

                    Node* child = successor->right;              // may be nullptr
                    if (parent == toDelete) parent->right = child;   // successor was toDelete's direct right child
                    else                    parent->left  = child;
                    if (child) child->parent = parent;

                    delete successor;
                }
                return true; 
            }
            void clear() {
                destroy(m_root);
                m_root = nullptr; 
                m_size = 0; 
            }

            // lookup
            Node* search(T value) {
                Node* curr = m_root;

                if (!curr)
                    return nullptr;

                while (curr) {
                    if (value < curr->val)
                        curr = curr->left;
                    else if (value > curr->val)
                        curr = curr->right;
                    else
                        return curr;
                }
                return nullptr;
            }

            bool contains(const T& value) const;

            // capacity
            std::size_t size() const {
                return m_size; 
            }
            bool empty() const {
                return m_size == 0; 
            }

            // queries
            const T& min() const;
            const T& max() const; 
            std::size_t height() const;

            // traversal
            template <typename F>
            void in_order(F&& visit) const;

        private:
            // helpers
            void destroy(Node* node) {
                if (node == nullptr)
                    return;
                Node* left = node->left;
                Node* right = node->right;
                delete node;
                destroy(left);
                destroy(right);
            }

            static Node* clone(const Node* node);
            static Node* min_node(Node* node);
            void transplant(Node* u, Node* v);

            // data
            Node* m_root{};
            size_t m_size{}; 
    };
}
