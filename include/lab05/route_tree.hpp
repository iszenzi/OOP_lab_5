#pragma once

#include <cstddef>
#include <iosfwd>
#include <memory>

namespace lab05 {

class Criterion;
class Route;

class Selection {
public:
    Selection() = default;
    Selection(const Selection& other);
    Selection(Selection&& other) noexcept;
    ~Selection();

    Selection& operator=(const Selection& other);
    Selection& operator=(Selection&& other) noexcept;

    void Add(std::weak_ptr<const Route> route);
    std::weak_ptr<const Route> at(std::size_t index) const;
    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;

private:
    std::unique_ptr<std::weak_ptr<const Route>[]> data_;
    std::size_t size_{};
    std::size_t capacity_{};
};

std::ostream& operator<<(std::ostream& out, const Selection& selection);

class RouteTree {
public:
    RouteTree();
    RouteTree(const RouteTree&) = delete;
    RouteTree(RouteTree&& other) noexcept;
    ~RouteTree();

    RouteTree& operator=(const RouteTree&) = delete;
    RouteTree& operator=(RouteTree&& other) noexcept;

    bool Insert(const Route& route);
    std::weak_ptr<const Route> Find(const Route& key) const noexcept;
    bool Remove(const Route& key) noexcept;
    std::size_t size() const noexcept;
    std::size_t height() const noexcept;

    Selection Select(const Criterion& criterion, bool reverse = false) const;

private:
    struct Node;

    std::unique_ptr<Node>& FindSlot(const Route& key) noexcept;
    static std::size_t Height(const Node* node) noexcept;
    static void Collect(const Node* node, const Criterion& criterion, bool reverse, Selection& selection);

    std::unique_ptr<Node> root_;
    std::size_t size_{};
};

}  // namespace lab05
