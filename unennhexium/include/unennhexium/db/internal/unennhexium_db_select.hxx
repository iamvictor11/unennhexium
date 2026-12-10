// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_SELECT_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_SELECT_HXX
#include "./unennhexium_db_cell.hxx"
#include "./unennhexium_db_table.hxx"
#include <algorithm>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace unennhexium_internal_db
{
// MARK: type_list / index_list / auto_list
template <typename... Types>
struct type_list final {};
template <auto... Values>
struct auto_list final {};
template <size_t... Values>
struct index_list final {};
template <typename Left, typename Right>
struct type_list_cat;
template <typename... Left, typename... Right>
struct type_list_cat<type_list<Left...>, type_list<Right...>> final
{
    using type = type_list<Left..., Right...>;
};
template <typename Left, typename Right>
using type_list_cat_t = typename type_list_cat<Left, Right>::type;
template <typename... Lists>
struct type_list_cat_all;
template <>
struct type_list_cat_all<> final
{
    using type = type_list<>;
};
template <typename List>
struct type_list_cat_all<List> final
{
    using type = List;
};
template <typename First, typename Second, typename... Rest>
struct type_list_cat_all<First, Second, Rest...> final
{
    using type = typename type_list_cat_all<type_list_cat_t<First, Second>, Rest...>::type;
};
template <typename... Lists>
using type_list_cat_all_t = typename type_list_cat_all<Lists...>::type;
template <typename List>
struct type_list_size;
template <typename... Types>
struct type_list_size<type_list<Types...>> final : std::integral_constant<size_t, sizeof...(Types)> {};
template <size_t Index, typename List>
struct type_list_at;
template <typename First, typename... Rest>
struct type_list_at<0, type_list<First, Rest...>> final
{
    using type = First;
};
template <size_t Index, typename First, typename... Rest>
struct type_list_at<Index, type_list<First, Rest...>> final
{
    using type = typename type_list_at<Index - 1, type_list<Rest...>>::type;
};
template <size_t Index, typename List>
using type_list_at_t = typename type_list_at<Index, List>::type;
template <typename List, typename T>
struct type_list_push_unique;
template <typename... Types, typename T>
struct type_list_push_unique<type_list<Types...>, T> final
{
    using type = std::conditional_t<
        (std::is_same_v<Types, T> || ...),
        type_list<Types...>,
        type_list<Types..., T>
    >;
};
// MARK: row index / row context
template <typename Row, typename... Rows>
struct row_index_of final
{
    static constexpr size_t value = []
    {
        constexpr bool matches[] { std::is_same_v<Row, Rows>..., false };
        for (size_t index = 0; index < sizeof...(Rows); ++index)
            if (matches[index])
                return index;
        return sizeof...(Rows);
    }();
};
template <typename Row, typename... Rows>
inline constexpr size_t row_index_of_v = row_index_of<Row, Rows...>::value;
// A row that is missing (left/right/full join) is replaced by a default constructed row for callbacks.
template <typename Row>
Row& row_or_default(Row* pointer) noexcept
{
    if (pointer != nullptr)
        return *pointer;
    if constexpr (std::is_default_constructible_v<Row>)
    {
        static Row value {};
        return value;
    }
    else
    {
        assert(false);
        return *pointer;
    }
}
template <typename... Rows>
struct row_context final
{
    static_assert(
        sizeof...(Rows) > 0,
        "unennhexium::db::row_context requires at least one row type"
    );
    std::tuple<Rows*...> rows {};
    template <size_t Index>
    [[nodiscard]]
    auto& get() const noexcept
    {
        return row_or_default(std::get<Index>(rows));
    }
};
template <auto Column, typename Context>
struct column_level;
template <auto Column, typename... Rows>
struct column_level<Column, row_context<Rows...>> final
{
    static constexpr size_t value = row_index_of_v<member_row_type_t<decltype(Column)>, Rows...>;
};
template <auto Column, typename Context>
inline constexpr size_t column_level_v = column_level<Column, Context>::value;
// MARK: equivalence (only uses <)
template <typename Left, typename Right>
constexpr bool equivalent_(const Left& left, const Right& right) noexcept
{
    return (!(left < right)) && (!(right < left));
}
// MARK: callback binding
// Try, in order: all rows as separate arguments, the one uniquely matching row, or the whole row_context.
template <typename Callback, typename... Rows>
struct callback_binding final
{
    static constexpr bool all_rows = std::is_invocable_v<const Callback&, Rows&...>;
    static constexpr size_t single_count = ((std::is_invocable_v<const Callback&, Rows&> ? 1 : 0) + ...);
    static constexpr size_t single_index = []
    {
        constexpr bool matches[] { std::is_invocable_v<const Callback&, Rows&>..., false };
        for (size_t index = 0; index < sizeof...(Rows); ++index)
            if (matches[index])
                return index;
        return sizeof...(Rows);
    }();
    static constexpr bool single_row = (!all_rows) && (single_count == 1);
    static constexpr bool context = std::is_invocable_v<const Callback&, const row_context<Rows...>&>;
    static constexpr bool valid = all_rows || single_row || context;
};
// Which rows a callback receives when only some columns are listed.
template <typename List, auto Column>
struct push_column_row;
template <typename... Rows, auto Column>
struct push_column_row<type_list<Rows...>, Column> final
{
    using type = typename type_list_push_unique<
        type_list<Rows...>,
        member_row_type_t<decltype(Column)>
    >::type;
};
template <typename List, auto... Columns>
struct callback_rows;
template <typename List>
struct callback_rows<List> final
{
    using type = List;
};
template <typename List, auto Column, auto... Columns>
struct callback_rows<List, Column, Columns...> final
{
    using type = typename callback_rows<typename push_column_row<List, Column>::type, Columns...>::type;
};
template <auto... Columns>
using callback_rows_t = typename callback_rows<type_list<>, Columns...>::type;
template <typename List, typename Callback>
struct invocable_with_rows;
template <typename... Rows, typename Callback>
struct invocable_with_rows<type_list<Rows...>, Callback> final :
    std::bool_constant<std::is_invocable_v<const Callback&, Rows&...>> {};
template <typename List, typename Callback>
struct order_invocable_with_rows;
template <typename... Rows, typename Callback>
struct order_invocable_with_rows<type_list<Rows...>, Callback> final :
    std::bool_constant<std::is_invocable_v<const Callback&, Rows&..., Rows&...>> {};
// MARK: conditions
// Used to check that T has exactly as many fields as selected columns
// (aggregate init silently allows fewer fields, but rejects more).
struct field_count_probe final
{
    template <typename T>
    operator T() const noexcept;
};
class no_where final
{
public:
    template <typename... Rows>
    constexpr bool matches(const row_context<Rows...>&) const noexcept
    {
        return true;
    }
};
// WHERE with a callback (all rows, the one unique row, or the whole row_context).
template <typename Callback>
struct callback_filter final
{
    Callback callback;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        using binding = callback_binding<Callback, Rows...>;
        static_assert(
            binding::valid,
            "unennhexium::db: the callback cannot be called with the selected rows"
        );
        if constexpr (binding::all_rows)
        {
            return static_cast<bool>(std::apply(
                [this](auto*... rows)
                {
                    return std::invoke(callback, row_or_default(rows)...);
                },
                context.rows
            ));
        }
        else if constexpr (binding::single_row)
        {
            return static_cast<bool>(std::invoke(callback, context.template get<binding::single_index>()));
        }
        else
        {
            return static_cast<bool>(std::invoke(callback, context));
        }
    }
};
// ON as pairs of columns, all ANDed.
template <auto... Members>
requires (sizeof...(Members) >= 2 && (sizeof...(Members) % 2 == 0))
struct equal_pair_filter final
{
    inline static constexpr auto members { std::make_tuple(Members...) };
    static constexpr size_t pair_count = sizeof...(Members) / 2;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        return matches_(context, std::make_index_sequence<pair_count>{});
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context& partial) const
    {
        std::optional<column_value_of<Column>> result;
        [&]<size_t... Pair>(std::index_sequence<Pair...>)
        {
            (try_pair_<Column, Level, Context, Pair>(partial, result), ...);
        }(std::make_index_sequence<pair_count>{});
        return result;
    }
private:
    template <typename... Rows, size_t... Pair>
    bool matches_(const row_context<Rows...>& context, std::index_sequence<Pair...>) const
    {
        return (pair_matches_<Pair, Rows...>(context) && ...);
    }
    template <size_t Pair, typename... Rows>
    bool pair_matches_(const row_context<Rows...>& context) const
    {
        constexpr auto left = std::get<2 * Pair>(members);
        constexpr auto right = std::get<2 * Pair + 1>(members);
        constexpr size_t left_level = row_index_of_v<member_row_type_t<decltype(left)>, Rows...>;
        constexpr size_t right_level = row_index_of_v<member_row_type_t<decltype(right)>, Rows...>;
        if ((std::get<left_level>(context.rows) == nullptr) || (std::get<right_level>(context.rows) == nullptr))
            return true;
        return equivalent_(
            context.template get<left_level>().*left,
            context.template get<right_level>().*right
        );
    }
    template <auto Column, size_t Level, typename Context, size_t Pair>
    void try_pair_(const Context& partial, std::optional<column_value_of<Column>>& result) const
    {
        if (result.has_value())
            return;
        constexpr auto left = std::get<2 * Pair>(members);
        constexpr auto right = std::get<2 * Pair + 1>(members);
        constexpr size_t left_level = column_level_v<left, Context>;
        constexpr size_t right_level = column_level_v<right, Context>;
        // A missing row (outer join) cannot provide a key: skip the probe instead of using a
        // default constructed value, otherwise rows that should match would be filtered out.
        if constexpr (
            same_member_v<left, Column> &&
            (right_level < Level) &&
            std::is_same_v<member_value_type_t<decltype(right)>, column_value_of<Column>>
        )
        {
            if (auto* row = std::get<right_level>(partial.rows); row != nullptr)
                result.emplace(row->*right);
        }
        else if constexpr (
            same_member_v<right, Column> &&
            (left_level < Level) &&
            std::is_same_v<member_value_type_t<decltype(left)>, column_value_of<Column>>
        )
        {
            if (auto* row = std::get<left_level>(partial.rows); row != nullptr)
                result.emplace(row->*left);
        }
    }
};
// ON with a callback, restricted to the rows of the listed columns.
template <typename Callback, auto... Columns>
struct callback_on_filter final
{
    Callback callback;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        return apply_(context, callback_rows_t<Columns...>{});
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context&) const
    {
        return std::nullopt;
    }
private:
    template <typename... ContextRows, typename... CallbackRowTypes>
    bool apply_(const row_context<ContextRows...>& context, type_list<CallbackRowTypes...>) const
    {
        static_assert(
            invocable_with_rows<type_list<CallbackRowTypes...>, Callback>::value,
            "unennhexium::db::select: the ON callback must be callable with the rows of the listed columns"
        );
        if constexpr (invocable_with_rows<type_list<CallbackRowTypes...>, Callback>::value)
        {
            return static_cast<bool>(std::invoke(
                callback,
                context.template get<row_index_of_v<CallbackRowTypes, ContextRows...>>()...
            ));
        }
        else
        {
            return false;
        }
    }
};
// MARK: GROUP BY
class no_group_by final {};
template <auto... Columns>
struct group_by_expression final
{
    static_assert(
        sizeof...(Columns) > 0,
        "unennhexium::db::select: group_by requires at least one column"
    );
    static constexpr size_t column_count = sizeof...(Columns);
    inline static constexpr auto members { std::make_tuple(Columns...) };
    using value_tuple = std::tuple<column_value_of<Columns>...>;
};
template <typename GroupBy>
struct group_by_key_of;
template <>
struct group_by_key_of<no_group_by> final
{
    using type = std::monostate;
};
template <auto... Columns>
struct group_by_key_of<group_by_expression<Columns...>> final
{
    using type = std::tuple<const column_value_of<Columns>*...>;
};
class no_having final {};
// HAVING receives the group keys plus one span of row pointers per table.
template <typename Callback, typename ValueTuple, typename RowsList>
struct having_invocation final : std::false_type {};
template <typename Callback, typename... Values, typename... Rows>
struct having_invocation<Callback, std::tuple<Values...>, type_list<Rows...>> final :
    std::bool_constant<std::is_invocable_v<const Callback&, const Values&..., std::span<const Rows*>...>> {};
// MARK: ORDER BY
class no_order_by final {};
template <typename DirectionsList, auto... Columns>
struct order_by_expression final
{
    static_assert(
        sizeof...(Columns) > 0,
        "unennhexium::db::select: order_by requires at least one column"
    );
    static constexpr bool by_callback = false;
    using direction_list = DirectionsList;
    static constexpr size_t column_count = sizeof...(Columns);
    static constexpr size_t direction_count = type_list_size<DirectionsList>::value;
    inline static constexpr auto members { std::make_tuple(Columns...) };
};
template <typename Callback, auto... Columns>
struct order_by_callback final
{
    static_assert(
        sizeof...(Columns) > 0,
        "unennhexium::db::select: order_by requires at least one column"
    );
    static constexpr bool by_callback = true;
    static constexpr size_t column_count = sizeof...(Columns);
    inline static constexpr auto members { std::make_tuple(Columns...) };
    using callback_rows_list = callback_rows_t<Columns...>;
    Callback callback;
};
template <typename ColumnsList, typename ArgumentsList>
struct order_by_shape;
template <auto... Columns, typename... Arguments>
struct order_by_shape<auto_list<Columns...>, type_list<Arguments...>> final
{
    static constexpr bool directions = []
    {
        if constexpr (
            !((std::is_same_v<std::decay_t<Arguments>, asc> || std::is_same_v<std::decay_t<Arguments>, desc>) && ...)
        )
            return false;
        else
            return (sizeof...(Arguments) == 0) || (sizeof...(Arguments) == 1) || (sizeof...(Arguments) == sizeof...(Columns));
    }();
    static constexpr bool callback = []
    {
        if constexpr (sizeof...(Arguments) != 1)
            return false;
        else
            return order_invocable_with_rows<
                callback_rows_t<Columns...>,
                std::decay_t<std::tuple_element_t<0, std::tuple<Arguments...>>>
            >::value;
    }();
    static constexpr bool valid = directions || callback;
};
// MARK: from/join arguments (columns are runtime arguments)
template <typename TableType, typename RowTuple, size_t... Indices>
auto all_columns_of_(std::index_sequence<Indices...>)
    -> type_list<std::remove_const_t<decltype(std::tuple_element_t<Indices, RowTuple>::member)>...>;
template <typename TableType>
using all_columns_of_t = decltype(all_columns_of_<TableType, typename TableType::row_tuple>(
    std::make_index_sequence<TableType::column_count>{}
));
template <typename TableType, typename Argument, typename = void>
struct argument_columns final
{
    using type = type_list<>;
};
template <typename TableType, typename Member>
struct argument_columns<TableType, Member, std::enable_if_t<
    is_column_of<Member, typename TableType::row_type>::value
>> final
{
    using type = type_list<Member>;
};
template <typename TableType>
struct argument_columns<TableType, star, void> final
{
    using type = all_columns_of_t<TableType>;
};
template <typename TableType, typename Argument>
using argument_columns_t = typename argument_columns<TableType, Argument>::type;
template <typename TableType, typename Argument>
inline constexpr bool is_from_argument_v =
    is_column_of<Argument, typename TableType::row_type>::value || std::is_same_v<Argument, star>;
template <typename TableType, typename Argument>
inline constexpr bool is_join_argument_v = is_from_argument_v<TableType, Argument>;
// MARK: select_impl
template <typename Context, typename Kinds, typename Projection, typename Where, typename Ons, typename GroupBy, typename Having, typename OrderBy>
class select_impl;
template <
    typename... Tables,
    typename... Kinds,
    typename... Members,
    typename Where,
    typename... OnTypes,
    typename GroupBy,
    typename Having,
    typename OrderBy
>
class select_impl<
    type_list<Tables...>,
    type_list<Kinds...>,
    type_list<Members...>,
    Where,
    type_list<OnTypes...>,
    GroupBy,
    Having,
    OrderBy
> final
{
    static_assert(
        sizeof...(Tables) == sizeof...(Kinds),
        "unennhexium::db::select: every table needs a join kind"
    );
public:
    using context_type = row_context<typename Tables::row_type...>;
    using row_types = type_list<typename Tables::row_type...>;
    using first_table_type = std::tuple_element_t<0, std::tuple<Tables...>>;
    using group_by_key_type = typename group_by_key_of<GroupBy>::type;
    static constexpr size_t table_count = sizeof...(Tables);
    static constexpr size_t column_count = sizeof...(Members);
    template <typename Member>
    using projected_column_t = cell<member_value_type_t<Member>>;
    template <size_t Level>
    using kind_at = type_list_at_t<Level, type_list<Kinds...>>;
    static constexpr bool right_extended = is_right_extended_v<kind_at<table_count - 1>>;
private:
    std::tuple<Tables*...> m_tables;
    std::tuple<Members...> m_columns;
    Where m_where;
    std::tuple<OnTypes...> m_ons;
    [[no_unique_address]] GroupBy m_group_by;
    [[no_unique_address]] Having m_having;
    [[no_unique_address]] OrderBy m_order_by;
public:
    select_impl(
        std::tuple<Tables*...> tables,
        std::tuple<Members...> columns,
        Where where,
        std::tuple<OnTypes...> ons,
        GroupBy group_by,
        Having having,
        OrderBy order_by
    ) :
        m_tables{ std::move(tables) },
        m_columns{ std::move(columns) },
        m_where{ std::move(where) },
        m_ons{ std::move(ons) },
        m_group_by{ std::move(group_by) },
        m_having{ std::move(having) },
        m_order_by{ std::move(order_by) } {}
public:
    // WHERE: only one per query, given as a callback over the selected rows.
    template <typename Callback>
    requires (
        std::is_same_v<Where, no_where> &&
        callback_binding<std::decay_t<Callback>, typename Tables::row_type...>::valid
    )
    auto where(Callback&& callback) const
    {
        using filter_type = callback_filter<std::decay_t<Callback>>;
        return replace_where_(filter_type{ std::forward<Callback>(callback) });
    }

    // ON: pairs of columns (even count) or a callback over the listed columns; may be chained (AND).
    template <auto... Columns>
    requires (
        sizeof...(Columns) >= 2 && (sizeof...(Columns) % 2 == 0) &&
        (!std::is_same_v<kind_at<table_count - 1>, cross>)
    )
    auto on() const
    {
        using filter_type = equal_pair_filter<Columns...>;
        return with_on_(filter_type{});
    }
    template <auto... Columns, typename Callback>
    requires (
        sizeof...(Columns) > 0 &&
        (!std::is_same_v<kind_at<table_count - 1>, cross>) &&
        invocable_with_rows<callback_rows_t<Columns...>, std::decay_t<Callback>>::value
    )
    auto on(Callback&& callback) const
    {
        using filter_type = callback_on_filter<std::decay_t<Callback>, Columns...>;
        return with_on_(filter_type{ std::forward<Callback>(callback) });
    }
    // GROUP BY: columns only.
    template <auto... Columns>
    requires (sizeof...(Columns) > 0 && std::is_same_v<GroupBy, no_group_by>)
    auto group_by() const
    {
        using group_by_type = group_by_expression<Columns...>;
        return select_impl<
            type_list<Tables...>,
            type_list<Kinds...>,
            type_list<Members...>,
            Where,
            type_list<OnTypes...>,
            group_by_type,
            Having,
            OrderBy
        >{
            m_tables,
            m_columns,
            m_where,
            m_ons,
            group_by_type{},
            m_having,
            m_order_by
        };
    }
    // HAVING receives (keys..., one span of row pointers per table).
    template <typename Callback>
    requires (
        (!std::is_same_v<GroupBy, no_group_by>) &&
        std::is_same_v<Having, no_having> &&
        having_invocation<std::decay_t<Callback>, typename GroupBy::value_tuple, row_types>::value
    )
    auto having(Callback&& callback) const
    {
        using callback_type = std::decay_t<Callback>;
        return select_impl<
            type_list<Tables...>,
            type_list<Kinds...>,
            type_list<Members...>,
            Where,
            type_list<OnTypes...>,
            GroupBy,
            callback_type,
            OrderBy
        >{
            m_tables,
            m_columns,
            m_where,
            m_ons,
            m_group_by,
            callback_type{ std::forward<Callback>(callback) },
            m_order_by
        };
    }
    // ORDER BY: columns + asc/desc (0 = all ascending, 1 = all same, N = per column) or a comparator callback.
    template <auto... Columns, typename... Arguments>
    requires (
        sizeof...(Columns) > 0 &&
        std::is_same_v<OrderBy, no_order_by> &&
        order_by_shape<auto_list<Columns...>, type_list<Arguments...>>::valid
    )
    auto order_by(Arguments... arguments) const
    {
        if constexpr (order_by_shape<auto_list<Columns...>, type_list<Arguments...>>::callback)
        {
            using callback_type = std::decay_t<std::tuple_element_t<0, std::tuple<Arguments...>>>;
            using order_by_type = order_by_callback<callback_type, Columns...>;
            return replace_order_by_(order_by_type{ std::forward<Arguments>(arguments)... });
        }
        else
        {
            ((void)arguments, ...);
            using order_by_type = order_by_expression<type_list<std::decay_t<Arguments>...>, Columns...>;
            return replace_order_by_(order_by_type{});
        }
    }
private:
    template <typename Filter>
    auto replace_where_(Filter filter) const
    {
        return select_impl<
            type_list<Tables...>,
            type_list<Kinds...>,
            type_list<Members...>,
            Filter,
            type_list<OnTypes...>,
            GroupBy,
            Having,
            OrderBy
        >{
            m_tables,
            m_columns,
            std::move(filter),
            m_ons,
            m_group_by,
            m_having,
            m_order_by
        };
    }
    template <typename Filter>
    auto with_on_(Filter filter) const
    {
        return select_impl<
            type_list<Tables...>,
            type_list<Kinds...>,
            type_list<Members...>,
            Where,
            type_list<OnTypes..., Filter>,
            GroupBy,
            Having,
            OrderBy
        >{
            m_tables,
            m_columns,
            m_where,
            std::tuple_cat(m_ons, std::make_tuple(std::move(filter))),
            m_group_by,
            m_having,
            m_order_by
        };
    }
    template <typename OrderByType>
    auto replace_order_by_(OrderByType order_by) const
    {
        return select_impl<
            type_list<Tables...>,
            type_list<Kinds...>,
            type_list<Members...>,
            Where,
            type_list<OnTypes...>,
            GroupBy,
            Having,
            OrderByType
        >{
            m_tables,
            m_columns,
            m_where,
            m_ons,
            m_group_by,
            m_having,
            std::move(order_by)
        };
    }
public:
    // JOIN: the kind comes first (inner/left/right/full/cross); omitting it means inner.
    // Rows of the joined table are appended to the context; its columns are appended to the projection.
    template <typename OtherTable, typename... Arguments>
    requires (is_table_v<OtherTable> && (is_join_argument_v<OtherTable, Arguments> && ...))
    auto join(OtherTable& other, Arguments... arguments) const
    {
        return join(inner{}, other, std::forward<Arguments>(arguments)...);
    }
    template <typename Kind, typename OtherTable, typename... Arguments>
    requires (
        is_join_kind_v<Kind> &&
        is_table_v<OtherTable> &&
        (is_join_argument_v<OtherTable, Arguments> && ...) &&
        (!right_extended)
    )
    auto join(Kind, OtherTable& other, Arguments... arguments) const
    {
        using columns = type_list_cat_all_t<argument_columns_t<OtherTable, Arguments>...>;
        using context = type_list_cat_t<type_list<Tables...>, type_list<OtherTable>>;
        using kinds = type_list_cat_t<type_list<Kinds...>, type_list<Kind>>;
        using projection = type_list_cat_t<type_list<Members...>, columns>;
        return select_impl<context, kinds, projection, Where, type_list<OnTypes...>, GroupBy, Having, OrderBy>{
            std::tuple_cat(m_tables, std::tuple<OtherTable*>{ std::addressof(other) }),
            std::tuple_cat(m_columns, join_values_<OtherTable>(arguments)...),
            m_where,
            m_ons,
            m_group_by,
            m_having,
            m_order_by
        };
    }
private:
    template <typename TableType, typename Argument>
    static auto join_values_(const Argument& argument)
    {
        if constexpr (std::is_same_v<Argument, star>)
        {
            (void)argument;
            return star_values_<TableType>(std::make_index_sequence<TableType::column_count>{});
        }
        else
        {
            return std::make_tuple(argument);
        }
    }
    template <typename TableType, size_t... Indices>
    static auto star_values_(std::index_sequence<Indices...>)
    {
        return std::make_tuple(std::tuple_element_t<Indices, typename TableType::row_tuple>::member...);
    }
public:
    [[nodiscard]]
    first_table_type& first_table() const noexcept
    {
        return *std::get<0>(m_tables);
    }
    // Enumerate every matching row context (used by select::to, remove and update).
    template <typename Function>
    void for_each_result(Function&& function) const
    {
        for (const context_type& context : result_contexts_())
            function(context);
    }
    // Write the result into output in projection order; returns how many elements were written
    // (at most output.size()). Every field of T must be udb::cell<column type>.
    template <typename T, size_t Extent>
    size_t to(std::span<T, Extent> output)
    {
        static_assert(
            !std::is_const_v<T>,
            "unennhexium::db::select::to requires a non-const element type"
        );
        static_assert(
            std::is_constructible_v<T, projected_column_t<Members>...>,
            "unennhexium::db::select::to: every field of T must be udb::cell<column type>"
        );
        static_assert(
            !std::is_constructible_v<T, projected_column_t<Members>..., field_count_probe>,
            "unennhexium::db::select::to: T has more fields than the selected columns"
        );
        static_assert(
            std::is_assignable_v<T&, T>,
            "unennhexium::db::select::to: T must be assignable"
        );

        std::vector<context_type> results = result_contexts_();

        if constexpr (!std::is_same_v<GroupBy, no_group_by>)
            results = flatten_groups_(results);

        if constexpr (!std::is_same_v<OrderBy, no_order_by>)
        {
            std::stable_sort(
                results.begin(),
                results.end(),
                [this](const context_type& lhs, const context_type& rhs)
                {
                    return compare_by_(lhs, rhs);
                }
            );
        }

        const size_t count = std::min(output.size(), results.size());

        for (size_t index = 0; index < count; ++index)
            project_(output[index], results[index], std::index_sequence_for<Members...>{});

        return count;
    }
private:
    std::vector<context_type> result_contexts_() const
    {
        std::vector<context_type> contexts = collect_();
        emit_right_extensions_(contexts);
        return contexts;
    }
    std::vector<context_type> collect_() const
    {
        std::vector<context_type> contexts;
        context_type context {};
        auto visit = [&contexts](const context_type& item)
        {
            contexts.push_back(item);
        };
        enumerate_<0>(context, visit);
        return contexts;
    }
    // A right/full join also emits rows of the last table that matched nothing on the left.
    void emit_right_extensions_(std::vector<context_type>& contexts) const
    {
        if constexpr (right_extended)
        {
            constexpr size_t last = table_count - 1;
            using last_table_type = std::tuple_element_t<last, std::tuple<Tables...>>;
            using last_row_type = typename last_table_type::row_type;

            std::set<last_row_type*, std::less<>> seen;
            for (const context_type& context : contexts)
            {
                if (last_row_type* row = std::get<last>(context.rows); row != nullptr)
                    seen.insert(row);
            }
            for (last_row_type& row : std::get<last>(m_tables)->rows())
            {
                if (seen.contains(std::addressof(row)))
                    continue;
                context_type context {};
                std::get<last>(context.rows) = std::addressof(row);
                if (matches_all_(context))
                    contexts.push_back(context);
            }
        }
    }
    bool matches_all_(const context_type& context) const
    {
        if constexpr (!std::is_same_v<Where, no_where>)
        {
            if (!m_where.matches(context))
                return false;
        }
        return std::apply(
            [&context](const auto&... ons)
            {
                return (ons.matches(context) && ...);
            },
            m_ons
        );
    }
    template <size_t Level, typename Visit>
    bool enumerate_(context_type& context, Visit& visit) const
    {
        if constexpr (Level == sizeof...(Tables))
        {
            if (matches_all_(context))
            {
                visit(context);
                return true;
            }
            return false;
        }
        else
        {
            using table_type = std::tuple_element_t<Level, std::tuple<Tables...>>;
            using row_type = typename table_type::row_type;
            bool produced = false;
            auto visit_row = [&](row_type* row)
            {
                std::get<Level>(context.rows) = row;
                produced = enumerate_<Level + 1>(context, visit) || produced;
            };
            if (!try_index_<Level>(context, visit_row))
            {
                for (row_type& row : std::get<Level>(m_tables)->rows())
                    visit_row(std::addressof(row));
            }
            if constexpr (Level > 0 && is_left_extended_v<kind_at<Level>>)
            {
                // No match on the joined side: null-extend this level and keep going with the
                // later joins (they see a missing row and treat their conditions as satisfied).
                if (!produced)
                {
                    std::get<Level>(context.rows) = nullptr;
                    produced = enumerate_<Level + 1>(context, visit) || produced;
                }
            }
            return produced;
        }
    }

    // MARK: index selection
    template <typename TableType, size_t... IndexIndices>
    static constexpr size_t max_prefix_of_(std::index_sequence<IndexIndices...>)
    {
        size_t result = 0;
        ((result = std::max(result, TableType::template index_decl_at<IndexIndices>::column_count)), ...);
        return result;
    }
    template <typename TableType>
    static constexpr size_t max_prefix_of()
    {
        return max_prefix_of_<TableType>(std::make_index_sequence<TableType::index_count>{});
    }
    template <size_t Level, typename Visit>
    bool try_index_(const context_type& partial, Visit& visit) const
    {
        using table_type = std::tuple_element_t<Level, std::tuple<Tables...>>;
        constexpr size_t max_prefix = max_prefix_of<table_type>();
        bool used = false;
        [&]<size_t... Offsets>(std::index_sequence<Offsets...>)
        {
            (try_length_<Level, max_prefix - Offsets>(partial, used, visit), ...);
        }(std::make_index_sequence<max_prefix>{});
        return used;
    }
    template <size_t Level, size_t Length, typename Visit>
    void try_length_(const context_type& partial, bool& used, Visit& visit) const
    {
        if (used)
            return;
        using table_type = std::tuple_element_t<Level, std::tuple<Tables...>>;
        [&]<size_t... IndexIndices>(std::index_sequence<IndexIndices...>)
        {
            (try_one_index_<Level, Length, IndexIndices>(partial, used, visit), ...);
        }(std::make_index_sequence<table_type::index_count>{});
    }
    template <size_t Level, size_t Length, size_t IndexIndex, typename Visit>
    void try_one_index_(const context_type& partial, bool& used, Visit& visit) const
    {
        using table_type = std::tuple_element_t<Level, std::tuple<Tables...>>;
        using index_decl = typename table_type::template index_decl_at<IndexIndex>;
        if constexpr (Length <= index_decl::column_count)
        {
            if (used)
                return;
            auto key = build_prefix_key_<Level, index_decl, Length>(partial);
            if (!key.has_value())
                return;
            used = true;
            std::get<Level>(m_tables)->template for_each_index_prefix<IndexIndex, Length>(*key, visit);
        }
    }
    template <size_t Level, typename IndexDecl, size_t Length>
    std::optional<typename IndexDecl::template prefix_key_type<Length>> build_prefix_key_(const context_type& partial) const
    {
        return build_prefix_key_impl_<Level, IndexDecl>(partial, std::make_index_sequence<Length>{});
    }
    template <size_t Level, typename IndexDecl, size_t... Indices>
    std::optional<typename IndexDecl::template prefix_key_type<sizeof...(Indices)>> build_prefix_key_impl_(
        const context_type& partial,
        std::index_sequence<Indices...>
    ) const
    {
        auto parts = std::make_tuple(
            find_constraint_<std::get<Indices>(IndexDecl::members), Level>(partial)...
        );
        if (!(std::get<Indices>(parts).has_value() && ...))
            return std::nullopt;
        return typename IndexDecl::template prefix_key_type<sizeof...(Indices)>{ *std::get<Indices>(parts)... };
    }
    // Only ON conditions provide equality constraints for index lookups.
    template <auto Column, size_t Level>
    std::optional<column_value_of<Column>> find_constraint_(const context_type& partial) const
    {
        std::optional<column_value_of<Column>> result;
        std::apply(
            [this, &partial, &result](const auto&... ons)
            {
                (try_on_constraint_<Column, Level>(ons, partial, result), ...);
            },
            m_ons
        );
        return result;
    }
    template <auto Column, size_t Level, typename Filter>
    void try_on_constraint_(
        const Filter& filter,
        const context_type& partial,
        std::optional<column_value_of<Column>>& result
    ) const
    {
        if (result.has_value())
            return;
        result = filter.template constraint<Column, Level>(partial);
    }
    // MARK: grouping
    std::vector<context_type> flatten_groups_(const std::vector<context_type>& contexts) const
    {
        struct group_entry final
        {
            group_by_key_type key;
            std::vector<context_type> rows;
        };

        std::vector<group_entry> groups;

        for (const context_type& context : contexts)
        {
            group_by_key_type key = make_group_by_key_(context, std::make_index_sequence<GroupBy::column_count>{});
            auto iterator = std::find_if(
                groups.begin(),
                groups.end(),
                [&key](const group_entry& entry)
                {
                    return group_by_keys_equal_(entry.key, key);
                }
            );
            if (iterator == groups.end())
                groups.push_back(group_entry{ std::move(key), { context } });
            else
                iterator->rows.push_back(context);
        }

        std::vector<context_type> results;

        for (const group_entry& group : groups)
        {
            if constexpr (!std::is_same_v<Having, no_having>)
            {
                auto table_rows = make_row_pointer_table_(group.rows, std::make_index_sequence<sizeof...(Tables)>{});
                const bool accepted = std::apply(
                    [this, &table_rows](const auto&... keys)
                    {
                        return std::apply(
                            [this, &keys...](const auto&... rows)
                            {
                                return static_cast<bool>(std::invoke(m_having, *keys..., std::span{ rows }...));
                            },
                            table_rows
                        );
                    },
                    group.key
                );
                if (!accepted)
                    continue;
            }
            results.insert(results.end(), group.rows.begin(), group.rows.end());
        }

        return results;
    }
    template <size_t Level>
    static auto make_row_pointers_(const std::vector<context_type>& rows)
    {
        using table_type = std::tuple_element_t<Level, std::tuple<Tables...>>;
        using row_type = typename table_type::row_type;
        std::vector<const row_type*> pointers;
        pointers.reserve(rows.size());
        for (const context_type& context : rows)
            pointers.push_back(std::get<Level>(context.rows));
        return pointers;
    }
    template <size_t... Levels>
    static auto make_row_pointer_table_(const std::vector<context_type>& rows, std::index_sequence<Levels...>)
    {
        return std::make_tuple(make_row_pointers_<Levels>(rows)...);
    }
    template <size_t... Indices>
    group_by_key_type make_group_by_key_(const context_type& context, std::index_sequence<Indices...>) const
    {
        return group_by_key_type{
            std::addressof(context.template get<column_level_v<std::get<Indices>(GroupBy::members), context_type>>().*
                           std::get<Indices>(GroupBy::members))...
        };
    }
    static bool group_by_keys_equal_(const group_by_key_type& left, const group_by_key_type& right)
    {
        return group_by_keys_equal_impl_(left, right, std::make_index_sequence<GroupBy::column_count>{});
    }
    template <typename Left, typename Right, size_t... Indices>
    static bool group_by_keys_equal_impl_(const Left& left, const Right& right, std::index_sequence<Indices...>)
    {
        return (equivalent_(*std::get<Indices>(left), *std::get<Indices>(right)) && ...);
    }
    // MARK: ordering
    template <size_t Index>
    static constexpr bool descending_at_()
    {
        using directions = typename OrderBy::direction_list;
        constexpr size_t count = type_list_size<directions>::value;
        if constexpr (count == 0)
            return false;
        else if constexpr (count == 1)
            return std::is_same_v<std::decay_t<type_list_at_t<0, directions>>, desc>;
        else
            return std::is_same_v<std::decay_t<type_list_at_t<Index, directions>>, desc>;
    }
    bool compare_by_(const context_type& lhs, const context_type& rhs) const
    {
        if constexpr (OrderBy::by_callback)
        {
            return compare_by_callback_(lhs, rhs, typename OrderBy::callback_rows_list{});
        }
        else
        {
            int result = 0;
            compare_by_columns_(lhs, rhs, result, std::make_index_sequence<OrderBy::column_count>{});
            return result < 0;
        }
    }
    template <typename... CallbackRowTypes>
    bool compare_by_callback_(const context_type& lhs, const context_type& rhs, type_list<CallbackRowTypes...>) const
    {
        return static_cast<bool>(std::invoke(
            m_order_by.callback,
            lhs.template get<row_index_of_v<CallbackRowTypes, typename Tables::row_type...>>()...,
            rhs.template get<row_index_of_v<CallbackRowTypes, typename Tables::row_type...>>()...
        ));
    }
    template <size_t... Indices>
    void compare_by_columns_(const context_type& lhs, const context_type& rhs, int& result, std::index_sequence<Indices...>) const
    {
        auto compare_one = [&]<size_t Index>()
        {
            if (result != 0)
                return;
            constexpr auto column = std::get<Index>(OrderBy::members);
            constexpr size_t level = column_level_v<column, context_type>;
            const auto& left = lhs.template get<level>().*column;
            const auto& right = rhs.template get<level>().*column;
            int order = 0;
            if (left < right)
                order = -1;
            else if (right < left)
                order = 1;
            if (order != 0)
                result = descending_at_<Index>() ? -order : order;
        };
        (compare_one.template operator()<Indices>(), ...);
    }
    // MARK: projection
    template <typename T, size_t... Indices>
    void project_(T& output, const context_type& context, std::index_sequence<Indices...>) const
    {
        output = T{ field_<Indices>(context)... };
    }
    template <size_t Index>
    auto field_(const context_type& context) const
    {
        using member_type = std::tuple_element_t<Index, std::tuple<Members...>>;
        using value_type = member_value_type_t<member_type>;
        constexpr size_t level = row_index_of_v<member_row_type_t<member_type>, typename Tables::row_type...>;
        static_assert(
            level < sizeof...(Tables),
            "unennhexium::db::select: the selected column does not belong to any selected table"
        );
        using row_type = typename std::tuple_element_t<level, std::tuple<Tables...>>::row_type;
        row_type* row = std::get<level>(context.rows);
        const member_type member = std::get<Index>(m_columns);
        const value_type* value = (row != nullptr) ? std::addressof(row->*member) : nullptr;
        return (value != nullptr) ? cell<value_type>{ value } : cell<value_type>{ null };
    }
};
// MARK: select
class select final
{
    select() = delete;
public:
    template <typename TableType, typename... Arguments>
    requires (is_table_v<TableType> && (is_from_argument_v<TableType, Arguments> && ...))
    static auto from(TableType& source, Arguments... arguments)
    {
        using columns = type_list_cat_all_t<argument_columns_t<TableType, Arguments>...>;
        return select_impl<
            type_list<TableType>,
            type_list<inner>,
            columns,
            no_where,
            type_list<>,
            no_group_by,
            no_having,
            no_order_by
        >{
            std::tuple<TableType*>{ std::addressof(source) },
            concat_tuples_(column_values_<TableType>(arguments)...),
            no_where{},
            std::tuple<>{},
            no_group_by{},
            no_having{},
            no_order_by{}
        };
    }
private:
    template <typename TableType, typename Argument>
    static auto column_values_(const Argument& argument)
    {
        if constexpr (std::is_same_v<Argument, star>)
        {
            (void)argument;
            return star_values_<TableType>(std::make_index_sequence<TableType::column_count>{});
        }
        else
        {
            return std::make_tuple(argument);
        }
    }
    template <typename TableType, size_t... Indices>
    static auto star_values_(std::index_sequence<Indices...>)
    {
        return std::make_tuple(std::tuple_element_t<Indices, typename TableType::row_tuple>::member...);
    }
    template <typename... Tuples>
    static auto concat_tuples_(Tuples... tuples)
    {
        if constexpr (sizeof...(Tuples) == 0)
            return std::tuple<>{};
        else
            return std::tuple_cat(std::move(tuples)...);
    }
};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::select;
}

#endif
