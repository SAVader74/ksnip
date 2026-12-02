// Local build helper: Qt 5.15.2 headers use stdext::make_checked_array_iterator,
// which the newest Microsoft compiler no longer provides.
#pragma once
#include <cstddef>
namespace stdext {
template <class T> inline T *make_checked_array_iterator(T *ptr, std::size_t) { return ptr; }
}
