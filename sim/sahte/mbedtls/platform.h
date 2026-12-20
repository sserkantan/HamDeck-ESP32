#pragma once
#include <stddef.h>
#define MBEDTLS_PLATFORM_MEMORY 1
namespace sim { extern void* (*tlsCalloc)(size_t, size_t); }
inline int mbedtls_platform_set_calloc_free(void* (*c)(size_t, size_t), void (*)(void*)) { sim::tlsCalloc = c; return 0; }
