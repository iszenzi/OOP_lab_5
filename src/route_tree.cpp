#include "lab05/route_tree.hpp"

#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

#include "lab05/route.hpp"

namespace lab05 {

Selection::Selection(const Selection& other)
    : data_(other.capacity_ == 0 ? nullptr : std::make_unique<std::weak_ptr<const Route>[]>(other.capacity_)),
      size_(other.size_),
      capacity_(other.capacity_) {
    for (std::size_t i = 0; i < size_; ++i) {
        data_[i] = other.data_[i];
    }
}

Selection::Selection(Selection&& other) noexcept
    : data_(std::move(other.data_)),
      size_(std::exchange(other.size_, std::size_t{0})),
      capacity_(std::exchange(other.capacity_, std::size_t{0})) {}

Selection::~Selection() = default;

Selection& Selection::operator=(const Selection& other) {
    if (this != &other) {
        *this = Selection(other);
    }
    return *this;
}

Selection& Selection::operator=(Selection&& other) noexcept {
    if (this != &other) {
        data_ = std::move(other.data_);
        size_ = std::exchange(other.size_, std::size_t{0});
        capacity_ = std::exchange(other.capacity_, std::size_t{0});
    }
    return *this;
}

void Selection::Add(std::weak_ptr<const Route> route) {
    if (size_ == capacity_) {
        if (capacity_ > std::numeric_limits<std::size_t>::max() / 2) {
            throw std::length_error("Selection is too large");
        }
        const std::size_t capacity = capacity_ == 0 ? 1 : capacity_ * 2;
        auto data = std::make_unique<std::weak_ptr<const Route>[]>(capacity);
        for (std::size_t i = 0; i < size_; ++i) {
            data[i] = std::move(data_[i]);
        }
        data_ = std::move(data);
        capacity_ = capacity;
    }
    data_[size_] = std::move(route);
    ++size_;
}

std::weak_ptr<const Route> Selection::at(std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Selection index out of range");
    }
    return data_[index];
}

std::size_t Selection::size() const noexcept {
    return size_;
}

std::size_t Selection::capacity() const noexcept {
    return capacity_;
}

bool Selection::empty() const noexcept {
    return size_ == 0;
}

std::ostream& operator<<(std::ostream& out, const Selection& selection) {
    out << selection.size();
    for (std::size_t i = 0; i < selection.size(); ++i) {
        out << '\n';
        if (const auto route = selection.at(i).lock()) {
            out << *route;
        } else {
            out << "<запись удалена>";
        }
    }
    return out;
}

struct RouteTree::Node {
    explicit Node(const Route& route) : route_(std::make_shared<const Route>(route)) {}

    std::shared_ptr<const Route> route_;
    std::unique_ptr<Node> left_;
    std::unique_ptr<Node> right_;
};

RouteTree::RouteTree() = default;

RouteTree::RouteTree(RouteTree&& other) noexcept
    : root_(std::move(other.root_)), size_(std::exchange(other.size_, std::size_t{0})) {}

RouteTree::~RouteTree() = default;

RouteTree& RouteTree::operator=(RouteTree&& other) noexcept {
    if (this != &other) {
        root_ = std::move(other.root_);
        size_ = std::exchange(other.size_, std::size_t{0});
    }
    return *this;
}

bool RouteTree::Insert(const Route& route) {
    auto& slot = FindSlot(route);
    if (slot) {
        return false;
    }
    slot = std::make_unique<Node>(route);
    ++size_;
    return true;
}

std::weak_ptr<const Route> RouteTree::Find(const Route& key) const noexcept {
    const Node* node = root_.get();
    while (node) {
        if (key == *node->route_) {
            return node->route_;
        }
        node = key < *node->route_ ? node->left_.get() : node->right_.get();
    }
    return {};
}

bool RouteTree::Remove(const Route& key) noexcept {
    auto& slot = FindSlot(key);
    if (!slot) {
        return false;
    }

    if (!slot->left_ || !slot->right_) {
        auto removed = std::move(slot);
        slot = std::move(removed->left_ ? removed->left_ : removed->right_);
    } else {
        auto* successor_slot = &slot->right_;
        while ((*successor_slot)->left_) {
            successor_slot = &(*successor_slot)->left_;
        }
        auto successor = std::move(*successor_slot);
        slot->route_ = std::move(successor->route_);
        *successor_slot = std::move(successor->right_);
    }
    --size_;
    return true;
}

std::size_t RouteTree::size() const noexcept {
    return size_;
}

std::size_t RouteTree::height() const noexcept {
    return Height(root_.get());
}

Selection RouteTree::Select(const Criterion& criterion, bool reverse) const {
    Selection selection;
    Collect(root_.get(), criterion, reverse, selection);
    return selection;
}

std::unique_ptr<RouteTree::Node>& RouteTree::FindSlot(const Route& key) noexcept {
    auto* slot = &root_;
    while (*slot) {
        auto& node = **slot;
        if (key == *node.route_) {
            break;
        }
        slot = key < *node.route_ ? &node.left_ : &node.right_;
    }
    return *slot;
}

std::size_t RouteTree::Height(const Node* node) noexcept {
    if (!node) {
        return 0;
    }
    const std::size_t left_height = Height(node->left_.get());
    const std::size_t right_height = Height(node->right_.get());
    return 1 + (left_height > right_height ? left_height : right_height);
}

void RouteTree::Collect(const Node* node, const Criterion& criterion, bool reverse, Selection& selection) {
    if (!node) {
        return;
    }
    const Node* first = reverse ? node->right_.get() : node->left_.get();
    const Node* second = reverse ? node->left_.get() : node->right_.get();
    Collect(first, criterion, reverse, selection);
    if (criterion.Matches(*node->route_)) {
        selection.Add(node->route_);
    }
    Collect(second, criterion, reverse, selection);
}

}  // namespace lab05
