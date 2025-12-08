#ifndef TREE_H
#define TREE_H

#include "ArraySequence.h"
#include <stack>
#include <vector>

/**
 * Класс обобщенного дерева, где каждый узел хранит значение и последовательность дочерних узлов.
 * Список детей хранится в ArraySequence<Tree<T>*> согласно требованию методички.
 */
template <typename T>
class Tree {
public:
    /**
     * Итератор прямого обхода (pre-order). Хранит стек узлов, которые предстоит посетить.
     */
    class PreOrderIterator {
    public:
        PreOrderIterator() = default;
        explicit PreOrderIterator(Tree<T>* root) {
            if (root) {
                nodes.push(root);
            }
        }

        T& operator*() {
            return nodes.top()->value;
        }

        PreOrderIterator& operator++() {
            if (nodes.empty()) {
                return *this;
            }
            Tree<T>* current = nodes.top();
            nodes.pop();
            // Добавляем детей в стек в обратном порядке, чтобы при pop соблюдался левосторонний обход.
            for (int i = current->children.GetLength() - 1; i >= 0; --i) {
                nodes.push(current->children.Get(i));
            }
            return *this;
        }

        bool operator!=(const PreOrderIterator& other) const {
            // Для end-итератора стек пуст. Сравнение с другим итератором сводится к пустоте стека.
            bool emptyThis = nodes.empty();
            bool emptyOther = other.nodes.empty();
            return emptyThis != emptyOther || (!emptyThis && !emptyOther && nodes.top() != other.nodes.top());
        }

    private:
        std::stack<Tree<T>*> nodes;
    };

private:
    T value;
    ArraySequence<Tree<T>*> children;

public:
    explicit Tree(const T& val) : value(val), children() {}

    ~Tree() {
        // Рекурсивно уничтожаем дочерние узлы.
        for (int i = 0; i < children.GetLength(); ++i) {
            delete children.Get(i);
        }
    }

    /**
     * Возвращает ссылку на значение в узле.
     */
    T& GetValue() {
        return value;
    }

    const T& GetValue() const {
        return value;
    }

    /**
     * Добавляет дочерний узел с копированием значения.
     * Возвращает указатель на созданный узел.
     */
    Tree<T>* AddChild(const T& val) {
        Tree<T>* node = new Tree<T>(val);
        children.Append(node);
        return node;
    }

    /**
     * Добавляет уже созданный узел в список детей.
     */
    Tree<T>* AddChild(Tree<T>* node) {
        children.Append(node);
        return node;
    }

    /**
     * Возвращает количество дочерних узлов.
     */
    int ChildrenCount() {
        return children.GetLength();
    }

    /**
     * Возвращает указатель на последовательность детей (не передает владение).
     */
    ArraySequence<Tree<T>*>* GetChildren() {
        return &children;
    }

    PreOrderIterator begin() {
        return PreOrderIterator(this);
    }

    PreOrderIterator end() {
        return PreOrderIterator();
    }
};

#endif
