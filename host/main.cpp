#include <cstdio>

#include "kyou/hello.hpp"

int main() {
    std::puts(kyou::hello_message("host", KYOU_VERSION).c_str());
    return 0;
}
