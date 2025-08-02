#pragma once
#include <memory>

/** make pointer */
#define make_ptr std::make_unique

/** pointer type used interanally */
template <typename T> using ptr = std::unique_ptr<T>;
