#pragma once

// Qt 5.15 headers call stdext::make_checked_array_iterator, which newer MSVC
// standard libraries no longer provide. Identity iterators match the fallback
// Qt already uses on non-MSVC compilers.

#ifdef __cplusplus
#include <cstddef>

namespace stdext {

template <class T>
T* make_unchecked_array_iterator(T* iterator)
{
  return iterator;
}

template <class T>
T* make_checked_array_iterator(T* iterator, std::size_t)
{
  return iterator;
}

}  // namespace stdext
#endif
