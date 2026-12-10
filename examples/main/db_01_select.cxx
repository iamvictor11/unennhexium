#include "kua.hxx"
#include "unennhexium/db/unennhexium_database.hxx"
#include "unennhexium/unennhexium_fixed_string.hxx"
#include <array>
#include <cstdint>
#include <span>

namespace udb = unennhexium::db;

template <size_t N>
using varchar = unennhexium::fixed_string<N>;
enum class Department : uint8_t
{
    Code = 0,
    Art,
    Music
};
enum class Level : uint8_t
{
    Junior = 0,
    Middle,
    Senior
};
struct User final
{
    uint64_t id;
    varchar<32> name;
    uint64_t age;
    Department department;
    Level level;
    int32_t score;
};
struct Order final
{
    uint64_t id;
    uint64_t user_id;
    uint64_t item_id;
    int32_t amount;
};
struct Item final
{
    uint64_t id;
    varchar<32> name;
    int32_t price;
};

using UserSchema = udb::schema<
    udb::column<&User::id, udb::primary_key>,
    udb::column<&User::name>,
    udb::column<&User::age>,
    udb::column<&User::department>,
    udb::column<&User::level>,
    udb::column<&User::score>
>;
using OrderSchema = udb::schema<
    udb::column<&Order::id, udb::primary_key>,
    udb::column<&Order::user_id>,
    udb::column<&Order::item_id>,
    udb::column<&Order::amount>
>;
using ItemSchema = udb::schema<
    udb::column<&Item::id, udb::primary_key>,
    udb::column<&Item::name>,
    udb::column<&Item::price>
>;

// Indexes are declared separately (member pointers; column order is key order) and bound to the
// table; the primary key index is automatic.
using UserTable = udb::table<
    UserSchema,
    udb::index<&User::name>,
    udb::index<&User::level, &User::department>
>;
using OrderTable = udb::table<OrderSchema, udb::index<&Order::user_id>>;
using ItemTable = udb::table<ItemSchema, udb::index<&Item::name>>;

// Projection target: select only yields views, so fields are udb::cell<T>; a column not matched by
// an outer join is empty (udb::null).
struct UserRow final
{
    udb::cell<uint64_t> id;
    udb::cell<varchar<32>> name;
    udb::cell<uint64_t> age;
    udb::cell<Department> department;
    udb::cell<Level> level;
    udb::cell<int32_t> score;
};
struct UserScoreRow final
{
    udb::cell<varchar<32>> name;
    udb::cell<int32_t> score;
};
struct LevelGroupRow final
{
    udb::cell<Level> level;
};
struct LevelDepartmentGroupRow final
{
    udb::cell<Level> level;
    udb::cell<Department> department;
};
struct UserOrderRow final
{
    udb::cell<varchar<32>> name;
    udb::cell<int32_t> amount;
};
struct AmountNameRow final
{
    udb::cell<int32_t> amount;
    udb::cell<varchar<32>> name;
};
struct UserOrderItemRow final
{
    udb::cell<varchar<32>> user;
    udb::cell<int32_t> amount;
    udb::cell<varchar<32>> item;
};

const char* string_Department(Department department)
{
    switch (department)
    {
    case Department::Code:  return "Code";
    case Department::Art:   return "Art";
    case Department::Music: return "Music";
    default: return "Unknown";
    }
}
const char* string_Level(Level level)
{
    switch (level)
    {
    case Level::Junior: return "Junior";
    case Level::Middle: return "Middle";
    case Level::Senior: return "Senior";
    default: return "Unknown";
    }
}
void print_Text(const udb::cell<varchar<32>>& text)
{
    std::cout << (text == udb::null ? "null" : text->c_str());
}

void print_Users(std::span<const UserRow> users)
{
    for (const auto& user : users)
        std::cout <<
            "ID: " << *user.id << "\t" <<
            "| Name: " << user.name->c_str() << "\t" <<
            "| Age: " << *user.age << "\t" <<
            "| Department: " << string_Department(*user.department) << "\t" <<
            "| Level: " << string_Level(*user.level) << "\t" <<
            "| Score: " << *user.score << std::endl;
}
void print_UserScores(std::span<const UserScoreRow> rows)
{
    for (const auto& row : rows)
        std::cout << "Name: " << row.name->c_str() << "\t" << "| Score: " << *row.score << std::endl;
}
void print_UserOrders(std::span<const UserOrderRow> rows)
{
    for (const auto& row : rows)
    {
        std::cout << "Name: ";
        print_Text(row.name);
        std::cout << "\t" << "| Amount: ";
        if (row.amount == udb::null)
            std::cout << "null" << std::endl;
        else
            std::cout << *row.amount << std::endl;
    }
}
void print_AmountNames(std::span<const AmountNameRow> rows)
{
    for (const auto& row : rows)
    {
        std::cout << "Amount: ";
        if (row.amount == udb::null)
            std::cout << "null";
        else
            std::cout << *row.amount;
        std::cout << "\t" << "| Name: ";
        print_Text(row.name);
        std::cout << std::endl;
    }
}
void print_UserOrderItems(std::span<const UserOrderItemRow> rows)
{
    for (const auto& row : rows)
        std::cout <<
            "User: " << row.user->c_str() << "\t" <<
            "| Amount: " << *row.amount << "\t" <<
            "| Item: " << row.item->c_str() << std::endl;
}

int main(int argc, char* argv[])
{
    useUTF8();

    {
    UserTable users{};
    OrderTable orders{};
    ItemTable items{};

    // The primary key is supplied by the user, as in SQL; duplicate keys are UB.
    udb::insert::into(users, udb::star{})
        .values({
            { 1, "Alice", 20, Department::Code,  Level::Junior, 95 },
            { 2, "Bob",   22, Department::Art,   Level::Middle, 80 },
            { 3, "Carol", 19, Department::Music, Level::Junior, 90 },
            { 4, "David", 25, Department::Code,  Level::Senior, 75 },
            { 5, "Eve",   21, Department::Art,   Level::Senior, 98 },
            { 6, "Frank", 23, Department::Music, Level::Middle, 85 },
        });
    udb::insert::into(items, udb::star{})
        .values({
            { 1, "Book", 30 },
            { 2, "Pen",   5 },
            { 3, "Lamp", 60 },
        });
    udb::insert::into(orders, udb::star{})
        .values({
            { 1, 1, 1,  60 },
            { 2, 1, 2,  10 },
            { 3, 2, 1,  30 },
            { 4, 5, 3, 120 },
            { 5, 5, 2,   5 },
            { 6, 6, 2,   5 },
            { 7, 99, 1, 70 },   // dangling user id: shows up in right/full joins
        });

    std::array<UserRow, 64> users_result{};
    std::array<UserScoreRow, 64> scores_result{};
    std::array<LevelGroupRow, 16> level_result{};
    std::array<LevelDepartmentGroupRow, 16> level_department_result{};
    std::array<UserOrderRow, 64> order_result{};
    std::array<AmountNameRow, 64> amount_name_result{};
    std::array<UserOrderItemRow, 64> order_item_result{};

    // ---------------------------------------------------------------------
    std::cout << "1. SELECT *" << std::endl;
    const size_t count1 = udb::select::from(users, udb::star{}).to(std::span{ users_result });
    print_Users(std::span<const UserRow>{ users_result }.first(count1));

    std::cout << "2. SELECT columns (subset)" << std::endl;
    const size_t count2 = udb::select::from(users, &User::name, &User::score).to(std::span{ scores_result });
    print_UserScores(std::span<const UserScoreRow>{ scores_result }.first(count2));

    std::cout << "3. WHERE equality (primary key index)" << std::endl;
    const size_t count3 = udb::select::from(users, udb::star{})
        .where(udb::col<&User::id> == 3)
        .to(std::span{ users_result });
    print_Users(std::span<const UserRow>{ users_result }.first(count3));

    std::cout << "4. WHERE AND (composite index level + department)" << std::endl;
    const size_t count4 = udb::select::from(users, udb::star{})
        .where(udb::col<&User::level> == Level::Senior && udb::col<&User::department> == Department::Art)
        .to(std::span{ users_result });
    print_Users(std::span<const UserRow>{ users_result }.first(count4));

    std::cout << "5. WHERE OR / NOT / nesting" << std::endl;
    const size_t count5 = udb::select::from(users, &User::name, &User::score)
        .where((udb::col<&User::score> >= 95 || udb::col<&User::score> < 80) &&
            !(udb::col<&User::name> == "David"))
        .to(std::span{ scores_result });
    print_UserScores(std::span<const UserScoreRow>{ scores_result }.first(count5));

    std::cout << "6. WHERE BETWEEN / IN" << std::endl;
    const size_t count6 = udb::select::from(users, &User::name, &User::score)
        .where(udb::between(udb::col<&User::score>, 85, 95) &&
            udb::in(udb::col<&User::level>, { Level::Junior, Level::Middle }))
        .to(std::span{ scores_result });
    print_UserScores(std::span<const UserScoreRow>{ scores_result }.first(count6));

    std::cout << "7. WHERE pred (arbitrary C++)" << std::endl;
    const size_t count7 = udb::select::from(users, &User::name, &User::score)
        .where(udb::col<&User::level> == Level::Senior &&
            udb::pred([](const User& user) { return user.age < 25; }))
        .to(std::span{ scores_result });
    print_UserScores(std::span<const UserScoreRow>{ scores_result }.first(count7));

    std::cout << "8. WHERE arithmetic (+ - * / %)" << std::endl;
    const size_t count8 = udb::select::from(users, &User::name, &User::score)
        .where(udb::col<&User::score> + 5 >= 100)
        .to(std::span{ scores_result });
    print_UserScores(std::span<const UserScoreRow>{ scores_result }.first(count8));

    std::cout << "9. WHERE bitwise (& | ^ << >> ~)" << std::endl;
    const size_t count9 = udb::select::from(users, &User::name, &User::score)
        .where((udb::col<&User::score> & 1) == 0 && (udb::col<&User::id> << 1) != 2)
        .to(std::span{ scores_result });
    print_UserScores(std::span<const UserScoreRow>{ scores_result }.first(count9));

    std::cout << "10. ORDER BY ascending / multiple columns" << std::endl;
    const size_t count10 = udb::select::from(users, udb::star{})
        .order_by<&User::level, &User::score>(udb::asc{}, udb::desc{})
        .to(std::span{ users_result });
    print_Users(std::span<const UserRow>{ users_result }.first(count10));

    std::cout << "11. ORDER BY callback" << std::endl;
    const size_t count11 = udb::select::from(users, &User::name, &User::score)
        .order_by<&User::score>([](const User& lhs, const User& rhs) { return lhs.score > rhs.score; })
        .to(std::span{ scores_result });
    print_UserScores(std::span<const UserScoreRow>{ scores_result }.first(count11));

    std::cout << "12. GROUP BY + HAVING (single table, rows are User pointers)" << std::endl;
    const size_t count12 = udb::select::from(users, &User::level)
        .group_by<&User::level>()
        .having([](const Level& level, std::span<const User* const> rows)
        {
            (void)level;
            int32_t totalScore = 0;
            for (const User* user : rows)
                totalScore += user->score;
            return totalScore >= 170;
        })
        .to(std::span{ level_result });
    for (size_t index = 0; index < count12; ++index)
        std::cout << "Level: " << string_Level(*level_result[index].level) << std::endl;

    std::cout << "13. GROUP BY two columns + HAVING" << std::endl;
    const size_t count13 = udb::select::from(users, &User::level, &User::department)
        .group_by<&User::level, &User::department>()
        .having([](const Level& level, const Department& department, std::span<const User* const> rows)
        {
            (void)level;
            (void)department;
            return rows.size() >= 1;
        })
        .to(std::span{ level_department_result });
    for (size_t index = 0; index < count13; ++index)
        std::cout <<
            "Level: " << string_Level(*level_department_result[index].level) << "\t" <<
            "| Department: " << string_Department(*level_department_result[index].department) << std::endl;

    std::cout << "14. INNER JOIN ... ON (column = column, uses the index)" << std::endl;
    const size_t count14 = udb::select::from(users, &User::name)
        .join(udb::inner{}, orders, &Order::amount)
        .on(udb::col<&Order::user_id> == udb::col<&User::id>)
        .to(std::span{ order_result });
    print_UserOrders(std::span<const UserOrderRow>{ order_result }.first(count14));

    std::cout << "15. JOIN + WHERE on the joined table + ORDER BY" << std::endl;
    const size_t count15 = udb::select::from(users, &User::name)
        .join(orders, &Order::amount)
        .on(udb::col<&Order::user_id> == udb::col<&User::id>)
        .where(udb::col<&Order::amount> >= 30)
        .order_by<&Order::amount>(udb::desc{})
        .to(std::span{ order_result });
    print_UserOrders(std::span<const UserOrderRow>{ order_result }.first(count15));

    std::cout << "16. JOIN + WHERE over both rows" << std::endl;
    const size_t count16 = udb::select::from(users, &User::name)
        .join(orders, &Order::amount)
        .on(udb::col<&Order::user_id> == udb::col<&User::id>)
        .where(udb::col<&User::level> == Level::Senior && udb::col<&Order::amount> >= 30)
        .to(std::span{ order_result });
    print_UserOrders(std::span<const UserOrderRow>{ order_result }.first(count16));

    std::cout << "17. JOIN ... ON (pred: complex condition)" << std::endl;
    const size_t count17 = udb::select::from(users, &User::name)
        .join(orders, &Order::amount)
        .on(udb::pred([](const User& user, const Order& order)
        {
            return (order.user_id == user.id) && (order.amount >= 30);
        }))
        .to(std::span{ order_result });
    print_UserOrders(std::span<const UserOrderRow>{ order_result }.first(count17));

    std::cout << "18. JOIN + ORDER BY multi-table callback" << std::endl;
    const size_t count18 = udb::select::from(users, &User::name)
        .join(orders, &Order::amount)
        .on(udb::col<&Order::user_id> == udb::col<&User::id>)
        .order_by<&User::score, &Order::amount>([](const User& leftUser, const Order& leftOrder, const User& rightUser, const Order& rightOrder)
        {
            if (leftUser.score != rightUser.score)
                return leftUser.score > rightUser.score;
            return leftOrder.amount < rightOrder.amount;
        })
        .to(std::span{ order_result });
    print_UserOrders(std::span<const UserOrderRow>{ order_result }.first(count18));

    std::cout << "19. LEFT JOIN ... ON (unmatched users keep a null order)" << std::endl;
    const size_t count19 = udb::select::from(users, &User::name)
        .join(udb::left{}, orders, &Order::amount)
        .on(udb::col<&Order::user_id> == udb::col<&User::id>)
        .to(std::span{ order_result });
    print_UserOrders(std::span<const UserOrderRow>{ order_result }.first(count19));

    std::cout << "20. LEFT JOIN + missing (users without orders)" << std::endl;
    const size_t count20 = udb::select::from(users, &User::name)
        .join(udb::left{}, orders, &Order::amount)
        .on(udb::col<&Order::user_id> == udb::col<&User::id>)
        .where(udb::missing(udb::col<&Order::amount>))
        .to(std::span{ order_result });
    print_UserOrders(std::span<const UserOrderRow>{ order_result }.first(count20));

    std::cout << "21. RIGHT JOIN ... ON" << std::endl;
    const size_t count21 = udb::select::from(orders, &Order::amount)
        .join(udb::right{}, users, &User::name)
        .on(udb::col<&User::id> == udb::col<&Order::user_id>)
        .to(std::span{ amount_name_result });
    print_AmountNames(std::span<const AmountNameRow>{ amount_name_result }.first(count21));

    std::cout << "22. FULL JOIN ... ON" << std::endl;
    const size_t count22 = udb::select::from(orders, &Order::amount)
        .join(udb::full{}, users, &User::name)
        .on(udb::col<&User::id> == udb::col<&Order::user_id>)
        .to(std::span{ amount_name_result });
    print_AmountNames(std::span<const AmountNameRow>{ amount_name_result }.first(count22));

    std::cout << "23. CROSS JOIN (no ON)" << std::endl;
    struct NameNameRow final
    {
        udb::cell<varchar<32>> user;
        udb::cell<varchar<32>> item;
    };
    std::array<NameNameRow, 64> name_name_result{};
    const size_t count23 = udb::select::from(users, &User::name)
        .join(udb::cross{}, items, &Item::name)
        .to(std::span{ name_name_result });
    std::cout << "rows: " << count23 << " (users * items = " << users.size() * items.size() << ")" << std::endl;

    std::cout << "24. 3-table JOIN (users -> orders -> items)" << std::endl;
    const size_t count24 = udb::select::from(users, &User::name)
        .join(orders, &Order::amount)
        .on(udb::col<&Order::user_id> == udb::col<&User::id>)
        .join(items, &Item::name)
        .on(udb::col<&Item::id> == udb::col<&Order::item_id>)
        .order_by<&Order::amount>(udb::desc{})
        .to(std::span{ order_item_result });
    print_UserOrderItems(std::span<const UserOrderItemRow>{ order_item_result }.first(count24));

    std::cout << "25. LEFT JOIN + GROUP BY + HAVING (multi-table rows)" << std::endl;
    const size_t count25 = udb::select::from(users, &User::level)
        .join(udb::left{}, orders)
        .on(udb::col<&Order::user_id> == udb::col<&User::id>)
        .group_by<&User::level>()
        .having([](const Level& level, std::span<const User* const> userRows, std::span<const Order* const> orderRows)
        {
            (void)level;
            int32_t totalAmount = 0;
            size_t orderCount = 0;
            for (const Order* order : orderRows)
            {
                if (order == nullptr)
                    continue;
                totalAmount += order->amount;
                ++orderCount;
            }
            (void)userRows;
            return (orderCount >= 1) && (totalAmount >= 100);
        })
        .to(std::span{ level_result });
    for (size_t index = 0; index < count25; ++index)
        std::cout << "Level: " << string_Level(*level_result[index].level) << std::endl;

    std::cout << "26. table.find (primary key)" << std::endl;
    const User* found = users.find(5);
    if (found != nullptr)
        std::cout << "ID: " << found->id << "\t| Name: " << found->name.c_str() << std::endl;
    }

    waitEnter();
    return 0;
}
