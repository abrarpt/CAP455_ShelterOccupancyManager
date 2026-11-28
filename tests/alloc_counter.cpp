// Counts every new and delete in the program and prints the balance when it ends.
// Used by tests/run_tests.sh (test T18b):  g++ -std=c++11 src/main.cpp tests/alloc_counter.cpp
#include <cstdio>
#include <cstdlib>
#include <new>

static long newCount = 0;
static long deleteCount = 0;

void* operator new(std::size_t size) {
    newCount++;
    void* p = std::malloc(size);
    if (p == nullptr) throw std::bad_alloc();
    return p;
}
void operator delete(void* p) noexcept {
    if (p != nullptr) { deleteCount++; std::free(p); }
}
void operator delete(void* p, std::size_t) noexcept {
    if (p != nullptr) { deleteCount++; std::free(p); }
}

struct Report {
    ~Report() {
        std::fprintf(stderr, "new=%ld delete=%ld outstanding=%ld\n",
                     newCount, deleteCount, newCount - deleteCount);
    }
} report;
