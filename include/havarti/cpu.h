#pragma once

#include <cstdio>
#include <optional>
#if defined(__linux__)
#include <pthread.h>
#include <sched.h>
#endif
#if defined(__x86_64__)
#include <immintrin.h>
#endif

namespace havarti {

inline bool pin_current_thread(int cpu) {
#if defined(__linux__)
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    return pthread_setaffinity_np(pthread_self(), sizeof(set), &set) == 0;
#else
    (void)cpu;
    return false;
#endif
}

// Pin if a core was given, and say so loudly if it fails.
inline void pin_if_set(std::optional<int> cpu, const char* who) {
    if (cpu && !pin_current_thread(*cpu)) {
        std::fprintf(stderr, "warning: could not pin %s to CPU %d\n", who, *cpu);
    }
}

// Call inside a spin loop when there's nothing to do. Frees resources for an SMT sibling.
inline void cpu_relax() {
#if defined(__x86_64__)
    _mm_pause();
#elif defined(__aarch64__)
    asm volatile("yield");
#endif
}

}  // namespace havarti
