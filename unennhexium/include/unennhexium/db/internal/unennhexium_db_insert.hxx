// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_INSERT_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_INSERT_HXX
#include "./unennhexium_db_table.hxx"
#include <initializer_list>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>

namespace unennhexium_internal_db
{
template <typename Table, typename... Members>
class insert_impl final
{
    static_assert(
        is_table_v<Table>,
        "unennhexium::db::insert requires a db::table"
    );
    static_assert(
        (is_column_of<Members, typename Table::row_type>::value && ...),
        "unennhexium::db::insert requires db::column members of the table row"
    );
public:
    using table_type = Table;
    using row_type = typename table_type::row_type;
    static constexpr size_t column_count = sizeof...(Members);
    using member_tuple = std::tuple<Members ...>;
    template <typename Member>
    using member_type = std::remove_cvref_t<decltype(std::declval<row_type&>().*std::declval<Member>())>;
    using value_tuple = std::tuple<member_type<Members> ...>;
private:
    table_type& m_table;
    member_tuple m_members;
public:
    explicit insert_impl(table_type& table, Members... members) noexcept :
        m_table{ table }, m_members{ members ... } {}
public:
    insert_impl& values(const value_tuple& item)
    {
        row_type row{};
        [&]<std::size_t... I>(std::index_sequence<I ...>)
        {
            ((row.*std::get<I>(m_members) = std::get<I>(item)), ...);
        }(std::make_index_sequence<column_count>{});
        m_table.append(std::move(row));
        return *this;
    }
    insert_impl& values(value_tuple&& item)
    {
        row_type row{};
        [&]<std::size_t... I>(std::index_sequence<I ...>)
        {
            ((row.*std::get<I>(m_members) = std::get<I>(std::forward<value_tuple>(item))), ...);
        }(std::make_index_sequence<column_count>{});
        m_table.append(std::move(row));
        return *this;
    }
    insert_impl& values(std::initializer_list<value_tuple> items)
    {
        for (const auto& item : items)
            values(item);
        return *this;
    }
    insert_impl& values(std::span<const value_tuple> items)
    {
        for (const auto& item : items)
            values(item);
        return *this;
    }
};
class insert final
{
    insert() = delete;
public:
    template <typename Table, typename... Members>
    requires (
        is_table_v<Table> &&
        (is_column_of<Members, typename Table::row_type>::value && ...)
    )
    static auto into(Table& table, Members... members)
    {
        return insert_impl<Table, Members ...>{ table, members ... };
    }
private:
    template <typename Table, size_t... Indices>
    static auto s_into_star(Table& table, std::index_sequence<Indices ...>)
    {
        return into(
            table,
            std::tuple_element_t<Indices, typename Table::row_tuple>::member ...
        );
    }
public:
    // star = every column (the primary key is supplied by the user, as in SQL).
    template <typename Table>
    requires (is_table_v<Table>)
    static auto into(Table& table, star)
    {
        return s_into_star(table, std::make_index_sequence<Table::column_count>{});
    }
};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::insert;
}

#endif
