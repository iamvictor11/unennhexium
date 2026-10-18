// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once

#ifndef KAWAII_VECTOR_TYPE
#include <vector>
#define KAWAII_VECTOR_TYPE std::vector
#endif
#ifndef KAWAII_UNORDERED_MAP_TYPE
#include <unordered_map>
#define KAWAII_UNORDERED_MAP_TYPE std::unordered_map
#endif
#ifndef KAWAII_UNORDERED_SET_TYPE
#include <unordered_set>
#define KAWAII_UNORDERED_SET_TYPE std::unordered_set
#endif
#ifndef KAWAII_STRING_TYPE
#include <string>
#define KAWAII_STRING_TYPE std::string
#endif

namespace kawaii_internal::utl
{
    template<typename T>
    using vector_t = KAWAII_VECTOR_TYPE<T>;
    template<typename K, typename T>
    using unordered_map_t = KAWAII_UNORDERED_MAP_TYPE<K, T>;
    template<typename K>
    using unordered_set_t = KAWAII_UNORDERED_SET_TYPE<K>;
    using string_t = KAWAII_STRING_TYPE;
}
namespace kawaii::utl
{
    template<typename T>
    using vector = KAWAII_VECTOR_TYPE<T>;
    template<typename K, typename T>
    using unordered_map = KAWAII_UNORDERED_MAP_TYPE<K, T>;
    template<typename K>
    using unordered_set = KAWAII_UNORDERED_SET_TYPE<K>;
    using string = KAWAII_STRING_TYPE;
}
