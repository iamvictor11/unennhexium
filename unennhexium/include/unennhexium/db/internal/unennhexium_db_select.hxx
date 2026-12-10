/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
 * License: MIT (see LICENSE)
 */
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_SELECT_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_SELECT_HXX
#include "./unennhexium_db_table.hxx"
#include <variant>
#include <span>
#include <concepts>
#include <functional>
#include <algorithm>
#include <limits>
#include <cstdint>
#include <type_traits>
#include <tuple>
#include <vector>
#include <utility>

namespace unennhexium_internal_db
{
template <typename Callback, typename Row>
concept where_callback =
    std::invocable<Callback&, const Row&> &&
    std::same_as<std::invoke_result_t<Callback&, const Row&>, bool>;
template <typename... Members>
struct group_expression final { std::tuple<Members...> members; };
template <typename Callback, typename KeyTuple, typename Row>
struct having_callback_traits;
template <typename Callback, typename... Keys, typename Row>
struct having_callback_traits<Callback, std::tuple<Keys...>, Row>
{
    static constexpr bool value = []
    {
        if constexpr (std::is_invocable_v<Callback&, const Keys&..., std::span<const Row>>)
            return std::same_as<
                std::invoke_result_t<Callback&, const Keys&..., std::span<const Row>>,
                bool
            >;
        else
            return false;
    }();
};
template <typename Callback, typename KeyTuple, typename Row>
concept having_callback = having_callback_traits<Callback, KeyTuple, Row>::value;
template <typename Callback, typename Row>
concept order_callback =
    std::invocable<Callback&, const Row&, const Row&> &&
    std::same_as<std::invoke_result_t<Callback&, const Row&, const Row&>, bool>;

template <typename T>
using select_value_type = std::conditional_t<
    std::is_arithmetic_v<std::remove_cvref_t<T>> ||
    std::is_enum_v<std::remove_cvref_t<T>>,
    std::remove_cvref_t<T>,
    const std::remove_cvref_t<T>&
>;
template <typename Group, typename Row>
struct group_key;
template <typename Row>
struct group_key<std::monostate, Row>
{
    using type = std::monostate;
};
template <typename... Members, typename Row>
struct group_key<group_expression<Members...>, Row>
{
    using type = std::tuple<std::remove_cvref_t<decltype(std::declval<const Row&>().*std::declval<Members>())>...>;
};
template <typename Group, typename Row>
using group_key_t = typename group_key<Group, Row>::type;

// MARK: select
template <typename Where, typename Group, typename Having, typename Order, typename TableSchema, typename... Members>
requires (
    is_schema_v<TableSchema> &&
    (std::is_member_object_pointer_v<Members> && ...) &&
    (std::is_same_v<typename member_pointer_traits<Members>::row_type, typename TableSchema::row_type> && ...)
)
class select_impl final
{
public:
    using schema_type = TableSchema;
    using row_type = typename TableSchema::row_type;
    using table_type = table<TableSchema>;
    static constexpr size_t column_count = sizeof...(Members);
    using member_tuple = std::tuple<Members...>;
    template <typename Member>
    using member_type = select_value_type<decltype(std::declval<const row_type&>().*std::declval<Member>())>;
    using value_tuple = std::tuple<member_type<Members>...>;
    using result_type = value_tuple;
    using group_key_type = group_key_t<Group, row_type>;
private:
    static_assert(
        std::is_same_v<Where, std::monostate> || where_callback<Where, row_type>,
        "unennhexium::db::select where callback must be bool(const row_type&)"
    );
    static_assert(
        std::is_same_v<Having, std::monostate> || (!std::is_same_v<Group, std::monostate> && having_callback<Having, group_key_type, row_type>),
        "unennhexium::db::select having callback requires Group and must be bool(const key1&, ..., span<const row_type>)"
    );
    static_assert(
        std::is_same_v<Order, std::monostate> || order_callback<Order, row_type>,
        "unennhexium::db::select order callback must be bool(const row_type&, const row_type&)"
    );
private:
    table_type& m_table;
    member_tuple m_members;
private:
    [[no_unique_address]] Where m_where;
    [[no_unique_address]] Group m_group;
    [[no_unique_address]] Having m_having;
    [[no_unique_address]] Order m_order;
public:
    explicit select_impl(table_type& table, Members... members)
    requires (
        std::is_same_v<Where, std::monostate> &&
        std::is_same_v<Group, std::monostate> &&
        std::is_same_v<Having, std::monostate> &&
        std::is_same_v<Order, std::monostate>
    ) : m_table{ table }, m_members{ members... } {}
    explicit select_impl(
        table_type& table,
        member_tuple members,
        Where where = {},
        Group group = {},
        Having having = {},
        Order order = {}
    ) noexcept (
        std::is_nothrow_move_constructible_v<member_tuple> &&
        std::is_nothrow_move_constructible_v<Where> &&
        std::is_nothrow_move_constructible_v<Group> &&
        std::is_nothrow_move_constructible_v<Having> &&
        std::is_nothrow_move_constructible_v<Order>
    ) :
        m_table{ table },
        m_members{ std::move(members) },
        m_where{ std::move(where) },
        m_group{ std::move(group) },
        m_having{ std::move(having) },
        m_order{ std::move(order) } {}
public:
    template <typename NeoCallback>
    requires (where_callback<std::decay_t<NeoCallback>, row_type>)
    auto where(NeoCallback&& callback)
    {
        using callback_type = std::decay_t<NeoCallback>;
        return select_impl<callback_type, Group, Having, Order, TableSchema, Members...>{
            m_table,
            m_members,
            std::forward<NeoCallback>(callback),
            m_group,
            m_having,
            m_order
        };
    }
    template <typename... GroupMembers>
    requires (
        sizeof...(GroupMembers) > 0 &&
        (std::is_member_object_pointer_v<GroupMembers> && ...) &&
        (std::is_same_v<typename member_pointer_traits<GroupMembers>::row_type, row_type> && ...)
    )
    auto group(GroupMembers... members)
    {
        using group_type = group_expression<GroupMembers...>;
        return select_impl<Where, group_type, Having, Order, TableSchema, Members...>{
            m_table,
            m_members,
            m_where,
            group_type{ std::tuple<GroupMembers...>{ members... } },
            m_having,
            m_order
        };
    }
    template <typename NeoCallback>
    requires (!std::is_same_v<Group, std::monostate> && having_callback<std::decay_t<NeoCallback>, group_key_type, row_type>)
    auto having(NeoCallback&& callback)
    {
        using callback_type = std::decay_t<NeoCallback>;
        return select_impl<Where, Group, callback_type, Order, TableSchema, Members...>{
            m_table,
            m_members,
            m_where,
            m_group,
            std::forward<NeoCallback>(callback),
            m_order
        };
    }
    template <typename NeoCallback>
    requires (order_callback<std::decay_t<NeoCallback>, row_type>)
    auto order(NeoCallback&& callback)
    {
        using callback_type = std::decay_t<NeoCallback>;
        return select_impl<Where, Group, Having, callback_type, TableSchema, Members...>{
            m_table,
            m_members,
            m_where,
            m_group,
            m_having,
            std::forward<NeoCallback>(callback)
        };
    }
private:
    template <size_t... Indices>
    group_key_type make_group_key_(const row_type& row, std::index_sequence<Indices...>) const
    requires (!std::is_same_v<Group, std::monostate>)
    {
        return group_key_type{ row.*std::get<Indices>(m_group.members)... };
    }
    template <size_t... Indices>
    value_tuple project_(const row_type& row, std::index_sequence<Indices...>) const
    {
        return value_tuple{ row.*std::get<Indices>(m_members)... };
    }
    value_tuple project_(const row_type& row) const
    {
        return project_(row, std::index_sequence_for<Members...>{});
    }
public:
    template <typename Vector = std::vector<value_tuple>>
    select_impl& to(Vector& outv, size_t limit = SIZE_MAX)
    {
        outv.clear();

        if (limit == 0)
            return *this;

        std::vector<row_type> result_rows;

        if constexpr (std::is_same_v<Group, std::monostate>)
        {
            for (const auto& row : m_table.m_rows)
            {
                if constexpr (!std::is_same_v<Where, std::monostate>)
                    if (!std::invoke(m_where, row))
                        continue;

                result_rows.emplace_back(row);
            }
        }
        else
        {
            struct group_entry final
            {
                group_key_type key;
                std::vector<row_type> rows;
            };

            std::vector<group_entry> groups;

            for (const auto& row : m_table.m_rows)
            {
                if constexpr (!std::is_same_v<Where, std::monostate>)
                    if (!std::invoke(m_where, row))
                        continue;

                auto key = make_group_key_(
                    row,
                    std::make_index_sequence<std::tuple_size_v<decltype(m_group.members)>>{}
                );

                auto iter = std::find_if(
                    groups.begin(), groups.end(),
                    [&key](const group_entry& group) { return group.key == key; }
                );

                if (iter == groups.end())
                    groups.push_back({ std::move(key), { row } });
                else
                    iter->rows.emplace_back(row);
            }

            for (const auto& group : groups)
            {
                if constexpr (!std::is_same_v<Having, std::monostate>)
                {
                    const auto rows = std::span<const row_type>{ group.rows.data(), group.rows.size() };

                    const bool accepted = std::apply(
                        [this, &rows](const auto&... keys)
                        {
                            return std::invoke(m_having, keys..., rows);
                        },
                        group.key
                    );

                    if (!accepted)
                        continue;
                }

                for (const auto& row : group.rows)
                    result_rows.emplace_back(row);
            }
        }

        if constexpr (!std::is_same_v<Order, std::monostate>)
        {
            std::stable_sort(
                result_rows.begin(), result_rows.end(),
                [this](const row_type& lhs, const row_type& rhs)
                {
                    return std::invoke(m_order, lhs, rhs);
                }
            );
        }

        const size_t result_count = std::min(limit, result_rows.size());

        outv.reserve(result_count);

        for (size_t i = 0; i < result_count; ++i)
            outv.emplace_back(project_(result_rows[i]));

        return *this;
    }
};
class select final
{
    select() = delete;
public:
    template <typename TableSchema, typename... Members>
    requires (
        is_schema_v<TableSchema> &&
        (std::is_member_object_pointer_v<Members> && ...) &&
        (std::is_same_v<typename member_pointer_traits<Members>::row_type, typename TableSchema::row_type> && ...)
    )
    static auto from(table<TableSchema>& table, Members... members)
    {
        return select_impl<
            std::monostate,
            std::monostate,
            std::monostate,
            std::monostate,
            TableSchema,
            Members...
        >{ table, members... };
    }
private:
    template <typename TableSchema, size_t... Indices>
    static auto from_star_(table<TableSchema>& table, std::index_sequence<Indices...>)
    {
        return from(
            table,
            std::tuple_element_t<Indices, typename TableSchema::row_tuple>::member...
        );
    }
public:
    template <typename TableSchema>
    requires (is_schema_v<TableSchema>)
    static auto from(table<TableSchema>& table, star)
    {
        return from_star_(
            table,
            std::make_index_sequence<TableSchema::column_count>{}
        );
    }
};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::select;
}

#endif
