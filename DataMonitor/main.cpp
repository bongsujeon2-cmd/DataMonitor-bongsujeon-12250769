#include <iostream>
#include <string>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <cctype>
#include "json.hpp"
#include "JsonRepository.h"

// ── Console helpers ───────────────────────────────────────────────────────────

static void clearInput() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

static void pause() {
    std::cout << "\n  Press Enter to continue...";
    std::cin.get();
}

static void separator(std::string_view title, std::string_view sub = "") {
    std::cout << "\n============================================================\n";
    std::cout << "  " << title;
    if (!sub.empty()) std::cout << "  |  " << sub;
    std::cout << "\n============================================================\n";
}

static int getChoice(int minVal, int maxVal) {
    int choice;
    while (true) {
        std::cout << ">> ";
        if (std::cin >> choice && choice >= minVal && choice <= maxVal) {
            clearInput();
            return choice;
        }
        std::cin.clear();
        clearInput();
        std::cout << "  Invalid input. Enter " << minVal << "-" << maxVal << ": ";
    }
}

static int64_t promptId() {
    int64_t id;
    std::cout << "  Enter ID: ";
    while (!(std::cin >> id) || id < 0) {
        std::cin.clear();
        clearInput();
        std::cout << "  Invalid. Enter a non-negative number: ";
    }
    clearInput();
    return id;
}

// ── User entity ───────────────────────────────────────────────────────────────

struct User {
    int64_t     id    = 0;
    std::string name;
    std::string email;
    int         age   = 0;

    int64_t getId()          const { return id; }
    void    setId(int64_t v)       { id = v; }

    JsonValue toJson() const {
        JsonValue j;
        j["id"]    = JsonValue(id);
        j["name"]  = JsonValue(name);
        j["email"] = JsonValue(email);
        j["age"]   = JsonValue(age);
        return j;
    }

    static User fromJson(const JsonValue& j) {
        return {
            j.at("id").getInt(),
            j.at("name").getString(),
            j.at("email").getString(),
            static_cast<int>(j.at("age").getInt())
        };
    }

    static void printTableHeader() {
        std::cout << "  " << std::string(58, '-') << "\n";
        std::cout << "  " << std::left
                  << std::setw(5)  << "ID"
                  << std::setw(15) << "Name"
                  << std::setw(30) << "Email"
                  << "Age\n";
        std::cout << "  " << std::string(58, '-') << "\n";
    }

    void print() const {
        std::cout << "  " << std::left
                  << std::setw(5)  << id
                  << std::setw(15) << name
                  << std::setw(30) << email
                  << age << "\n";
    }
};

// ── Product entity ────────────────────────────────────────────────────────────

struct Product {
    int64_t     id    = 0;
    std::string name;
    double      price = 0.0;
    int         stock = 0;

    int64_t getId()          const { return id; }
    void    setId(int64_t v)       { id = v; }

    JsonValue toJson() const {
        JsonValue j;
        j["id"]    = JsonValue(id);
        j["name"]  = JsonValue(name);
        j["price"] = JsonValue(price);
        j["stock"] = JsonValue(stock);
        return j;
    }

    static Product fromJson(const JsonValue& j) {
        return {
            j.at("id").getInt(),
            j.at("name").getString(),
            j.at("price").getNumber(),
            static_cast<int>(j.at("stock").getInt())
        };
    }

    static void printTableHeader() {
        std::cout << "  " << std::string(50, '-') << "\n";
        std::cout << "  " << std::left
                  << std::setw(5)  << "ID"
                  << std::setw(18) << "Name"
                  << std::setw(12) << "Price"
                  << "Stock\n";
        std::cout << "  " << std::string(50, '-') << "\n";
    }

    void print() const {
        std::cout << "  " << std::left
                  << std::setw(5)  << id
                  << std::setw(18) << name
                  << "$" << std::fixed << std::setprecision(2) << std::setw(11) << price
                  << stock << "\n";
    }
};

// ── User submenu ──────────────────────────────────────────────────────────────

void userMenu() {
    JsonRepository<User> repo("users.json");

    while (true) {
        separator("Users Management",
                  "users.json | " + std::to_string(repo.count()) + " records");
        std::cout << "  [1] List All\n"
                  << "  [2] Find by ID\n"
                  << "  [3] Search by Name\n"
                  << "  [4] Filter by Age (>=)\n"
                  << "  [5] Create\n"
                  << "  [6] Update\n"
                  << "  [7] Delete\n"
                  << "  [0] Back\n";

        int ch = getChoice(0, 7);
        if (ch == 0) break;

        if (ch == 1) {
            auto all = repo.readAll();
            std::cout << "\n  Total: " << all.size() << " user(s)\n";
            if (!all.empty()) {
                User::printTableHeader();
                for (const auto& u : all) u.print();
            } else {
                std::cout << "  (empty)\n";
            }
            pause();
        }
        else if (ch == 2) {
            int64_t id = promptId();
            if (auto opt = repo.readById(id)) {
                User::printTableHeader();
                opt->print();
            } else {
                std::cout << "  Not found: ID=" << id << "\n";
            }
            pause();
        }
        else if (ch == 3) {
            std::cout << "  Keyword (partial, case-insensitive): ";
            std::string kw;
            std::getline(std::cin, kw);
            std::string kwl = toLower(kw);
            auto results = repo.readWhere([&](const User& u) {
                return toLower(u.name).find(kwl) != std::string::npos;
            });
            std::cout << "\n  Found: " << results.size() << " user(s)\n";
            if (!results.empty()) {
                User::printTableHeader();
                for (const auto& u : results) u.print();
            }
            pause();
        }
        else if (ch == 4) {
            std::cout << "  Minimum age: ";
            int minAge;
            while (!(std::cin >> minAge) || minAge < 0) {
                std::cin.clear(); clearInput();
                std::cout << "  Invalid. Try again: ";
            }
            clearInput();
            auto results = repo.readWhere([&](const User& u) { return u.age >= minAge; });
            std::cout << "\n  Found: " << results.size() << " user(s) with age >= " << minAge << "\n";
            if (!results.empty()) {
                User::printTableHeader();
                for (const auto& u : results) u.print();
            }
            pause();
        }
        else if (ch == 5) {
            User u;
            std::cout << "  Name  : "; std::getline(std::cin, u.name);
            std::cout << "  Email : "; std::getline(std::cin, u.email);
            std::cout << "  Age   : ";
            while (!(std::cin >> u.age) || u.age < 0) {
                std::cin.clear(); clearInput();
                std::cout << "  Invalid age. Try again: ";
            }
            clearInput();
            int64_t newId = repo.create(u);
            std::cout << "  Created user with ID=" << newId << "\n";
            pause();
        }
        else if (ch == 6) {
            int64_t id = promptId();
            auto opt = repo.readById(id);
            if (!opt) {
                std::cout << "  Not found: ID=" << id << "\n";
                pause();
                continue;
            }
            User u = *opt;
            std::cout << "  Current  Name : " << u.name  << "\n"
                      << "  Current  Email: " << u.email << "\n"
                      << "  Current  Age  : " << u.age   << "\n\n";

            std::string input;
            std::cout << "  New Name  (Enter to keep): ";
            std::getline(std::cin, input);
            if (!input.empty()) u.name = input;

            std::cout << "  New Email (Enter to keep): ";
            std::getline(std::cin, input);
            if (!input.empty()) u.email = input;

            std::cout << "  New Age   (0 to keep)   : ";
            int newAge = 0;
            std::cin >> newAge;
            clearInput();
            if (newAge > 0) u.age = newAge;

            repo.update(u);
            std::cout << "  Updated user ID=" << id << "\n";
            pause();
        }
        else if (ch == 7) {
            int64_t id = promptId();
            if (repo.remove(id))
                std::cout << "  Deleted user ID=" << id << "\n";
            else
                std::cout << "  Not found: ID=" << id << "\n";
            pause();
        }
    }
}

// ── Product submenu ───────────────────────────────────────────────────────────

void productMenu() {
    JsonRepository<Product> repo("products.json");

    while (true) {
        separator("Products Management",
                  "products.json | " + std::to_string(repo.count()) + " records");
        std::cout << "  [1] List All\n"
                  << "  [2] Find by ID\n"
                  << "  [3] Search by Name\n"
                  << "  [4] Filter Out-of-Stock\n"
                  << "  [5] Create\n"
                  << "  [6] Update\n"
                  << "  [7] Delete\n"
                  << "  [0] Back\n";

        int ch = getChoice(0, 7);
        if (ch == 0) break;

        if (ch == 1) {
            auto all = repo.readAll();
            std::cout << "\n  Total: " << all.size() << " product(s)\n";
            if (!all.empty()) {
                Product::printTableHeader();
                for (const auto& p : all) p.print();
            } else {
                std::cout << "  (empty)\n";
            }
            pause();
        }
        else if (ch == 2) {
            int64_t id = promptId();
            if (auto opt = repo.readById(id)) {
                Product::printTableHeader();
                opt->print();
            } else {
                std::cout << "  Not found: ID=" << id << "\n";
            }
            pause();
        }
        else if (ch == 3) {
            std::cout << "  Keyword (partial, case-insensitive): ";
            std::string kw;
            std::getline(std::cin, kw);
            std::string kwl = toLower(kw);
            auto results = repo.readWhere([&](const Product& p) {
                return toLower(p.name).find(kwl) != std::string::npos;
            });
            std::cout << "\n  Found: " << results.size() << " product(s)\n";
            if (!results.empty()) {
                Product::printTableHeader();
                for (const auto& p : results) p.print();
            }
            pause();
        }
        else if (ch == 4) {
            auto results = repo.readWhere([](const Product& p) { return p.stock == 0; });
            std::cout << "\n  Out-of-Stock: " << results.size() << " product(s)\n";
            if (!results.empty()) {
                Product::printTableHeader();
                for (const auto& p : results) p.print();
            }
            pause();
        }
        else if (ch == 5) {
            Product p;
            std::cout << "  Name  : "; std::getline(std::cin, p.name);
            std::cout << "  Price : $";
            while (!(std::cin >> p.price) || p.price < 0) {
                std::cin.clear(); clearInput();
                std::cout << "  Invalid price. Try again: $";
            }
            std::cout << "  Stock : ";
            while (!(std::cin >> p.stock) || p.stock < 0) {
                std::cin.clear(); clearInput();
                std::cout << "  Invalid stock. Try again: ";
            }
            clearInput();
            int64_t newId = repo.create(p);
            std::cout << "  Created product with ID=" << newId << "\n";
            pause();
        }
        else if (ch == 6) {
            int64_t id = promptId();
            auto opt = repo.readById(id);
            if (!opt) {
                std::cout << "  Not found: ID=" << id << "\n";
                pause();
                continue;
            }
            Product p = *opt;
            std::cout << "  Current  Name : " << p.name  << "\n"
                      << "  Current  Price: $" << std::fixed << std::setprecision(2) << p.price << "\n"
                      << "  Current  Stock: " << p.stock << "\n\n";

            std::string input;
            std::cout << "  New Name  (Enter to keep): ";
            std::getline(std::cin, input);
            if (!input.empty()) p.name = input;

            std::cout << "  New Price (-1 to keep)  : $";
            double newPrice = -1;
            std::cin >> newPrice;
            clearInput();
            if (newPrice >= 0) p.price = newPrice;

            std::cout << "  New Stock (-1 to keep)  : ";
            int newStock = -1;
            std::cin >> newStock;
            clearInput();
            if (newStock >= 0) p.stock = newStock;

            repo.update(p);
            std::cout << "  Updated product ID=" << id << "\n";
            pause();
        }
        else if (ch == 7) {
            int64_t id = promptId();
            if (repo.remove(id))
                std::cout << "  Deleted product ID=" << id << "\n";
            else
                std::cout << "  Not found: ID=" << id << "\n";
            pause();
        }
    }
}

// ── Entry point ───────────────────────────────────────────────────────────────

int main() {
    while (true) {
        separator("DataMonitor  -  JSON Data Admin Tool  v1.0");
        std::cout << "  [1] Manage Users     (users.json)\n"
                  << "  [2] Manage Products  (products.json)\n"
                  << "  [0] Exit\n";

        int ch = getChoice(0, 2);
        if (ch == 0) {
            std::cout << "\n  Goodbye.\n\n";
            break;
        }
        if (ch == 1) userMenu();
        if (ch == 2) productMenu();
    }

    return 0;
}
