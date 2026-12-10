#include "kua.hxx"
#include "unennhexium/db/unennhexium_database.hxx"

namespace udb = unennhexium::db;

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
    std::string name;
    uint64_t age;
    Department department;
    Level level;
    int32_t score;
};

using UserSchema = udb::schema<
    udb::column<&User::id, udb::primary_key>,
    udb::column<&User::name>,
    udb::column<&User::age>,
    udb::column<&User::department>,
    udb::column<&User::level>,
    udb::column<&User::score>
>;

using UserTable = udb::table<UserSchema>;
using UserTuple = std::tuple<uint64_t, std::string, uint64_t, Department, Level, int32_t>;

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

void print_Users(const std::vector<UserTuple>& users)
{
    for (const auto& [id, name, age, department, level, score] : users)
        std::cout <<
            "ID: " << id <<
            ", Name: " << name <<
            ", Age: " << age <<
            ", Department: " << string_Department(department) <<
            ", Level: " << string_Level(level) <<
            ", Score: " << score << std::endl;
}

int main(int argc, char* argv[])
{
    useUTF8();

    {
    UserTable users{};

    udb::insert::into(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .values({
            { 1, "Alice", 20, Department::Code,  Level::Junior, 95 },
            { 2, "Bob",   22, Department::Art,   Level::Middle,  80 },
            { 3, "Carol", 19, Department::Music, Level::Junior, 90 },
            { 4, "David", 25, Department::Code,  Level::Senior, 75 },
            { 5, "Eve",   21, Department::Art,   Level::Senior, 98 },
            { 6, "Frank", 23, Department::Music, Level::Middle, 85 }
        });

    std::vector<UserTuple> result;

    std::cout << "SELECT" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .to(result);
    print_Users(result);

    std::cout << "SELECT WHERE" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .where([](const User& user) { return user.score >= 85 && user.age >= 20; })
        .to(result);
    print_Users(result);

    std::cout << "SELECT GROUP" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .group(&User::department)
        .to(result);
    print_Users(result);

    std::cout << "SELECT HAVING" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .group(&User::level, &User::department)
        .having([](const Level& level, const Department& department, std::span<const User> group)
        {
            int32_t totalScore = 0;
            for (const auto& user : group)
                totalScore += user.score;
            return totalScore >= 170;
        })
        .to(result);
    print_Users(result);

    std::cout << "SELECT ORDER" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .order([](const User& lhs, const User& rhs) { return lhs.score > rhs.score; })
        .to(result);
    print_Users(result);

    std::cout << "SELECT COMBINED" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .where([](const User& user) { return user.age >= 20; })
        .group(&User::department)
        .having([](const Department& department, std::span<const User> group) { return group.size() >= 2; })
        .order([](const User& lhs, const User& rhs) { return lhs.score > rhs.score; })
        .to(result);
    print_Users(result);
    }

    waitEnter();
    return 0;
}
