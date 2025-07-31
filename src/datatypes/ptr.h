#pragma once
#include <memory>

#define make_ptr std::make_unique
template<typename T> using ptr = std::unique_ptr<T>;
