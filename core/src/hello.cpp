#include "kyou/hello.hpp"

namespace kyou {

std::string hello_message(std::string_view target, std::string_view version) {
    std::string msg = "kyou-board hello target=";
    msg += target;
    msg += " version=";
    msg += version;
    return msg;
}

}  // namespace kyou
