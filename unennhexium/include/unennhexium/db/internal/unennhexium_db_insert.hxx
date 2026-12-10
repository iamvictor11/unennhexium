
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_INSERT_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_INSERT_HXX
#include "./unennhexium_db_table.hxx"
#include <initializer_list>
#include <span>

namespace unennhexium_internal_db
{
template <typename TableSchema, typename... Members>
requires (
    is_schema_v<TableSchema> &&
    (std::is_member_object_pointer_v<Members> && ...) &&
    (std::is_same_v<typename member_pointer_traits<Members>::row_type, typename TableSchema::row_type> && ...)
)
class insert_impl final
{
public:
    using schema_type = TableSchema;
    using row_type = typename TableSchema::row_type;
    using table_type = table<TableSchema>;
    static constexpr size_t column_count = sizeof...(Members);
    using member_tuple = std::tuple<Members...>;
private:
    table_type& m_table;
    member_tuple m_members;
public:
    explicit insert_impl(table_type& table, Members... members) noexcept : m_table{ table }, m_members{ members... } {}
public:
    template <typename Member>
    using member_type = std::remove_cvref_t<decltype(std::declval<row_type&>().*std::declval<Member>())>;
    using value_tuple = std::tuple<member_type<Members>...>;
    insert_impl& values(const value_tuple& item)
    {
        row_type row{};
        [&]<std::size_t... I>(std::index_sequence<I...>)
        {
            ((row.*std::get<I>(m_members) = std::get<I>(item)), ...);
        }(std::make_index_sequence<column_count>{});
        m_table.m_rows.emplace_back(std::move(row));
        return *this;
    }
    insert_impl& values(value_tuple&& item)
    {
        row_type row{};
        [&]<std::size_t... I>(std::index_sequence<I...>)
        {
            ((row.*std::get<I>(m_members) = std::get<I>(std::forward<value_tuple>(item))), ...);
        }(std::make_index_sequence<column_count>{});
        m_table.m_rows.emplace_back(std::move(row));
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
    template <typename TableSchema, typename... Members>
    requires (
        is_schema_v<TableSchema> &&
        (std::is_member_object_pointer_v<Members> && ...) &&
        (std::is_same_v<typename member_pointer_traits<Members>::row_type, typename TableSchema::row_type> && ...)
    )
    static auto into(table<TableSchema>& table, Members... members)
    {
        return insert_impl<TableSchema, Members...>{ table, members... };
    }
private:
    template <typename TableSchema, size_t... Indices>
    static auto into_star_(table<TableSchema>& table, std::index_sequence<Indices...>)
    {
        return into(
            table,
            std::tuple_element_t<Indices, typename TableSchema::row_tuple>::member...
        );
    }
public:
    template <typename TableSchema>
    requires (is_schema_v<TableSchema>)
    static auto into(table<TableSchema>& table, star)
    {
        return into_star_(
            table,
            std::make_index_sequence<TableSchema::column_count>{}
        );
    }
};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::insert;
}

#endif
