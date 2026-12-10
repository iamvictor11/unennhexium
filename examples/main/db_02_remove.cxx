#include "kua.hxx"
#include "unennhexium/db/unennhexium_database.hxx"
#include "unennhexium/unennhexium_fixed_string.hxx"
#include <array>
#include <cstdint>
#include <span>

namespace udb = unennhexium::db;

template <size_t N>
using varchar = unennhexium::fixed_string<N>;

struct User final
{
    uint64_t id;
    varchar<32> name;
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
    udb::column<&User::score>
>;
using OrderSchema = udb::schema<
    udb::column<&Order::id, udb::primary_key>,
    udb::column<&Order::user_id>,
    udb::column<&Order::amount>
>;
// Indexes are declared separately (member pointers; column order is key order).
using UserTable = udb::table<UserSchema, udb::index<&User::name>, udb::index<&User::score>>;
using OrderTable = udb::table<OrderSchema, udb::index<&Order::user_id>>;

// Projection fields are udb::cell<T>: select only yields views.
struct UserRow final
{
    udb::cell<uint64_t> id;
    udb::cell<varchar<32>> name;
    udb::cell<int32_t> score;
};

void print_Users(std::span<const UserRow> users)
{
    for (const auto& user : users)
        std::cout <<
            "ID: " << *user.id << "\t" <<
            "| Name: " << user.name->c_str() << "\t" <<
            "| Score: " << *user.score << std::endl;
}

void print_All(UserTable& users)
{
    std::array<UserRow, 16> rows{};
    const size_t count = udb::select::from(users, udb::star{}).to(std::span{ rows });
    print_Users(std::span<const UserRow>{ rows }.first(count));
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
            { 1, "Alice", 95 },
            { 2, "Bob",   80 },
            { 3, "Carol", 70 },
            { 4, "Dave",  60 },
            { 5, "Eve",   90 },
        });
    udb::insert::into(orders, udb::star{})
        .values({
            { 1, 1, 100 },
            { 2, 1, 200 },
            { 3, 2, 150 },
        });

    std::cout << "BEFORE" << std::endl;
    print_All(users);

    // DELETE FROM users WHERE score < 80
    std::cout << "DELETE ... WHERE score < 80" << std::endl;
    const size_t removedByScore = udb::remove::from(users)
        .where([](const User& user) { return user.score < 80; });
    std::cout << "removed " << removedByScore << " row(s)" << std::endl;
    print_All(users);

    // DELETE FROM users JOIN orders ON ... WHERE amount > 150
    std::cout << "DELETE ... JOIN orders ON ... WHERE amount > 150" << std::endl;
    const size_t removedByJoin = udb::remove::from(users)
        .join(udb::inner{}, orders)
        .on<&Order::user_id, &User::id>()
        .where([](const User&, const Order& order) { return order.amount > 150; });
    std::cout << "removed " << removedByJoin << " row(s)" << std::endl;
    print_All(users);

    // The indexes must not return the removed rows any more: look up a deleted name.
    {
        std::array<UserRow, 8> rows{};
        const size_t count = udb::select::from(users, &User::id, &User::name, &User::score)
            .where([](const User& user) { return user.name == "Alice"; })
            .to(std::span{ rows });
        std::cout << "lookup removed name \"Alice\": " << count << " row(s)" << std::endl;
    }

    // DELETE FROM users  (no condition, same as WHERE TRUE)
    std::cout << "DELETE ... WHERE star{}" << std::endl;
    const size_t removedAll = udb::remove::from(users).where(udb::star{});
    std::cout << "removed " << removedAll << " row(s), size = " << users.size() << std::endl;

    // truncate: clear a table immediately, without any condition.
    udb::insert::into(users, udb::star{}).values({
        { 10, "Zoe", 50 },
        { 11, "Yan", 51 },
    });
    std::cout << "TRUNCATE" << std::endl;
    udb::truncate(users);
    std::cout << "size = " << users.size() << std::endl;
    }

    waitEnter();
    return 0;
}
