// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_UPDATE_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_UPDATE_HXX
#include "./unennhexium_db_select.hxx"
#include <concepts>
#include <cstddef>
#include <memory>
#include <set>
#include <tuple>
#include <type_traits>
#include <utility>

namespace unennhexium_internal_db
{
// UPDATE table SET ... [WHERE ...], optionally with joins; only rows of the first table are updated.
template <typename SelectType>
class update_from final
{
public:
    using select_type = SelectType;
private:
    select_type m_select;
public:
    explicit update_from(select_type select) :
        m_select{ std::move(select) } {}
public:
    // UPDATE table SET col = value, ...
    template <auto... Columns, typename... Values>
    requires (
        sizeof...(Columns) > 0 &&
        (sizeof...(Values) == sizeof...(Columns)) &&
        (std::convertible_to<Values, column_value_of<Columns>> && ...)
    )
    auto set(Values... values) const
    {
        using values_type = std::tuple<column_value_of<Columns>...>;
        return update_set<SelectType, values_type, Columns...>{
            m_select,
            values_type{ static_cast<column_value_of<Columns>>(std::forward<Values>(values))... }
        };
    }
};
template <typename SelectType, typename ValuesTuple, auto... Columns>
class update_set final
{
public:
    using select_type = SelectType;
    using table_type = typename select_type::first_table_type;
    using row_type = typename table_type::row_type;
    static constexpr size_t assignment_count = sizeof...(Columns);
    inline static constexpr auto members { std::make_tuple(Columns...) };
private:
    select_type m_select;
    ValuesTuple m_values;
public:
    update_set(select_type select, ValuesTuple values) :
        m_select{ std::move(select) }, m_values{ std::move(values) } {}
public:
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
        (is_join_argument_v<OtherTable, Arguments> && ...)
    )
    auto join(Kind, OtherTable& other, Arguments... arguments) const
    {
        auto next = m_select.join(Kind{}, other, std::forward<Arguments>(arguments)...);
        return update_set<std::decay_t<decltype(next)>, ValuesTuple, Columns...>{
            std::move(next),
            m_values
        };
    }
    template <auto... OnColumns>
    requires (sizeof...(OnColumns) >= 2 && (sizeof...(OnColumns) % 2 == 0))
    auto on() const
    {
        auto next = m_select.template on<OnColumns...>();
        return update_set<std::decay_t<decltype(next)>, ValuesTuple, Columns...>{
            std::move(next),
            m_values
        };
    }
    template <auto... OnColumns, typename Callback>
    requires (sizeof...(OnColumns) > 0)
    auto on(Callback&& callback) const
    {
        auto next = m_select.template on<OnColumns...>(std::forward<Callback>(callback));
        return update_set<std::decay_t<decltype(next)>, ValuesTuple, Columns...>{
            std::move(next),
            m_values
        };
    }
    // UPDATE table SET ... WHERE ...; returns the number of updated rows.
    template <typename Callback>
    size_t where(Callback&& callback) const
    {
        auto query = m_select.where(std::forward<Callback>(callback));
        return execute_(query);
    }
    // UPDATE table SET ... (every row)
    size_t where(star) const
    {
        return execute_(m_select);
    }
private:
    template <typename QueryType>
    size_t execute_(const QueryType& query) const
    {
        table_type& table = query.first_table();
        std::set<row_type*, std::less<>> targets;
        query.for_each_result(
            [&targets](const auto& context)
            {
                row_type* row = std::get<0>(context.rows);
                if (row != nullptr)
                    targets.insert(row);
            }
        );
        for (row_type* row : targets)
        {
            // Indexes key on column values, so take the row out before mutating it and put it back
            // afterwards (this also handles updates that change indexed columns).
            table.unindex_row_(*row);
            try
            {
                apply_(*row, std::make_index_sequence<assignment_count>{});
            }
            catch (...)
            {
                table.index_row_(*row);
                throw;
            }
            table.index_row_(*row);
        }
        return targets.size();
    }
    template <size_t... Indices>
    void apply_(row_type& row, std::index_sequence<Indices...>) const
    {
        ((row.*std::get<Indices>(members) = std::get<Indices>(m_values)), ...);
    }
};
class update final
{
    update() = delete;
public:
    template <typename Table>
    requires (is_table_v<Table>)
    static auto from(Table& table)
    {
        auto query = select::from(table);
        return update_from<std::decay_t<decltype(query)>>{ std::move(query) };
    }
};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::update;
}

#endif
