#include "kyou/page.hpp"

namespace kyou {

bool PageRing::go(std::size_t page) {
    touch();
    page %= count_;
    if (page == current_) return false;
    current_ = page;
    return true;
}

bool PageRing::tick() {
    if (current_ == 0 || ++idle_ < idle_ticks_) return false;
    return go(0);
}

}  // namespace kyou
