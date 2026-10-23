#pragma once
#include <vector>
#include <cstdint>
#include <string_view>

namespace kawaii_internal::utl
{
class trie_t final
{
private:
    std::vector<int> m_base;
    std::vector<int> m_check;
    std::vector<char> m_tail;
public:
    bool search(std::string_view key);
};
}
namespace kawaii::utl
{
using trie = ::kawaii_internal::utl::trie_t;
}
