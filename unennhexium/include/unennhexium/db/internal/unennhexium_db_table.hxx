// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_TABLE_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_TABLE_HXX
#include "./unennhexium_db_index.hxx"
#include "./unennhexium_db_schema.hxx"
#include "../../unennhexium_hive.hxx"
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace unennhexium_internal_db
{
// MARK: forward declarations (table only exposes internals to insert / select / remove / update)
template <typename Table, typename... Members>
class insert_impl;
template <typename Context, typename Kinds, typename Projection, typename Where, typename Ons, bool PendingOn>
class select_impl;
template <typename Table>
class remove_impl;
template <typename Table, typename ValuesTuple, auto... Members>
class update_set;
struct truncate_fn;
// MARK: table
// Rows live in a hive (stable addresses); as in SQL the primary key is written by the user and
// uniqueness is up to the user (otherwise UB); the primary key index is created automatically,
// and any number of indexes may be declared:
//   udb::table<UserSchema, udb::index<&User::name, &User::age>>
template <typename Schema, typename... Indexes>
requires (
    is_schema_v<Schema> &&
    (is_index_v<Indexes> && ...) &&
    (std::is_same_v<typename Indexes::row_type, typename Schema::row_type> && ...)
)
class table final
{
public:
    using schema_type = Schema;
    using row_type = typename schema_type::row_type;
    using row_tuple = typename schema_type::row_tuple;
    static constexpr size_t column_count = schema_type::column_count;
    static constexpr size_t primary_column_index = schema_type::primary_index;
    using primary_column_type = std::tuple_element_t<primary_column_index, row_tuple>;
    using primary_key_type = column_value_type_t<primary_column_type>;
    inline static constexpr auto primary_member { primary_column_type::member };
    using primary_index_type = index<primary_member>;
    static constexpr size_t index_count = 1 + sizeof...(Indexes);
    template <size_t IndexIndex>
    using index_decl_at = std::tuple_element_t<IndexIndex, std::tuple<primary_index_type, Indexes ...>>;
    using index_tuple = std::tuple<index_tree<Schema, primary_index_type>, index_tree<Schema, Indexes> ...>;
private:
    unennhexium::hive<row_type> m_rows {};
    index_tuple m_indexes {};
public:
    table() = default;
    table(const table& other) :
        m_rows{ other.m_rows }
    {
        rebuild_indexes_();
    }
    table(table&& other) :
        m_rows{ std::move(other.m_rows) }
    {
        rebuild_indexes_();
        other.clear_indexes_();
    }
    table& operator=(const table& other)
    {
        if (this == std::addressof(other))
            return *this;
        m_rows = other.m_rows;
        rebuild_indexes_();
        return *this;
    }
    table& operator=(table&& other)
    {
        if (this == std::addressof(other))
            return *this;
        m_rows = std::move(other.m_rows);
        rebuild_indexes_();
        other.clear_indexes_();
        return *this;
    }
    ~table() = default;
public:
    [[nodiscard]]
    size_t size() const noexcept
    {
        return m_rows.size();
    }
    [[nodiscard]]
    bool empty() const noexcept
    {
        return m_rows.empty();
    }
    [[nodiscard]]
    const unennhexium::hive<row_type>& rows() const noexcept
    {
        return m_rows;
    }
    // Primary key lookup (duplicate keys are UB; this returns just one of them).
    [[nodiscard]]
    row_type* find(const primary_key_type& key) const
    {
        row_type* result = nullptr;
        for_each_primary(
            key,
            [&result](row_type* row)
            {
                if (result == nullptr)
                    result = row;
            }
        );
        return result;
    }
private:
    template <typename TableType, typename... MemberTypes>
    friend class insert_impl;
    template <typename Context, typename Kinds, typename Projection, typename Where, typename Ons, bool PendingOn>
    friend class select_impl;
    template <typename TableType>
    friend class remove_impl;
    template <typename TableType, typename ValuesTuple, auto... MemberTypes>
    friend class update_set;
    friend struct truncate_fn;
    // Mutable rows are only handed out to the query engines.
    [[nodiscard]]
    unennhexium::hive<row_type>& rows() noexcept
    {
        return m_rows;
    }
    template <typename... Arguments>
    requires (std::is_constructible_v<row_type, Arguments ...>)
    row_type& append(Arguments&&... arguments)
    {
        row_type& row = *m_rows.emplace(std::forward<Arguments>(arguments) ...);
        index_row_(row);
        return row;
    }
    // Drop one row from every index (call before mutating it).
    void unindex_row_(row_type& row)
    {
        std::apply(
            [&row](auto&... indexes)
            {
                (indexes.erase(row), ...);
            },
            m_indexes
        );
    }
    // Put one row back into every index (call after mutating it, or right after appending it).
    void index_row_(row_type& row)
    {
        std::apply(
            [&row](auto&... indexes)
            {
                (indexes.insert(row), ...);
            },
            m_indexes
        );
    }
    // Remove one row: indexes first, then the hive slot.
    void erase_row_(row_type& row)
    {
        unindex_row_(row);
        m_rows.erase(std::addressof(row));
    }
    template <typename Function>
    void for_each_primary(const primary_key_type& key, Function&& function) const
    {
        for_each_index_match<0>(typename primary_index_type::key_type{ key }, std::forward<Function>(function));
    }
    template <size_t IndexIndex, typename Function>
    void for_each_index_match(
        const typename index_decl_at<IndexIndex>::key_type& key,
        Function&& function
    ) const
    {
        std::get<IndexIndex>(m_indexes).for_each_match(key, std::forward<Function>(function));
    }
    template <size_t IndexIndex, size_t Prefix, typename Function>
    void for_each_index_prefix(
        const typename index_decl_at<IndexIndex>::template prefix_key_type<Prefix>& key,
        Function&& function
    ) const
    {
        std::get<IndexIndex>(m_indexes).template for_each_prefix_match<Prefix>(key, std::forward<Function>(function));
    }
    template <size_t IndexIndex, size_t Prefix, typename Function>
    void for_each_index_range(
        const typename index_decl_at<IndexIndex>::template prefix_key_type<Prefix>& low,
        const typename index_decl_at<IndexIndex>::template prefix_key_type<Prefix>& high,
        Function&& function
    ) const
    {
        std::get<IndexIndex>(m_indexes).template for_each_prefix_range<Prefix>(low, high, std::forward<Function>(function));
    }
    // Remove every row (used by udb::truncate).
    void clear_() noexcept
    {
        clear_indexes_();
        m_rows.clear();
    }
    void clear_indexes_() noexcept
    {
        std::apply(
            [](auto&... indexes)
            {
                (indexes.clear(), ...);
            },
            m_indexes
        );
    }
    void rebuild_indexes_()
    {
        clear_indexes_();
        for (row_type& row : m_rows)
            index_row_(row);
    }
};
template <typename T>
struct is_table final : std::false_type {};
template <typename Schema, typename... Indexes>
struct is_table<table<Schema, Indexes ...>> final : std::true_type {};
template <typename T>
inline constexpr bool is_table_v = is_table<T>::value;
// udb::truncate(table): remove every row immediately.
struct truncate_fn final
{
    template <typename Table>
    requires (is_table_v<Table>)
    void operator()(Table& table) const noexcept
    {
        table.clear_();
    }
};
inline constexpr truncate_fn truncate {};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::table;
using ::unennhexium_internal_db::truncate;
}

#endif
