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
#include <initializer_list>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>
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
// A row that is missing (outer join) is replaced by a default constructed row for callbacks.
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
// MARK: expression DSL (WHERE / ON)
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
    template <typename... Rows>
    constexpr bool matches_join(const row_context<Rows...>&) const noexcept
    {
        return true;
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        return false;
    }
    template <auto Column, size_t Level, typename Context>
    constexpr std::optional<column_value_of<Column>> constraint(const Context&) const noexcept
    {
        return std::nullopt;
    }
};
// A column reference: udb::col<&User::id>
template <auto Member>
struct column_ref final
{
    static constexpr auto member { Member };
    using owner_type = member_row_type_t<decltype(Member)>;
    using value_type = member_value_type_t<decltype(Member)>;
};
template <auto Member>
inline constexpr column_ref<Member> col {};
// A literal value (stored by value).
template <typename Value>
struct literal_expr final
{
    using value_type = Value;
    Value value;
};
// MARK: value expressions (arithmetic / bitwise)
struct add_tag final {};
struct subtract_tag final {};
struct multiply_tag final {};
struct divide_tag final {};
struct modulo_tag final {};
struct bit_and_tag final {};
struct bit_or_tag final {};
struct bit_xor_tag final {};
struct shift_left_tag final {};
struct shift_right_tag final {};
struct negate_tag final {};
struct complement_tag final {};
template <typename Tag, typename Left, typename Right>
struct binary_value_expr final
{
    Left left;
    Right right;
    template <typename... Rows>
    auto value(const row_context<Rows...>& context) const
    {
        return compute_(Tag{}, value_of(left, context), value_of(right, context));
    }
};
template <typename Tag, typename Inner>
struct unary_value_expr final
{
    Inner inner;
    template <typename... Rows>
    auto value(const row_context<Rows...>& context) const
    {
        return compute_(Tag{}, value_of(inner, context));
    }
};
struct equal_tag final {};
struct not_equal_tag final {};
struct less_tag final {};
struct less_equal_tag final {};
struct greater_tag final {};
struct greater_equal_tag final {};
// Traits used while the nodes are defined below.
template <typename T>
struct is_column_ref;
template <typename T>
struct is_literal_expr;
// MARK: value access
template <auto Member, typename... Rows>
const auto& value_of(column_ref<Member>, const row_context<Rows...>& context)
{
    constexpr size_t level = row_index_of_v<member_row_type_t<decltype(Member)>, Rows...>;
    return context.template get<level>().*Member;
}
template <typename Value, typename... Rows>
const Value& value_of(const literal_expr<Value>& operand, const row_context<Rows...>&)
{
    return operand.value;
}
template <typename Tag, typename Left, typename Right, typename... Rows>
auto value_of(const binary_value_expr<Tag, Left, Right>& operand, const row_context<Rows...>& context)
{
    return operand.value(context);
}
template <typename Tag, typename Inner, typename... Rows>
auto value_of(const unary_value_expr<Tag, Inner>& operand, const row_context<Rows...>& context)
{
    return operand.value(context);
}
// MARK: value comparison (numeric types are compared in their common type)
template <typename Left, typename Right>
constexpr bool values_equal_(const Left& left, const Right& right)
{
    if constexpr (std::is_same_v<Left, Right>)
        return left == right;
    else if constexpr (std::is_arithmetic_v<Left> && std::is_arithmetic_v<Right>)
        return static_cast<std::common_type_t<Left, Right>>(left) == static_cast<std::common_type_t<Left, Right>>(right);
    else
        return left == right;
}
template <typename Left, typename Right>
constexpr bool values_less_(const Left& left, const Right& right)
{
    if constexpr (std::is_arithmetic_v<Left> && std::is_arithmetic_v<Right> && !std::is_same_v<Left, Right>)
        return static_cast<std::common_type_t<Left, Right>>(left) < static_cast<std::common_type_t<Left, Right>>(right);
    else
        return left < right;
}
// Whether an operand can supply an equality value while enumerating Level:
// a literal always can, a column only if it is at an earlier level.
template <typename Operand, auto Column>
constexpr bool provides_member_match_()
{
    if constexpr (is_column_ref<Operand>::value)
        return same_member_v<Operand::member, Column>;
    else
        return false;
}
template <typename Operand, size_t Level, typename Context>
constexpr bool provides_operand_()
{
    if constexpr (is_literal_expr<Operand>::value)
        return true;
    else if constexpr (is_column_ref<Operand>::value)
        return column_level_v<Operand::member, Context> < Level;
    else
        return false;
}
template <typename Tag, typename Left, typename Right>
constexpr bool compare_values_(Tag, const Left& left, const Right& right)
{
    if constexpr (std::is_same_v<Tag, equal_tag>)
        return values_equal_(left, right);
    else if constexpr (std::is_same_v<Tag, not_equal_tag>)
        return !values_equal_(left, right);
    else if constexpr (std::is_same_v<Tag, less_tag>)
        return values_less_(left, right);
    else if constexpr (std::is_same_v<Tag, less_equal_tag>)
        return !values_less_(right, left);
    else if constexpr (std::is_same_v<Tag, greater_tag>)
        return values_less_(right, left);
    else
        return !values_less_(left, right);
}
// MARK: value computation (numeric common type, so mixed signedness does not warn)
template <typename Tag, typename Left, typename Right>
auto compute_(Tag, const Left& left, const Right& right)
{
    using common_type = std::common_type_t<Left, Right>;
    static_assert(
        std::is_arithmetic_v<common_type>,
        "unennhexium::db: arithmetic/bitwise expressions require arithmetic operands"
    );
    using value_type = std::common_type_t<Left, Right>;
    const value_type left_value = static_cast<value_type>(left);
    const value_type right_value = static_cast<value_type>(right);
    if constexpr (std::is_same_v<Tag, add_tag>)
        return static_cast<value_type>(left_value + right_value);
    else if constexpr (std::is_same_v<Tag, subtract_tag>)
        return static_cast<value_type>(left_value - right_value);
    else if constexpr (std::is_same_v<Tag, multiply_tag>)
        return static_cast<value_type>(left_value * right_value);
    else if constexpr (std::is_same_v<Tag, divide_tag>)
        return static_cast<value_type>(left_value / right_value);
    else if constexpr (std::is_same_v<Tag, modulo_tag>)
        return static_cast<value_type>(left_value % right_value);
    else if constexpr (std::is_same_v<Tag, bit_and_tag>)
        return static_cast<value_type>(left_value & right_value);
    else if constexpr (std::is_same_v<Tag, bit_or_tag>)
        return static_cast<value_type>(left_value | right_value);
    else if constexpr (std::is_same_v<Tag, bit_xor_tag>)
        return static_cast<value_type>(left_value ^ right_value);
    else if constexpr (std::is_same_v<Tag, shift_left_tag>)
        return static_cast<value_type>(left_value << right_value);
    else
        return static_cast<value_type>(left_value >> right_value);
}
template <typename Tag, typename Inner>
auto compute_(Tag, const Inner& inner)
{
    static_assert(
        std::is_arithmetic_v<Inner>,
        "unennhexium::db: arithmetic/bitwise expressions require arithmetic operands"
    );
    if constexpr (std::is_same_v<Tag, negate_tag>)
        return static_cast<Inner>(-inner);
    else
        return static_cast<Inner>(~inner);
}
// MARK: operand values for index constraints
template <auto Column, size_t Level, typename Value, typename Context>
std::optional<column_value_of<Column>> operand_constraint_(const literal_expr<Value>& operand, const Context&)
{
    return static_cast<column_value_of<Column>>(operand.value);
}
template <auto Column, size_t Level, auto Member, typename Context>
std::optional<column_value_of<Column>> operand_constraint_(const column_ref<Member>&, const Context& partial)
{
    constexpr size_t source_level = column_level_v<Member, Context>;
    if constexpr (
        (source_level < Level) &&
        std::is_same_v<member_value_type_t<decltype(Member)>, column_value_of<Column>>
    )
    {
        // A missing row (outer join) cannot provide a key: skip the probe instead of using a
        // default constructed value, otherwise rows that should match would be filtered out.
        if (auto* row = std::get<source_level>(partial.rows); row != nullptr)
            return static_cast<column_value_of<Column>>(row->*Member);
    }
    return std::nullopt;
}
template <auto Column, size_t Level, typename Operand, typename Context>
requires (!is_literal_expr<Operand>::value && !is_column_ref<Operand>::value)
std::optional<column_value_of<Column>> operand_constraint_(const Operand&, const Context&)
{
    return std::nullopt;
}
// MARK: missing-row handling (ON conditions treat a missing row as satisfied)
template <auto Member, typename... Rows>
bool operand_missing_(column_ref<Member>, const row_context<Rows...>& context)
{
    constexpr size_t level = row_index_of_v<member_row_type_t<decltype(Member)>, Rows...>;
    return std::get<level>(context.rows) == nullptr;
}
template <typename Value, typename... Rows>
constexpr bool operand_missing_(const literal_expr<Value>&, const row_context<Rows...>&)
{
    return false;
}
template <typename Tag, typename Left, typename Right, typename... Rows>
bool operand_missing_(const binary_value_expr<Tag, Left, Right>& operand, const row_context<Rows...>& context)
{
    return operand_missing_(operand.left, context) || operand_missing_(operand.right, context);
}
template <typename Tag, typename Inner, typename... Rows>
bool operand_missing_(const unary_value_expr<Tag, Inner>& operand, const row_context<Rows...>& context)
{
    return operand_missing_(operand.inner, context);
}
// MARK: comparison expression
template <typename Tag, typename Left, typename Right>
struct compare_expr final
{
    Left left;
    Right right;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        return compare_values_(Tag{}, value_of(left, context), value_of(right, context));
    }
    template <typename... Rows>
    bool matches_join(const row_context<Rows...>& context) const
    {
        if (operand_missing_(left, context) || operand_missing_(right, context))
            return true;
        return matches(context);
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        if constexpr (!std::is_same_v<Tag, equal_tag>)
        {
            return false;
        }
        else
        {
            if constexpr (provides_member_match_<Left, Column>())
                return provides_operand_<Right, Level, Context>();
            else if constexpr (provides_member_match_<Right, Column>())
                return provides_operand_<Left, Level, Context>();
            else
                return false;
        }
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context& partial) const
    {
        if constexpr (!std::is_same_v<Tag, equal_tag>)
        {
            (void)partial;
            return std::nullopt;
        }
        else
        {
            if constexpr (is_column_ref<Left>::value)
            {
                if constexpr (same_member_v<Left::member, Column>)
                {
                    if (auto value = operand_constraint_<Column, Level>(right, partial); value.has_value())
                        return value;
                }
            }
            if constexpr (is_column_ref<Right>::value)
            {
                if constexpr (same_member_v<Right::member, Column>)
                {
                    if (auto value = operand_constraint_<Column, Level>(left, partial); value.has_value())
                        return value;
                }
            }
            return std::nullopt;
        }
    }
};
// MARK: logical expressions
template <typename Left, typename Right>
struct and_expr final
{
    Left left;
    Right right;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        return left.matches(context) && right.matches(context);
    }
    template <typename... Rows>
    bool matches_join(const row_context<Rows...>& context) const
    {
        return left.matches_join(context) && right.matches_join(context);
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        return Left::template provides_equality_for<Column, Level, Context>() ||
               Right::template provides_equality_for<Column, Level, Context>();
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context& partial) const
    {
        if (auto value = left.template constraint<Column, Level>(partial); value.has_value())
            return value;
        return right.template constraint<Column, Level>(partial);
    }
};
template <typename Left, typename Right>
struct or_expr final
{
    Left left;
    Right right;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        return left.matches(context) || right.matches(context);
    }
    template <typename... Rows>
    bool matches_join(const row_context<Rows...>& context) const
    {
        return left.matches_join(context) || right.matches_join(context);
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        return false;
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context&) const
    {
        return std::nullopt;
    }
};
template <typename Inner>
struct not_expr final
{
    Inner inner;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        return !inner.matches(context);
    }
    template <typename... Rows>
    bool matches_join(const row_context<Rows...>& context) const
    {
        return !inner.matches_join(context);
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        return false;
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context&) const
    {
        return std::nullopt;
    }
};
// The escape hatch: any C++ predicate over the rows.
template <typename Callback>
struct pred_expr final
{
    Callback callback;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        using binding = callback_binding<Callback, Rows...>;
        static_assert(
            binding::valid,
            "unennhexium::db: the predicate cannot be called with the selected rows"
        );
        if constexpr (binding::all_rows)
        {
            return static_cast<bool>(std::apply(
                [this](auto*... rows)
                {
                    return callback(row_or_default(rows)...);
                },
                context.rows
            ));
        }
        else if constexpr (binding::single_row)
        {
            return static_cast<bool>(callback(context.template get<binding::single_index>()));
        }
        else
        {
            return static_cast<bool>(callback(context));
        }
    }
    template <typename... Rows>
    bool matches_join(const row_context<Rows...>& context) const
    {
        // A predicate cannot tell which rows it uses, so any missing row (outer join) makes the
        // ON condition count as satisfied; otherwise null-extended rows would be filtered out.
        bool any_missing = false;
        std::apply(
            [&any_missing](auto*... rows)
            {
                any_missing = ((rows == nullptr) || ...);
            },
            context.rows
        );
        if (any_missing)
            return true;
        return matches(context);
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        return false;
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context&) const
    {
        return std::nullopt;
    }
};
// MARK: BETWEEN / IN / IS MISSING
template <typename Operand, typename Low, typename High>
struct between_expr final
{
    Operand operand;
    Low low;
    High high;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        const auto& value = value_of(operand, context);
        return compare_values_(greater_equal_tag{}, value, value_of(low, context)) &&
               compare_values_(less_equal_tag{}, value, value_of(high, context));
    }
    template <typename... Rows>
    bool matches_join(const row_context<Rows...>& context) const
    {
        if (operand_missing_(operand, context))
            return true;
        return matches(context);
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        return false;
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context&) const
    {
        return std::nullopt;
    }
};
template <typename Operand, typename Value>
struct in_expr final
{
    Operand operand;
    std::vector<Value> values;
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        const auto& value = value_of(operand, context);
        for (const Value& item : values)
            if (values_equal_(value, item))
                return true;
        return false;
    }
    template <typename... Rows>
    bool matches_join(const row_context<Rows...>& context) const
    {
        if (operand_missing_(operand, context))
            return true;
        return matches(context);
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        return false;
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context&) const
    {
        return std::nullopt;
    }
};
// True when the row that owns the column is missing (the outer-join side did not match).
template <auto Member>
struct missing_expr final
{
    template <typename... Rows>
    bool matches(const row_context<Rows...>& context) const
    {
        constexpr size_t level = row_index_of_v<member_row_type_t<decltype(Member)>, Rows...>;
        return std::get<level>(context.rows) == nullptr;
    }
    template <typename... Rows>
    bool matches_join(const row_context<Rows...>& context) const
    {
        // A predicate cannot tell which rows it uses, so any missing row (outer join) makes the
        // ON condition count as satisfied; otherwise null-extended rows would be filtered out.
        bool any_missing = false;
        std::apply(
            [&any_missing](auto*... rows)
            {
                any_missing = ((rows == nullptr) || ...);
            },
            context.rows
        );
        if (any_missing)
            return true;
        return matches(context);
    }
    template <auto Column, size_t Level, typename Context>
    static constexpr bool provides_equality_for() noexcept
    {
        return false;
    }
    template <auto Column, size_t Level, typename Context>
    std::optional<column_value_of<Column>> constraint(const Context&) const
    {
        return std::nullopt;
    }
};
// MARK: expression traits
template <typename T>
struct is_column_ref : std::false_type {};
template <auto Member>
struct is_column_ref<column_ref<Member>> final : std::true_type {};
template <typename T>
struct is_literal_expr : std::false_type {};
template <typename Value>
struct is_literal_expr<literal_expr<Value>> final : std::true_type {};
template <typename T>
struct is_value_expression final : std::false_type {};
template <typename Tag, typename Left, typename Right>
struct is_value_expression<binary_value_expr<Tag, Left, Right>> final : std::true_type {};
template <typename Tag, typename Inner>
struct is_value_expression<unary_value_expr<Tag, Inner>> final : std::true_type {};
template <typename T>
struct is_expression final : std::false_type {};
template <typename Tag, typename Left, typename Right>
struct is_expression<compare_expr<Tag, Left, Right>> final : std::true_type {};
template <typename Left, typename Right>
struct is_expression<and_expr<Left, Right>> final : std::true_type {};
template <typename Left, typename Right>
struct is_expression<or_expr<Left, Right>> final : std::true_type {};
template <typename Inner>
struct is_expression<not_expr<Inner>> final : std::true_type {};
template <typename Callback>
struct is_expression<pred_expr<Callback>> final : std::true_type {};
template <typename Operand, typename Low, typename High>
struct is_expression<between_expr<Operand, Low, High>> final : std::true_type {};
template <typename Operand, typename Value>
struct is_expression<in_expr<Operand, Value>> final : std::true_type {};
template <auto Member>
struct is_expression<missing_expr<Member>> final : std::true_type {};
template <typename T>
inline constexpr bool is_expression_v = is_expression<std::decay_t<T>>::value;
template <typename T>
inline constexpr bool is_column_ref_v = is_column_ref<std::decay_t<T>>::value;
template <typename T>
inline constexpr bool is_value_expression_v = is_value_expression<std::decay_t<T>>::value;
template <typename T>
inline constexpr bool is_operand_v =
    is_column_ref_v<T> ||
    is_literal_expr<std::decay_t<T>>::value ||
    is_value_expression_v<T>;
template <typename T>
struct operand_of final
{
    using type = std::conditional_t<
        is_value_expression_v<T>,
        std::decay_t<T>,
        literal_expr<std::decay_t<T>>
    >;
};
template <auto Member>
struct operand_of<column_ref<Member>> final
{
    using type = column_ref<Member>;
};
template <typename Value>
struct operand_of<literal_expr<Value>> final
{
    using type = literal_expr<Value>;
};
template <typename Tag, typename Left, typename Right>
struct operand_of<binary_value_expr<Tag, Left, Right>> final
{
    using type = binary_value_expr<Tag, Left, Right>;
};
template <typename Tag, typename Inner>
struct operand_of<unary_value_expr<Tag, Inner>> final
{
    using type = unary_value_expr<Tag, Inner>;
};
template <typename T>
using operand_of_t = typename operand_of<std::decay_t<T>>::type;
template <typename T>
auto make_operand(T&& value)
{
    if constexpr (is_operand_v<T>)
        return std::decay_t<T>{ std::forward<T>(value) };
    else
        return literal_expr<std::decay_t<T>>{ std::forward<T>(value) };
}
// Which tables/columns the expression references, and whether the callbacks fit.
template <typename Expression, typename RowList>
struct expression_valid;
template <auto Member, typename... Rows>
struct expression_valid<column_ref<Member>, type_list<Rows...>> final :
    std::bool_constant<(row_index_of_v<member_row_type_t<decltype(Member)>, Rows...> < sizeof...(Rows))> {};
template <typename Value, typename... Rows>
struct expression_valid<literal_expr<Value>, type_list<Rows...>> final : std::true_type {};
template <typename Tag, typename Left, typename Right, typename... Rows>
struct expression_valid<compare_expr<Tag, Left, Right>, type_list<Rows...>> final :
    std::bool_constant<
        expression_valid<Left, type_list<Rows...>>::value &&
        expression_valid<Right, type_list<Rows...>>::value> {};
template <typename Left, typename Right, typename... Rows>
struct expression_valid<and_expr<Left, Right>, type_list<Rows...>> final :
    std::bool_constant<
        expression_valid<Left, type_list<Rows...>>::value &&
        expression_valid<Right, type_list<Rows...>>::value> {};
template <typename Left, typename Right, typename... Rows>
struct expression_valid<or_expr<Left, Right>, type_list<Rows...>> final :
    std::bool_constant<
        expression_valid<Left, type_list<Rows...>>::value &&
        expression_valid<Right, type_list<Rows...>>::value> {};
template <typename Inner, typename... Rows>
struct expression_valid<not_expr<Inner>, type_list<Rows...>> final :
    std::bool_constant<expression_valid<Inner, type_list<Rows...>>::value> {};
template <typename Callback, typename... Rows>
struct expression_valid<pred_expr<Callback>, type_list<Rows...>> final :
    std::bool_constant<callback_binding<Callback, Rows...>::valid> {};
template <typename Operand, typename Low, typename High, typename... Rows>
struct expression_valid<between_expr<Operand, Low, High>, type_list<Rows...>> final :
    std::bool_constant<
        expression_valid<Operand, type_list<Rows...>>::value &&
        expression_valid<Low, type_list<Rows...>>::value &&
        expression_valid<High, type_list<Rows...>>::value> {};
template <typename Operand, typename Value, typename... Rows>
struct expression_valid<in_expr<Operand, Value>, type_list<Rows...>> final :
    std::bool_constant<expression_valid<Operand, type_list<Rows...>>::value> {};
template <typename Tag, typename Left, typename Right, typename... Rows>
struct expression_valid<binary_value_expr<Tag, Left, Right>, type_list<Rows...>> final :
    std::bool_constant<
        expression_valid<Left, type_list<Rows...>>::value &&
        expression_valid<Right, type_list<Rows...>>::value> {};
template <typename Tag, typename Inner, typename... Rows>
struct expression_valid<unary_value_expr<Tag, Inner>, type_list<Rows...>> final :
    std::bool_constant<expression_valid<Inner, type_list<Rows...>>::value> {};
template <auto Member, typename... Rows>
struct expression_valid<missing_expr<Member>, type_list<Rows...>> final :
    std::bool_constant<expression_valid<column_ref<Member>, type_list<Rows...>>::value> {};
template <typename Expression, typename RowList>
inline constexpr bool expression_valid_v = expression_valid<Expression, RowList>::value;
// MARK: operators / helpers
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator+(Left&& left, Right&& right)
{
    return binary_value_expr<add_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator-(Left&& left, Right&& right)
{
    return binary_value_expr<subtract_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator*(Left&& left, Right&& right)
{
    return binary_value_expr<multiply_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator/(Left&& left, Right&& right)
{
    return binary_value_expr<divide_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator%(Left&& left, Right&& right)
{
    return binary_value_expr<modulo_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator&(Left&& left, Right&& right)
{
    return binary_value_expr<bit_and_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator|(Left&& left, Right&& right)
{
    return binary_value_expr<bit_or_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator^(Left&& left, Right&& right)
{
    return binary_value_expr<bit_xor_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator<<(Left&& left, Right&& right)
{
    return binary_value_expr<shift_left_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator>>(Left&& left, Right&& right)
{
    return binary_value_expr<shift_right_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Inner>
requires (is_operand_v<Inner>)
auto operator-(Inner&& inner)
{
    return unary_value_expr<negate_tag, operand_of_t<Inner>>{ make_operand(std::forward<Inner>(inner)) };
}
template <typename Inner>
requires (is_operand_v<Inner>)
auto operator~(Inner&& inner)
{
    return unary_value_expr<complement_tag, operand_of_t<Inner>>{ make_operand(std::forward<Inner>(inner)) };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator==(Left&& left, Right&& right)
{
    return compare_expr<equal_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator!=(Left&& left, Right&& right)
{
    return compare_expr<not_equal_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator<(Left&& left, Right&& right)
{
    return compare_expr<less_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator<=(Left&& left, Right&& right)
{
    return compare_expr<less_equal_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator>(Left&& left, Right&& right)
{
    return compare_expr<greater_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_operand_v<Left> || is_operand_v<Right>)
auto operator>=(Left&& left, Right&& right)
{
    return compare_expr<greater_equal_tag, operand_of_t<Left>, operand_of_t<Right>>{
        make_operand(std::forward<Left>(left)),
        make_operand(std::forward<Right>(right))
    };
}
template <typename Left, typename Right>
requires (is_expression_v<Left> && is_expression_v<Right>)
auto operator&&(Left&& left, Right&& right)
{
    return and_expr<std::decay_t<Left>, std::decay_t<Right>>{
        std::forward<Left>(left),
        std::forward<Right>(right)
    };
}
template <typename Left, typename Right>
requires (is_expression_v<Left> && is_expression_v<Right>)
auto operator||(Left&& left, Right&& right)
{
    return or_expr<std::decay_t<Left>, std::decay_t<Right>>{
        std::forward<Left>(left),
        std::forward<Right>(right)
    };
}
template <typename Inner>
requires (is_expression_v<Inner>)
auto operator!(Inner&& inner)
{
    return not_expr<std::decay_t<Inner>>{ std::forward<Inner>(inner) };
}
// Named versions of the logical operators.
template <typename Left, typename Right>
requires (is_expression_v<Left> && is_expression_v<Right>)
auto andy(Left&& left, Right&& right)
{
    return and_expr<std::decay_t<Left>, std::decay_t<Right>>{
        std::forward<Left>(left),
        std::forward<Right>(right)
    };
}
template <typename Left, typename Right>
requires (is_expression_v<Left> && is_expression_v<Right>)
auto ory(Left&& left, Right&& right)
{
    return or_expr<std::decay_t<Left>, std::decay_t<Right>>{
        std::forward<Left>(left),
        std::forward<Right>(right)
    };
}
template <typename Inner>
requires (is_expression_v<Inner>)
auto noty(Inner&& inner)
{
    return not_expr<std::decay_t<Inner>>{ std::forward<Inner>(inner) };
}
// Escape hatch: any C++ predicate over the rows.
template <typename Callback>
auto pred(Callback&& callback)
{
    return pred_expr<std::decay_t<Callback>>{ std::forward<Callback>(callback) };
}
template <typename Column, typename Low, typename High>
requires (is_operand_v<Column>)
auto between(Column column, Low&& low, High&& high)
{
    return between_expr<operand_of_t<Column>, operand_of_t<Low>, operand_of_t<High>>{
        make_operand(std::forward<Column>(column)),
        make_operand(std::forward<Low>(low)),
        make_operand(std::forward<High>(high))
    };
}
template <typename Column, typename T>
requires (is_operand_v<Column>)
auto in(Column column, std::initializer_list<T> values)
{
    using value_type = std::decay_t<T>;
    return in_expr<operand_of_t<Column>, value_type>{
        make_operand(std::forward<Column>(column)),
        std::vector<value_type>(values)
    };
}
template <typename Column, typename First, typename... Rest>
requires (is_operand_v<Column>)
auto in(Column column, First&& first, Rest&&... rest)
{
    using value_type = std::decay_t<First>;
    static_assert(
        (std::is_convertible_v<Rest, value_type> && ...),
        "unennhexium::db: every IN value must be convertible to the first one"
    );
    return in_expr<operand_of_t<Column>, value_type>{
        make_operand(std::forward<Column>(column)),
        std::vector<value_type>{ std::forward<First>(first), std::forward<Rest>(rest)... }
    };
}
template <auto Member>
auto missing(column_ref<Member>)
{
    return missing_expr<Member>{};
}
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
struct empty_key final {};
template <>
struct group_by_key_of<no_group_by> final
{
    using type = empty_key;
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
// MARK: grouped columns
template <auto Member, auto... Columns>
inline constexpr bool member_in_list_v = (same_member_v<Member, Columns> || ...);
template <auto Member, typename List>
struct member_in_list;
template <auto Member, auto... Columns>
struct member_in_list<Member, auto_list<Columns...>> final :
    std::bool_constant<member_in_list_v<Member, Columns...>> {};
template <typename List, auto... Members>
struct all_in_list;
template <typename List>
struct all_in_list<List> final : std::true_type {};
template <typename List, auto Member, auto... Members>
struct all_in_list<List, Member, Members...> final :
    std::bool_constant<
        member_in_list<Member, List>::value &&
        all_in_list<List, Members...>::value> {};
template <typename GroupBy, auto... Columns>
struct group_contains final : std::false_type {};
template <auto... GroupColumns, auto... Columns>
struct group_contains<group_by_expression<GroupColumns...>, Columns...> final :
    std::bool_constant<(member_in_list_v<Columns, GroupColumns...> && ...)> {};
// MARK: index planning
template <typename Expression, auto Column, size_t Level, typename Context>
inline constexpr bool provides_equality_v =
    Expression::template provides_equality_for<Column, Level, Context>();
// Which (index, prefix length) pairs the query can use at Level. Only these get instantiated,
// which keeps the compile time of large queries down.
template <typename Table, size_t Level, typename Context, typename ExprList>
struct index_plan;
template <typename Table, size_t Level, typename Context, typename... Expressions>
struct index_plan<Table, Level, Context, type_list<Expressions...>> final
{
    static constexpr size_t index_count = Table::index_count;
    template <auto Column>
    static constexpr bool constrained = (provides_equality_v<Expressions, Column, Level, Context> || ...);
    template <size_t IndexIndex, size_t... Positions>
    static constexpr size_t available_prefix_impl(std::index_sequence<Positions...>)
    {
        using index_decl = typename Table::template index_decl_at<IndexIndex>;
        constexpr bool flags[] { constrained<std::get<Positions>(index_decl::members)>..., false };
        size_t count = 0;
        for (size_t position = 0; position < index_decl::column_count; ++position)
        {
            if (!flags[position])
                break;
            ++count;
        }
        return count;
    }
    template <size_t IndexIndex>
    static constexpr size_t available_prefix()
    {
        using index_decl = typename Table::template index_decl_at<IndexIndex>;
        return available_prefix_impl<IndexIndex>(std::make_index_sequence<index_decl::column_count>{});
    }
    static constexpr std::array<size_t, index_count> prefix_lengths = []
    {
        std::array<size_t, index_count> result {};
        [&]<size_t... Indices>(std::index_sequence<Indices...>)
        {
            ((result[Indices] = available_prefix<Indices>()), ...);
        }(std::make_index_sequence<index_count>{});
        return result;
    }();
    static constexpr size_t max_prefix = []
    {
        size_t result = 0;
        for (size_t length : prefix_lengths)
            result = std::max(result, length);
        return result;
    }();
    static constexpr size_t candidate_count = []
    {
        size_t result = 0;
        for (size_t length : prefix_lengths)
            result += length;
        return result;
    }();
    static constexpr std::array<size_t, candidate_count> candidate_index = []
    {
        std::array<size_t, candidate_count> result {};
        size_t position = 0;
        for (size_t length = max_prefix; length >= 1; --length)
            for (size_t index = 0; index < index_count; ++index)
                if (prefix_lengths[index] >= length)
                    result[position++] = index;
        return result;
    }();
    static constexpr std::array<size_t, candidate_count> candidate_length = []
    {
        std::array<size_t, candidate_count> result {};
        size_t position = 0;
        for (size_t length = max_prefix; length >= 1; --length)
            for (size_t index = 0; index < index_count; ++index)
                if (prefix_lengths[index] >= length)
                    result[position++] = length;
        return result;
    }();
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
    // WHERE: only one per query; an expression over the selected columns.
    template <typename Expression>
    requires (std::is_same_v<Where, no_where> && is_expression_v<Expression>)
    auto where(Expression&& expression) const
    {
        using expression_type = std::decay_t<Expression>;
        static_assert(
            expression_valid_v<expression_type, row_types>,
            "unennhexium::db::select::where: the expression references a column that is not part of the query"
        );
        return replace_where_(expression_type{ std::forward<Expression>(expression) });
    }
    // ON: an expression over the selected columns; may be chained (AND).
    template <typename Expression>
    requires (
        is_expression_v<Expression> &&
        (table_count > 1) &&
        std::is_same_v<GroupBy, no_group_by> &&
        std::is_same_v<Having, no_having> &&
        std::is_same_v<OrderBy, no_order_by> &&
        (!std::is_same_v<kind_at<table_count - 1>, cross>)
    )
    auto on(Expression&& expression) const
    {
        using expression_type = std::decay_t<Expression>;
        static_assert(
            expression_valid_v<expression_type, row_types>,
            "unennhexium::db::select::on: the expression references a column that is not part of the query"
        );
        return with_on_(expression_type{ std::forward<Expression>(expression) });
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
        if constexpr (!std::is_same_v<GroupBy, no_group_by>)
        {
            static_assert(
                group_contains<GroupBy, Columns...>::value,
                "unennhexium::db::select::order_by: a grouped query may only order by group_by columns"
            );
        }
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
        std::is_same_v<GroupBy, no_group_by> &&
        std::is_same_v<Having, no_having> &&
        std::is_same_v<OrderBy, no_order_by> &&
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
        {
            assert(projection_is_grouped_() && "group_by: every selected column must be one of the group_by columns");
            results = flatten_groups_(results);
        }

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
        // Join first (ON conditions decide the matches), then filter with WHERE.
        const std::vector<context_type> joined = collect_joined_();
        std::vector<context_type> results;
        results.reserve(joined.size());
        for (const context_type& context : joined)
            if (matches_where_(context))
                results.push_back(context);
        emit_right_extensions_(joined, results);
        return results;
    }
    std::vector<context_type> collect_joined_() const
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
    bool matches_where_(const context_type& context) const
    {
        if constexpr (!std::is_same_v<Where, no_where>)
            return m_where.matches(context);
        else
            return true;
    }
    bool matches_joins_(const context_type& context) const
    {
        return std::apply(
            [&context](const auto&... ons)
            {
                return (ons.matches_join(context) && ...);
            },
            m_ons
        );
    }
    // A right/full join also emits rows of the last table that matched nothing on the left.
    void emit_right_extensions_(const std::vector<context_type>& joined, std::vector<context_type>& results) const
    {
        if constexpr (right_extended)
        {
            constexpr size_t last = table_count - 1;
            using last_table_type = std::tuple_element_t<last, std::tuple<Tables...>>;
            using last_row_type = typename last_table_type::row_type;

            std::set<last_row_type*, std::less<>> seen;
            for (const context_type& context : joined)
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
                if (matches_joins_(context) && matches_where_(context))
                    results.push_back(context);
            }
        }
    }
    template <size_t Level, typename Visit>
    bool enumerate_(context_type& context, Visit& visit) const
    {
        if constexpr (Level == sizeof...(Tables))
        {
            // WHERE is applied after the join, so it must not decide whether the join matched.
            if (!matches_joins_(context))
                return false;
            visit(context);
            return true;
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
    // MARK: index selection (only the candidate (index, prefix length) pairs get instantiated)
    template <size_t Level, typename Visit>
    bool try_index_(const context_type& partial, Visit& visit) const
    {
        using table_type = std::tuple_element_t<Level, std::tuple<Tables...>>;
        using plan = index_plan<table_type, Level, context_type, type_list<Where, OnTypes...>>;
        bool used = false;
        [&]<size_t... Indices>(std::index_sequence<Indices...>)
        {
            (try_candidate_<Level, plan::candidate_index[Indices], plan::candidate_length[Indices]>(partial, used, visit), ...);
        }(std::make_index_sequence<plan::candidate_count>{});
        return used;
    }
    template <size_t Level, size_t IndexIndex, size_t Length, typename Visit>
    void try_candidate_(const context_type& partial, bool& used, Visit& visit) const
    {
        if (used)
            return;
        using table_type = std::tuple_element_t<Level, std::tuple<Tables...>>;
        using index_decl = typename table_type::template index_decl_at<IndexIndex>;
        auto key = build_prefix_key_<Level, index_decl, Length>(partial);
        if (!key.has_value())
            return;
        used = true;
        std::get<Level>(m_tables)->template for_each_index_prefix<IndexIndex, Length>(*key, visit);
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
    // Equality constraints come from the WHERE expression and from the ON expressions.
    template <auto Column, size_t Level>
    std::optional<column_value_of<Column>> find_constraint_(const context_type& partial) const
    {
        if constexpr (!std::is_same_v<Where, no_where>)
        {
            if (auto value = m_where.template constraint<Column, Level>(partial); value.has_value())
                return value;
        }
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
    template <typename Member, auto GroupMember>
    static bool member_equal_(const Member& member)
    {
        if constexpr (std::is_same_v<Member, decltype(GroupMember)>)
            return member == GroupMember;
        else
            return false;
    }
    template <typename Member, size_t... Indices>
    static bool is_group_member_impl_(const Member& member, std::index_sequence<Indices...>)
    {
        return (member_equal_<Member, std::get<Indices>(GroupBy::members)>(member) || ...);
    }
    template <typename Member>
    static bool is_group_member_(const Member& member)
    {
        return is_group_member_impl_(member, std::make_index_sequence<GroupBy::column_count>{});
    }
    bool projection_is_grouped_() const
    {
        bool result = true;
        std::apply(
            [&result](const auto&... members)
            {
                result = (is_group_member_(members) && ...);
            },
            m_columns
        );
        return result;
    }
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
                                return static_cast<bool>(m_having(*keys..., std::span{ rows }...));
                            },
                            table_rows
                        );
                    },
                    group.key
                );
                if (!accepted)
                    continue;
            }
            // GROUP BY yields one row per group; the projection only contains group columns.
            results.push_back(group.rows.front());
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
        return static_cast<bool>(m_order_by.callback(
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
using ::unennhexium_internal_db::col;
using ::unennhexium_internal_db::pred;
using ::unennhexium_internal_db::between;
using ::unennhexium_internal_db::in;
using ::unennhexium_internal_db::missing;
using ::unennhexium_internal_db::andy;
using ::unennhexium_internal_db::ory;
using ::unennhexium_internal_db::noty;
}

#endif
