#include "lab05/route.hpp"

#include <cmath>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace lab05 {

std::size_t Route::live_count_{};

Route::Route(double length, std::string name, double time) : name_(std::move(name)), length_(length), time_(time) {
    if (!std::isfinite(length_) || length_ < 0 || !std::isfinite(time_) || time_ < 0) {
        throw std::invalid_argument("Route length and time must be finite and nonnegative");
    }
    ++live_count_;
}

Route::Route(const Route& other) : name_(other.name_), length_(other.length_), time_(other.time_) {
    ++live_count_;
}

Route::~Route() {
    --live_count_;
}

double Route::length() const noexcept {
    return length_;
}

std::size_t Route::live_count() noexcept {
    return live_count_;
}

bool Route::operator<(const Route& other) const noexcept {
    return length_ < other.length_;
}

bool Route::operator==(const Route& other) const noexcept {
    return length_ == other.length_;
}

std::ostream& operator<<(std::ostream& out, const Route& route) {
    const auto flags = out.flags();
    const auto precision = out.precision();
    out << route.name_ << ' ' << std::defaultfloat << std::setprecision(6) << route.length_ << ' ' << route.time_;
    out.flags(flags);
    out.precision(precision);
    return out;
}

ShortRouteCriterion::ShortRouteCriterion(double max_length) noexcept : max_length_(max_length) {}

bool ShortRouteCriterion::Matches(const Route& route) const {
    return route.length() < max_length_;
}

bool AllRoutesCriterion::Matches(const Route&) const {
    return true;
}

}
