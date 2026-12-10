
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_TABLE_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_TABLE_HXX
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <tuple>
#include <utility>
#include <vector>

namespace unennhexium_internal_db
{
// MARK: column
template <typename T>
struct member_pointer_traits;
template <typename RowType, typename MemberType>
struct member_pointer_traits<MemberType RowType::*>
{
    using row_type = RowType;
    using type = MemberType;
};
using flags = uint64_t;
inline constexpr flags primary_key { 1 << 0 };
inline constexpr flags secondary_key { 1 << 1 };
inline constexpr flags unique_key { 1 << 2 };
inline constexpr flags composite_key { 1 << 3 };
template <auto Member, flags Flags = 0>
struct column final
{
    using traits = member_pointer_traits<decltype(Member)>;
    using row_type = typename traits::row_type;
    using type = typename traits::type;
    static constexpr auto member { Member };
    static constexpr auto flags { Flags };
};
// MARK: schema
template <typename... Columns>
struct schema final
{
    static_assert(sizeof...(Columns) > 0);
    using first_column = std::tuple_element_t<0, std::tuple<Columns...>>;
    using row_type = typename first_column::row_type;
    static_assert((std::is_same_v<row_type, typename Columns::row_type> && ...));
    using row_tuple = std::tuple<Columns...>;
    static constexpr size_t column_count = sizeof...(Columns);
};
template <typename T>
struct is_schema : std::false_type {};
template <typename... Columns>
struct is_schema<schema<Columns...>> : std::true_type {};
template <typename T>
inline constexpr bool is_schema_v = is_schema<T>::value;
// MARK: table
template <typename Schema>
requires (is_schema_v<Schema>)
class table final
{
    template <typename TableSchema, typename... Members>
    requires (
        is_schema_v<TableSchema> &&
        (std::is_member_object_pointer_v<Members> && ...) &&
        (std::is_same_v<typename member_pointer_traits<Members>::row_type, typename TableSchema::row_type> && ...)
    )
    friend class insert_impl;
    template <typename Where, typename Group, typename Having, typename Order, typename TableSchema, typename... Members>
    requires (
        is_schema_v<TableSchema> &&
        (std::is_member_object_pointer_v<Members> && ...) &&
        (std::is_same_v<typename member_pointer_traits<Members>::row_type, typename TableSchema::row_type> && ...)
    )
    friend class select_impl;
public:
    using schema_type = Schema;
    using row_type = typename schema_type::row_type;
    using row_tuple = typename schema_type::row_tuple;
    static constexpr size_t column_count = schema_type::column_count;
private:
    std::vector<row_type> m_rows;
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
    const std::vector<row_type>& rows() const noexcept
    {
        return m_rows;
    }
};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::primary_key;
using ::unennhexium_internal_db::secondary_key;
using ::unennhexium_internal_db::column;
using ::unennhexium_internal_db::schema;
using ::unennhexium_internal_db::table;
}

#endif
