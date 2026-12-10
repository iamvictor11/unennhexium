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
    Department department;
    Level level;
    int32_t score;
};
struct Order final
{
    uint64_t id;
    uint64_t user_id;
    int32_t amount;
};
using UserSchema = udb::schema<
    udb::column<&User::id, udb::primary_key>,
    udb::column<&User::name>,
    udb::column<&User::department>,
    udb::column<&User::level>,
    udb::column<&User::score>
>;
using OrderSchema = udb::schema<
    udb::column<&Order::id, udb::primary_key>,
    udb::column<&Order::user_id>,
    udb::column<&Order::amount>
>;
// Indexes are declared separately (member pointers; column order is key order).
using UserTable = udb::table<
    UserSchema,
    udb::index<&User::name>,
    udb::index<&User::department, &User::level>
>;
using OrderTable = udb::table<OrderSchema, udb::index<&Order::user_id>>;

// Projection fields are udb::cell<T>: select only yields views.
struct UserRow final
{
    udb::cell<uint64_t> id;
    udb::cell<varchar<32>> name;
    udb::cell<Department> department;
    udb::cell<Level> level;
    udb::cell<int32_t> score;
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

void print_All(UserTable& users)
{
    std::array<UserRow, 16> rows{};
    const size_t count = udb::select::from(users, udb::star{}).to(std::span{ rows });
    for (const auto& user : std::span<const UserRow>{ rows }.first(count))
        std::cout <<
            "ID: " << *user.id << "\t" <<
            "| Name: " << user.name->c_str() << "\t" <<
            "| Department: " << string_Department(*user.department) << "\t" <<
            "| Level: " << string_Level(*user.level) << "\t" <<
            "| Score: " << *user.score << std::endl;
    std::cout << "(total " << users.size() << ")" << std::endl;
}

int main(int argc, char* argv[])
{
    useUTF8();

    {
    UserTable users{};
    OrderTable orders{};
    udb::insert::into(users, udb::star{})
        .values({
            { 1, "Alice", Department::Code,  Level::Junior, 95 },
            { 2, "Bob",   Department::Art,   Level::Middle, 80 },
            { 3, "Carol", Department::Code,  Level::Middle, 70 },
            { 4, "Dave",  Department::Art,   Level::Senior, 60 },
        });
    udb::insert::into(orders, udb::star{})
        .values({
            { 1, 1,  100 },
            { 2, 1, 1000 },
            { 3, 2,  150 },
        });

    std::cout << "BEFORE" << std::endl;
    print_All(users);

    // UPDATE users SET score = 100 WHERE id = 2
    std::cout << "UPDATE ... SET score = 100 WHERE id = 2" << std::endl;
    const size_t updatedById = udb::update::from(users)
        .set<&User::score>(100)
        .where([](const User& user) { return user.id == 2; });
    std::cout << "updated " << updatedById << " row(s)" << std::endl;
    print_All(users);

    // UPDATE users SET level = Senior, score = 90 WHERE department = Art
    std::cout << "UPDATE ... SET level = Senior, score = 90 WHERE department = Art" << std::endl;
    const size_t updatedByDepartment = udb::update::from(users)
        .set<&User::level, &User::score>(Level::Senior, 90)
        .where([](const User& user) { return user.department == Department::Art; });
    std::cout << "updated " << updatedByDepartment << " row(s)" << std::endl;
    print_All(users);

    // UPDATE users JOIN orders ON ... WHERE amount > 500 (VIP customers)
    std::cout << "UPDATE ... JOIN orders ON ... WHERE amount > 500" << std::endl;
    const size_t updatedByJoin = udb::update::from(users)
        .set<&User::level>(Level::Senior)
        .join(udb::inner{}, orders)
        .on<&Order::user_id, &User::id>()
        .where([](const User&, const Order& order) { return order.amount > 500; });
    std::cout << "updated " << updatedByJoin << " row(s)" << std::endl;
    print_All(users);

    // UPDATE users SET name = 'Anonymous'  (no condition, same as WHERE TRUE)
    std::cout << "UPDATE ... SET name = Anonymous WHERE star{}" << std::endl;
    const size_t updatedAll = udb::update::from(users)
        .set<&User::name>(varchar<32>{ "Anonymous" })
        .where(udb::star{});
    std::cout << "updated " << updatedAll << " row(s)" << std::endl;
    print_All(users);
    }

    waitEnter();
    return 0;
}
