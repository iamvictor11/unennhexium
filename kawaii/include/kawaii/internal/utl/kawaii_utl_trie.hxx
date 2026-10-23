#pragma once
#include <vector>
#include <cstdint>
#include <string_view>

namespace kawaii_internal::utl
{
// MARK: trie_t<T>
template <typename T>
class trie_t final
{
private:
public:
    T& operator[](std::string_view key) { return get(key); }
    const T& operator[](std::string_view key) const { return get(key); }
public:
    bool search(std::string_view key) const;
    bool contains(std::string_view key) const { return search(key); };
    bool with(std::string_view prefix) const;
    bool empty() const;
public:
    T& get(std::string_view key);
    const T& get(std::string_view key) const;
    void set(std::string_view key, const T& value);
public:
    template <typename... Args>
    void emplace(std::string_view key, Args&&... args);
    void insert(std::string_view key, const T& value);
    void erase(std::string_view key);
    void clear();
};
// MARK: trie_t<void>
template <>
class trie_t<void> final
{
private:
public:
    bool operator[](std::string_view key) const { return search(key); }
public:
    bool search(std::string_view key) const;
    bool contains(std::string_view key) const { return search(key); };
    bool with(std::string_view prefix) const;
    bool empty() const;
public:
    void insert(std::string_view key);
    void erase(std::string_view key);
    void clear();
};
}
namespace kawaii::utl
{
template <typename T> using trie = ::kawaii_internal::utl::trie_t<T>;
}
