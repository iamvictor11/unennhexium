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
using UserTuple = std::tuple<uint64_t, const std::string&, uint64_t, Department, Level, int32_t>;
using UserTuple2 = std::tuple<uint64_t, const std::string&, uint64_t, Level, Department, int32_t>;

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

void print_Users(std::span<const UserTuple> users)
{
    for (const auto& [id, name, age, department, level, score] : users)
        std::cout <<
            "ID: " << id << "\t" <<
            "| Name: " << name << "\t" <<
            "| Age: " << age << "\t" <<
            "| Department: " << string_Department(department) << "\t" <<
            "| Level: " << string_Level(level) << "\t" <<
            "| Score: " << score << std::endl;
}
void print_Users2(std::span<const UserTuple2> users)
{
    for (const auto& [id, name, age, level, department, score] : users)
        std::cout <<
            "ID: " << id << "\t" <<
            "| Name: " << name << "\t" <<
            "| Age: " << age << "\t" <<
            "| Level: " << string_Level(level) << "\t" <<
            "| Department: " << string_Department(department) << "\t" <<
            "| Score: " << score << std::endl;
}

int main(int argc, char* argv[])
{
    useUTF8();

    {
    UserTable users{};

    udb::insert::into(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .values({
            {  1, "Alice",  20, Department::Code,   Level::Junior, 95 },
            {  2, "Bob",    22, Department::Art,    Level::Middle, 80 },
            {  3, "Carol",  19, Department::Music,  Level::Junior, 90 },
            {  4, "David",  25, Department::Code,   Level::Senior, 75 },
            {  5, "Eve",    21, Department::Art,    Level::Senior, 98 },
            {  6, "Frank",  23, Department::Music,  Level::Middle, 85 },

            {  7, "Grace",  24, Department::Code,   Level::Middle, 88 },
            {  8, "Henry",  28, Department::Art,    Level::Senior, 92 },
            {  9, "Ivy",    20, Department::Music,  Level::Junior, 78 },
            { 10, "Jack",   26, Department::Code,   Level::Senior, 91 },
            { 11, "Kevin",  22, Department::Art,    Level::Junior, 86 },
            { 12, "Linda",  27, Department::Music,  Level::Senior, 96 },

            { 13, "Mike",   19, Department::Code,   Level::Junior, 72 },
            { 14, "Nancy",  23, Department::Art,    Level::Middle, 89 },
            { 15, "Oscar",  30, Department::Music,  Level::Senior, 83 },
            { 16, "Peter",  21, Department::Code,   Level::Middle, 94 },
            { 17, "Quinn",  25, Department::Art,    Level::Senior, 77 },
            { 18, "Rose",   24, Department::Music,  Level::Middle, 93 },

            { 19, "Sam",    29, Department::Code,   Level::Senior, 87 },
            { 20, "Tina",   20, Department::Art,    Level::Junior, 91 },
            { 21, "Uma",    22, Department::Music,  Level::Middle, 82 },
            { 22, "Victor", 31, Department::Code,   Level::Senior, 99 },
            { 23, "Wendy",  26, Department::Art,    Level::Middle, 84 },
            { 24, "Xavier", 18, Department::Music,  Level::Junior, 76 },

            { 25, "Yuki",   23, Department::Code,   Level::Middle, 90 },
            { 26, "Zack",   27, Department::Art,    Level::Senior, 95 },
            { 27, "Aaron",  21, Department::Music,  Level::Junior, 88 },
            { 28, "Bella",  28, Department::Code,   Level::Senior, 81 },
            { 29, "Carter", 24, Department::Art,    Level::Middle, 97 },
            { 30, "Diana",  22, Department::Music,  Level::Middle, 89 }
        });

    std::vector<UserTuple> result;
    std::vector<UserTuple2> result2;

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
        .group(&User::department, &User::level)
        .to(result);
    print_Users(result);

    std::cout << "SELECT HAVING" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::level, &User::department, &User::score)
        .group(&User::level, &User::department)
        .having([](const Level& level, const Department& department, std::span<const User> group)
        {
            int32_t totalScore = 0;
            for (const auto& user : group)
                totalScore += user.score;
            return totalScore >= 170;
        })
        .to(result2);
    print_Users2(result2);

    std::cout << "SELECT ORDER" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::department, &User::level, &User::score)
        .order([](const User& lhs, const User& rhs) { return lhs.score > rhs.score; })
        .to(result);
    print_Users(result);

    std::cout << "SELECT COMBINED" << std::endl;
    udb::select::from(users, &User::id, &User::name, &User::age, &User::level, &User::department, &User::score)
        .where([](const User& user) { return user.age >= 20; })
        .group(&User::level, &User::department)
        .having([](const Level& level, const Department& department, std::span<const User> group) { return group.size() >= 2; })
        .order([](const User& lhs, const User& rhs)
        {
            return static_cast<uint8_t>(lhs.level) > static_cast<uint8_t>(rhs.level) &&
                lhs.score > rhs.score;
        })
        .to(result2);
    print_Users2(result2);
    }

    waitEnter();
    return 0;
}
