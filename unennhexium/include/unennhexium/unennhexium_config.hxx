// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_CONFIG_HXX
#define UNENNHEXIUM_CONFIG_HXX
#include <cstdlib>

#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)
#define UNENNHEXIUM_HAS_EXCEPTIONS 1
#else
#define UNENNHEXIUM_HAS_EXCEPTIONS 0
#endif
#if defined(__cpp_rtti) || defined(__GXX_RTTI) || defined(_CPPRTTI)
#define UNENNHEXIUM_HAS_RTTI 1
#else
#define UNENNHEXIUM_HAS_RTTI 0
#endif

#if UNENNHEXIUM_HAS_EXCEPTIONS
#define UNENNHEXIUM_THROW(exception) throw exception
#define UNENNHEXIUM_TRY try
#define UNENNHEXIUM_CATCH_ALL catch (...)
#define UNENNHEXIUM_RETHROW throw
#else
#define UNENNHEXIUM_THROW(exception) ::std::abort()
#define UNENNHEXIUM_TRY
#define UNENNHEXIUM_CATCH_ALL if (false)
#define UNENNHEXIUM_RETHROW ::std::abort()
#endif

namespace unennhexium_internal
{
template <typename T>
inline const char type_token { 0 };
}

#endif
