#include "../cpp/thread_pool/thread_pool.h"
#include <iostream>
int main() {
    ThreadPool pool(4);
    auto result = pool.enqueue([](int answer) { return answer; }, 42);
    std::cout << "Result: " << result.get() << std::endl;
    return 0;
}
