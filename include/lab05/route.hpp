#pragma once

#include <cstddef>
#include <iosfwd>
#include <string>

namespace lab05 {

class Route {
public:
    explicit Route(double length, std::string name = {}, double time = 0);
    Route(const Route& other);
    ~Route();

    double length() const noexcept;
    static std::size_t live_count() noexcept;

    bool operator<(const Route& other) const noexcept;
    bool operator==(const Route& other) const noexcept;

    friend std::ostream& operator<<(std::ostream& out, const Route& route);

private:
    const std::string name_;
    const double length_;
    const double time_;
    static std::size_t live_count_;
};

class Criterion {
public:
    virtual ~Criterion() = default;
    virtual bool Matches(const Route& route) const = 0;
};

class ShortRouteCriterion final : public Criterion {
public:
    explicit ShortRouteCriterion(double max_length) noexcept;
    bool Matches(const Route& route) const override;

private:
    double max_length_;
};

class AllRoutesCriterion final : public Criterion {
public:
    bool Matches(const Route& route) const override;
};

}
