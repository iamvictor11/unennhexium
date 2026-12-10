// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_REMOVE_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_REMOVE_HXX
#include "./unennhexium_db_select.hxx"
#include <cstddef>
#include <memory>
#include <set>
#include <utility>

namespace unennhexium_internal_db
{
// DELETE FROM table [WHERE ...], optionally with joins; only rows of the first table are removed.
// The joins/where machinery is the same as select's (join/on/where are forwarded to an inner select).
template <typename SelectType>
class remove_impl final
{
public:
    using select_type = SelectType;
    using table_type = typename select_type::first_table_type;
    using row_type = typename table_type::row_type;
private:
    select_type m_select;
public:
    explicit remove_impl(select_type select) :
        m_select{ std::move(select) } {}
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
        return remove_impl<std::decay_t<decltype(next)>>{ std::move(next) };
    }
    template <auto... Columns>
    requires (sizeof...(Columns) >= 2 && (sizeof...(Columns) % 2 == 0))
    auto on() const
    {
        auto next = m_select.template on<Columns...>();
        return remove_impl<std::decay_t<decltype(next)>>{ std::move(next) };
    }
    template <auto... Columns, typename Callback>
    requires (sizeof...(Columns) > 0)
    auto on(Callback&& callback) const
    {
        auto next = m_select.template on<Columns...>(std::forward<Callback>(callback));
        return remove_impl<std::decay_t<decltype(next)>>{ std::move(next) };
    }
    // DELETE FROM table WHERE ...; returns the number of removed rows.
    template <typename Callback>
    size_t where(Callback&& callback) const
    {
        auto query = m_select.where(std::forward<Callback>(callback));
        return execute_(query);
    }
    // DELETE FROM table
    size_t where(star) const
    {
        return execute_(m_select);
    }
private:
    template <typename QueryType>
    static size_t execute_(const QueryType& query)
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
            table.erase_row_(*row);
        return targets.size();
    }
};
class remove final
{
    remove() = delete;
public:
    template <typename Table>
    requires (is_table_v<Table>)
    static auto from(Table& table)
    {
        auto query = select::from(table);
        return remove_impl<std::decay_t<decltype(query)>>{ std::move(query) };
    }
};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::remove;
}

#endif
