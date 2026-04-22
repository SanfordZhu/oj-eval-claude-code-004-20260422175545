#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <algorithm>
#include <map>
#include <set>

using namespace std;

const int MAX_USER_ID = 30;
const int MAX_PASSWORD = 30;
const int MAX_USERNAME = 30;
const int MAX_ISBN = 20;
const int MAX_BOOK_NAME = 60;
const int MAX_AUTHOR = 60;
const int MAX_KEYWORD = 60;

struct Account {
    char userID[MAX_USER_ID + 1];
    char password[MAX_PASSWORD + 1];
    char username[MAX_USERNAME + 1];
    int privilege;
    char selectedISBN[MAX_ISBN + 1];
};

struct Book {
    char ISBN[MAX_ISBN + 1];
    char name[MAX_BOOK_NAME + 1];
    char author[MAX_AUTHOR + 1];
    char keyword[MAX_KEYWORD + 1];
    double price;
    int stock;
};

struct FinanceLog {
    double income;
    double expenditure;
};

struct EmployeeLog {
    char userID[MAX_USER_ID + 1];
    char command[200];
};

const string ACCOUNT_FILE = "account.dat";
const string BOOK_FILE = "book.dat";
const string FINANCE_FILE = "finance.dat";
const string EMPLOYEE_FILE = "employee.dat";

class Bookstore {
private:
    vector<string> loginStack;
    vector<string> selectedBookStack;
    vector<string> employeeLogs;
    vector<FinanceLog> financeLogs;

    bool isValidUserID(const string& s) {
        if (s.empty() || s.length() > MAX_USER_ID) return false;
        for (char c : s) {
            if (!isalnum(c) && c != '_') return false;
        }
        return true;
    }

    bool isValidPassword(const string& s) {
        if (s.empty() || s.length() > MAX_PASSWORD) return false;
        for (char c : s) {
            if (!isalnum(c) && c != '_') return false;
        }
        return true;
    }

    bool isValidUsername(const string& s) {
        if (s.empty() || s.length() > MAX_USERNAME) return false;
        for (char c : s) {
            if (c < 32 || c > 126) return false;
        }
        return true;
    }

    bool isValidISBN(const string& s) {
        if (s.empty() || s.length() > MAX_ISBN) return false;
        for (char c : s) {
            if (c < 32 || c > 126) return false;
        }
        return true;
    }

    bool isValidBookName(const string& s) {
        if (s.empty() || s.length() > MAX_BOOK_NAME) return false;
        for (char c : s) {
            if (c < 32 || c > 126 || c == '"') return false;
        }
        return true;
    }

    bool isValidAuthor(const string& s) {
        if (s.empty() || s.length() > MAX_AUTHOR) return false;
        for (char c : s) {
            if (c < 32 || c > 126 || c == '"') return false;
        }
        return true;
    }

    bool isValidKeyword(const string& s) {
        if (s.empty() || s.length() > MAX_KEYWORD) return false;
        for (char c : s) {
            if (c < 32 || c > 126 || c == '"') return false;
        }
        size_t pos = s.find('|');
        if (pos != string::npos) {
            string part = s.substr(0, pos);
            if (part.empty()) return false;
            return isValidKeyword(s.substr(pos + 1));
        }
        return true;
    }

    bool isValidPrice(const string& s) {
        if (s.empty() || s.length() > 13) return false;
        int dotCount = 0;
        for (char c : s) {
            if (c == '.') {
                dotCount++;
                if (dotCount > 1) return false;
            } else if (!isdigit(c)) {
                return false;
            }
        }
        return true;
    }

    bool isValidQuantity(const string& s) {
        if (s.empty() || s.length() > 10) return false;
        for (char c : s) {
            if (!isdigit(c)) return false;
        }
        return true;
    }

    bool isValidPrivilege(const string& s) {
        if (s.length() != 1) return false;
        return s == "1" || s == "3" || s == "7";
    }

    bool isValidCount(const string& s) {
        if (s.empty() || s.length() > 10) return false;
        for (char c : s) {
            if (!isdigit(c)) return false;
        }
        return true;
    }

    bool accountExists(const string& userID) {
        ifstream file(ACCOUNT_FILE, ios::binary);
        if (!file.is_open()) return false;
        Account acc;
        while (file.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
            if (string(acc.userID) == userID) {
                return true;
            }
        }
        return false;
    }

    bool isLoggedIn(const string& userID) {
        for (const auto& uid : loginStack) {
            if (uid == userID) return true;
        }
        return false;
    }

    bool bookExists(const string& ISBN) {
        ifstream file(BOOK_FILE, ios::binary);
        if (!file.is_open()) return false;
        Book book;
        while (file.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            if (string(book.ISBN) == ISBN) {
                return true;
            }
        }
        return false;
    }

    bool keywordHasDuplicates(const string& keyword) {
        set<string> seen;
        stringstream ss(keyword);
        string part;
        while (getline(ss, part, '|')) {
            if (seen.count(part)) return true;
            seen.insert(part);
        }
        return false;
    }

    bool keywordHasMultiple(const string& keyword) {
        return keyword.find('|') != string::npos;
    }

    void logEmployee(const string& command) {
        if (loginStack.empty()) return;
        EmployeeLog log;
        strncpy(log.userID, loginStack.back().c_str(), MAX_USER_ID);
        log.userID[MAX_USER_ID] = '\0';
        strncpy(log.command, command.c_str(), 199);
        log.command[199] = '\0';

        ofstream file(EMPLOYEE_FILE, ios::binary | ios::app);
        if (file.is_open()) {
            file.write(reinterpret_cast<char*>(&log), sizeof(EmployeeLog));
        }
    }

    void logFinance(double income, double expenditure) {
        FinanceLog log = {income, expenditure};
        financeLogs.push_back(log);

        ofstream file(FINANCE_FILE, ios::binary | ios::app);
        if (file.is_open()) {
            file.write(reinterpret_cast<char*>(&log), sizeof(FinanceLog));
        }
    }

    void loadFinanceLogs() {
        ifstream file(FINANCE_FILE, ios::binary);
        if (!file.is_open()) return;
        FinanceLog log;
        while (file.read(reinterpret_cast<char*>(&log), sizeof(FinanceLog))) {
            financeLogs.push_back(log);
        }
    }

public:
    Bookstore() {
        ifstream accFile(ACCOUNT_FILE, ios::binary);
        if (!accFile.is_open()) {
            ofstream newFile(ACCOUNT_FILE, ios::binary);
            if (newFile.is_open()) {
                Account root;
                strncpy(root.userID, "root", MAX_USER_ID);
                root.userID[MAX_USER_ID] = '\0';
                strncpy(root.password, "sjtu", MAX_PASSWORD);
                root.password[MAX_PASSWORD] = '\0';
                strncpy(root.username, "", MAX_USERNAME);
                root.username[MAX_USERNAME] = '\0';
                root.privilege = 7;
                strncpy(root.selectedISBN, "", MAX_ISBN);
                root.selectedISBN[MAX_ISBN] = '\0';
                newFile.write(reinterpret_cast<char*>(&root), sizeof(Account));
            }
        }
        loadFinanceLogs();
    }

    int getCurrentPrivilege() {
        if (loginStack.empty()) return 0;
        string userID = loginStack.back();
        ifstream file(ACCOUNT_FILE, ios::binary);
        if (!file.is_open()) return 0;
        Account acc;
        while (file.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
            if (string(acc.userID) == userID) {
                return acc.privilege;
            }
        }
        return 0;
    }

    bool login(const string& userID, const string& password = "") {
        if (!isValidUserID(userID)) return false;

        ifstream file(ACCOUNT_FILE, ios::binary);
        if (!file.is_open()) return false;

        Account acc;
        bool found = false;
        while (file.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
            if (string(acc.userID) == userID) {
                found = true;
                int currentPriv = getCurrentPrivilege();
                if (currentPriv >= acc.privilege || password.empty()) {
                    if (currentPriv >= acc.privilege || string(acc.password) == password) {
                        loginStack.push_back(userID);
                        selectedBookStack.push_back(string(acc.selectedISBN));
                        return true;
                    }
                } else {
                    if (string(acc.password) == password) {
                        loginStack.push_back(userID);
                        selectedBookStack.push_back(string(acc.selectedISBN));
                        return true;
                    }
                }
                break;
            }
        }
        return false;
    }

    bool logout() {
        if (loginStack.empty()) return false;
        loginStack.pop_back();
        selectedBookStack.pop_back();
        return true;
    }

    bool registerAccount(const string& userID, const string& password, const string& username) {
        if (!isValidUserID(userID) || !isValidPassword(password) || !isValidUsername(username)) {
            return false;
        }
        if (accountExists(userID)) return false;

        Account acc;
        strncpy(acc.userID, userID.c_str(), MAX_USER_ID);
        acc.userID[MAX_USER_ID] = '\0';
        strncpy(acc.password, password.c_str(), MAX_PASSWORD);
        acc.password[MAX_PASSWORD] = '\0';
        strncpy(acc.username, username.c_str(), MAX_USERNAME);
        acc.username[MAX_USERNAME] = '\0';
        acc.privilege = 1;
        strncpy(acc.selectedISBN, "", MAX_ISBN);
        acc.selectedISBN[MAX_ISBN] = '\0';

        ofstream file(ACCOUNT_FILE, ios::binary | ios::app);
        if (!file.is_open()) return false;
        file.write(reinterpret_cast<char*>(&acc), sizeof(Account));
        file.flush();
        file.close();
        return true;
    }

    bool changePassword(const string& userID, const string& newPassword, const string& currentPassword = "") {
        if (!isValidUserID(userID) || !isValidPassword(newPassword)) return false;
        if (!accountExists(userID)) return false;

        fstream file(ACCOUNT_FILE, ios::binary | ios::in | ios::out);
        if (!file.is_open()) return false;

        Account acc;
        int currentPriv = getCurrentPrivilege();
        while (file.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
            if (string(acc.userID) == userID) {
                if (currentPriv == 7 || currentPassword.empty() || string(acc.password) == currentPassword) {
                    strncpy(acc.password, newPassword.c_str(), MAX_PASSWORD);
                    acc.password[MAX_PASSWORD] = '\0';
                    streampos pos = file.tellg();
                    file.seekp(pos - static_cast<streampos>(sizeof(Account)));
                    file.write(reinterpret_cast<char*>(&acc), sizeof(Account));
                    file.flush();
                    file.close();
                    return true;
                }
                break;
            }
        }
        return false;
    }

    bool createAccount(const string& userID, const string& password, int privilege, const string& username) {
        if (!isValidUserID(userID) || !isValidPassword(password) || !isValidUsername(username)) {
            return false;
        }
        if (privilege != 1 && privilege != 3 && privilege != 7) return false;
        if (accountExists(userID)) return false;

        int currentPriv = getCurrentPrivilege();
        if (privilege >= currentPriv) return false;

        Account acc;
        strncpy(acc.userID, userID.c_str(), MAX_USER_ID);
        acc.userID[MAX_USER_ID] = '\0';
        strncpy(acc.password, password.c_str(), MAX_PASSWORD);
        acc.password[MAX_PASSWORD] = '\0';
        strncpy(acc.username, username.c_str(), MAX_USERNAME);
        acc.username[MAX_USERNAME] = '\0';
        acc.privilege = privilege;
        strncpy(acc.selectedISBN, "", MAX_ISBN);
        acc.selectedISBN[MAX_ISBN] = '\0';

        ofstream file(ACCOUNT_FILE, ios::binary | ios::app);
        if (!file.is_open()) return false;
        file.write(reinterpret_cast<char*>(&acc), sizeof(Account));
        file.flush();
        file.close();
        return true;
    }

    bool deleteAccount(const string& userID) {
        if (!isValidUserID(userID)) return false;
        if (!accountExists(userID)) return false;
        if (isLoggedIn(userID)) return false;

        ifstream inFile(ACCOUNT_FILE, ios::binary);
        if (!inFile.is_open()) return false;

        vector<Account> accounts;
        Account acc;
        while (inFile.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
            if (string(acc.userID) != userID) {
                accounts.push_back(acc);
            }
        }
        inFile.close();

        ofstream outFile(ACCOUNT_FILE, ios::binary | ios::trunc);
        if (!outFile.is_open()) return false;
        for (const auto& a : accounts) {
            outFile.write(reinterpret_cast<const char*>(&a), sizeof(Account));
        }
        outFile.flush();
        outFile.close();
        return true;
    }

    bool selectBook(const string& ISBN) {
        if (!isValidISBN(ISBN)) return false;

        if (!bookExists(ISBN)) {
            Book book;
            strncpy(book.ISBN, ISBN.c_str(), MAX_ISBN);
            book.ISBN[MAX_ISBN] = '\0';
            strncpy(book.name, "", MAX_BOOK_NAME);
            book.name[MAX_BOOK_NAME] = '\0';
            strncpy(book.author, "", MAX_AUTHOR);
            book.author[MAX_AUTHOR] = '\0';
            strncpy(book.keyword, "", MAX_KEYWORD);
            book.keyword[MAX_KEYWORD] = '\0';
            book.price = 0;
            book.stock = 0;

            ofstream file(BOOK_FILE, ios::binary | ios::app);
            if (!file.is_open()) return false;
            file.write(reinterpret_cast<char*>(&book), sizeof(Book));
            file.flush();
            file.close();
        }

        if (loginStack.empty()) return false;

        string currentUser = loginStack.back();
        fstream file(ACCOUNT_FILE, ios::binary | ios::in | ios::out);
        if (!file.is_open()) return false;

        Account acc;
        while (file.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
            if (string(acc.userID) == currentUser) {
                strncpy(acc.selectedISBN, ISBN.c_str(), MAX_ISBN);
                acc.selectedISBN[MAX_ISBN] = '\0';
                streampos pos = file.tellg();
                file.seekp(pos - static_cast<streampos>(sizeof(Account)));
                file.write(reinterpret_cast<char*>(&acc), sizeof(Account));
                file.flush();
                file.close();
                selectedBookStack.back() = ISBN;
                return true;
            }
        }
        return false;
    }

    bool modifyBook(const map<string, string>& params) {
        if (loginStack.empty()) return false;
        string currentUser = loginStack.back();

        fstream accFile(ACCOUNT_FILE, ios::binary | ios::in | ios::out);
        if (!accFile.is_open()) return false;

        string selectedISBN;
        Account acc;
        while (accFile.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
            if (string(acc.userID) == currentUser) {
                selectedISBN = string(acc.selectedISBN);
                break;
            }
        }

        if (selectedISBN.empty()) return false;

        fstream bookFile(BOOK_FILE, ios::binary | ios::in | ios::out);
        if (!bookFile.is_open()) return false;

        Book book;
        bool found = false;
        while (bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            if (string(book.ISBN) == selectedISBN) {
                found = true;
                string oldISBN = string(book.ISBN);

                for (const auto& p : params) {
                    string key = p.first;
                    string value = p.second;

                    if (key == "-ISBN") {
                        if (!isValidISBN(value)) return false;
                        if (value == oldISBN) return false;
                        if (bookExists(value)) return false;
                        strncpy(book.ISBN, value.c_str(), MAX_ISBN);
                        book.ISBN[MAX_ISBN] = '\0';
                    } else if (key == "-name") {
                        if (!isValidBookName(value)) return false;
                        strncpy(book.name, value.c_str(), MAX_BOOK_NAME);
                        book.name[MAX_BOOK_NAME] = '\0';
                    } else if (key == "-author") {
                        if (!isValidAuthor(value)) return false;
                        strncpy(book.author, value.c_str(), MAX_AUTHOR);
                        book.author[MAX_AUTHOR] = '\0';
                    } else if (key == "-keyword") {
                        if (!isValidKeyword(value)) return false;
                        if (keywordHasDuplicates(value)) return false;
                        strncpy(book.keyword, value.c_str(), MAX_KEYWORD);
                        book.keyword[MAX_KEYWORD] = '\0';
                    } else if (key == "-price") {
                        if (!isValidPrice(value)) return false;
                        book.price = stod(value);
                    }
                }

                streampos pos = bookFile.tellg();
                bookFile.seekp(pos - static_cast<streampos>(sizeof(Book)));
                bookFile.write(reinterpret_cast<char*>(&book), sizeof(Book));
                bookFile.flush();
                bookFile.close();

                if (params.count("-ISBN")) {
                    accFile.clear();
                    accFile.seekg(0);
                    while (accFile.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
                        if (string(acc.userID) == currentUser) {
                            strncpy(acc.selectedISBN, book.ISBN, MAX_ISBN);
                            acc.selectedISBN[MAX_ISBN] = '\0';
                            streampos pos2 = accFile.tellg();
                            accFile.seekp(pos2 - static_cast<streampos>(sizeof(Account)));
                            accFile.write(reinterpret_cast<char*>(&acc), sizeof(Account));
                            accFile.flush();
                            accFile.close();
                            selectedBookStack.back() = string(book.ISBN);
                            break;
                        }
                    }
                } else {
                    accFile.flush();
                    accFile.close();
                }
                return true;
            }
        }
        return false;
    }

    bool importBooks(int quantity, double totalCost) {
        if (loginStack.empty()) return false;
        if (quantity <= 0 || totalCost <= 0) return false;

        string currentUser = loginStack.back();
        fstream accFile(ACCOUNT_FILE, ios::binary | ios::in | ios::out);
        if (!accFile.is_open()) return false;

        string selectedISBN;
        Account acc;
        while (accFile.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
            if (string(acc.userID) == currentUser) {
                selectedISBN = string(acc.selectedISBN);
                break;
            }
        }

        if (selectedISBN.empty()) return false;

        fstream bookFile(BOOK_FILE, ios::binary | ios::in | ios::out);
        if (!bookFile.is_open()) return false;

        Book book;
        while (bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            if (string(book.ISBN) == selectedISBN) {
                book.stock += quantity;
                streampos pos = bookFile.tellg();
                bookFile.seekp(pos - static_cast<streampos>(sizeof(Book)));
                bookFile.write(reinterpret_cast<char*>(&book), sizeof(Book));
                bookFile.flush();
                bookFile.close();
                accFile.flush();
                accFile.close();
                logFinance(0, totalCost);
                return true;
            }
        }
        accFile.flush();
        accFile.close();
        bookFile.flush();
        bookFile.close();
        return false;
    }

    bool buyBook(const string& ISBN, int quantity) {
        if (!isValidISBN(ISBN)) return false;
        if (quantity <= 0) return false;

        fstream file(BOOK_FILE, ios::binary | ios::in | ios::out);
        if (!file.is_open()) return false;

        Book book;
        while (file.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            if (string(book.ISBN) == ISBN) {
                if (book.stock < quantity) return false;
                book.stock -= quantity;
                streampos pos = file.tellg();
                file.seekp(pos - static_cast<streampos>(sizeof(Book)));
                file.write(reinterpret_cast<char*>(&book), sizeof(Book));
                file.flush();
                file.close();
                logFinance(book.price * quantity, 0);
                return true;
            }
        }
        file.flush();
        file.close();
        return false;
    }

    vector<Book> showBooks(const string& type = "", const string& value = "") {
        vector<Book> result;
        ifstream file(BOOK_FILE, ios::binary);
        if (!file.is_open()) return result;

        Book book;
        while (file.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            bool match = true;
            if (type == "-ISBN") {
                match = (string(book.ISBN) == value);
            } else if (type == "-name") {
                match = (string(book.name) == value);
            } else if (type == "-author") {
                match = (string(book.author) == value);
            } else if (type == "-keyword") {
                if (keywordHasMultiple(value)) {
                    match = false;
                } else {
                    string kw = string(book.keyword);
                    match = (kw.find(value) != string::npos);
                }
            }
            if (match) {
                result.push_back(book);
            }
        }

        sort(result.begin(), result.end(), [](const Book& a, const Book& b) {
            return string(a.ISBN) < string(b.ISBN);
        });

        return result;
    }

    double getTotalIncome(int count = -1) {
        double total = 0;
        int start = (count == -1) ? 0 : max(0, (int)financeLogs.size() - count);
        for (int i = start; i < (int)financeLogs.size(); i++) {
            total += financeLogs[i].income;
        }
        return total;
    }

    double getTotalExpenditure(int count = -1) {
        double total = 0;
        int start = (count == -1) ? 0 : max(0, (int)financeLogs.size() - count);
        for (int i = start; i < (int)financeLogs.size(); i++) {
            total += financeLogs[i].expenditure;
        }
        return total;
    }

    int getTransactionCount() {
        return financeLogs.size();
    }

    vector<EmployeeLog> getEmployeeLogs() {
        vector<EmployeeLog> result;
        ifstream file(EMPLOYEE_FILE, ios::binary);
        if (!file.is_open()) return result;

        EmployeeLog log;
        while (file.read(reinterpret_cast<char*>(&log), sizeof(EmployeeLog))) {
            result.push_back(log);
        }
        return result;
    }

    string getSelectedISBN() {
        if (selectedBookStack.empty()) return "";
        return selectedBookStack.back();
    }
};

string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

vector<string> splitCommand(const string& cmd) {
    vector<string> result;
    stringstream ss(cmd);
    string part;
    while (ss >> part) {
        result.push_back(part);
    }
    return result;
}

string extractQuotedValue(const string& s) {
    if (s.length() >= 2 && s[0] == '"' && s.back() == '"') {
        return s.substr(1, s.length() - 2);
    }
    return s;
}

map<string, string> parseModifyParams(const vector<string>& parts) {
    map<string, string> result;
    for (const auto& part : parts) {
        size_t eqPos = part.find('=');
        if (eqPos != string::npos) {
            string key = part.substr(0, eqPos);
            string value = part.substr(eqPos + 1);
            result[key] = extractQuotedValue(value);
        }
    }
    return result;
}

pair<string, string> parseShowParam(const string& param) {
    size_t eqPos = param.find('=');
    if (eqPos != string::npos) {
        string key = param.substr(0, eqPos);
        string value = param.substr(eqPos + 1);
        return {key, extractQuotedValue(value)};
    }
    return {"", ""};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    Bookstore bookstore;

    string line;
    while (getline(cin, line)) {
        line = trim(line);
        if (line.empty()) continue;

        vector<string> parts = splitCommand(line);
        if (parts.empty()) continue;

        string cmd = parts[0];

        if (cmd == "quit" || cmd == "exit") {
            break;
        }

        bool success = false;
        int currentPriv = bookstore.getCurrentPrivilege();

        if (cmd == "su") {
            if (parts.size() < 2) {
                cout << "Invalid" << endl;
                continue;
            }
            string userID = parts[1];
            string password = (parts.size() >= 3) ? parts[2] : "";
            success = bookstore.login(userID, password);
        }
        else if (cmd == "logout") {
            if (currentPriv < 1) {
                cout << "Invalid" << endl;
                continue;
            }
            success = bookstore.logout();
        }
        else if (cmd == "register") {
            if (parts.size() < 4) {
                cout << "Invalid" << endl;
                continue;
            }
            success = bookstore.registerAccount(parts[1], parts[2], parts[3]);
        }
        else if (cmd == "passwd") {
            if (parts.size() < 3) {
                cout << "Invalid" << endl;
                continue;
            }
            if (currentPriv < 1) {
                cout << "Invalid" << endl;
                continue;
            }
            string userID = parts[1];
            string newPassword;
            string currentPassword = "";
            if (parts.size() == 3) {
                newPassword = parts[2];
            } else {
                currentPassword = parts[2];
                newPassword = parts[3];
            }
            success = bookstore.changePassword(userID, newPassword, currentPassword);
        }
        else if (cmd == "useradd") {
            if (parts.size() < 5) {
                cout << "Invalid" << endl;
                continue;
            }
            if (currentPriv < 3) {
                cout << "Invalid" << endl;
                continue;
            }
            int privilege = stoi(parts[3]);
            success = bookstore.createAccount(parts[1], parts[2], privilege, parts[4]);
        }
        else if (cmd == "delete") {
            if (parts.size() < 2) {
                cout << "Invalid" << endl;
                continue;
            }
            if (currentPriv < 7) {
                cout << "Invalid" << endl;
                continue;
            }
            success = bookstore.deleteAccount(parts[1]);
        }
        else if (cmd == "select") {
            if (parts.size() < 2) {
                cout << "Invalid" << endl;
                continue;
            }
            if (currentPriv < 3) {
                cout << "Invalid" << endl;
                continue;
            }
            success = bookstore.selectBook(parts[1]);
        }
        else if (cmd == "modify") {
            if (parts.size() < 2) {
                cout << "Invalid" << endl;
                continue;
            }
            if (currentPriv < 3) {
                cout << "Invalid" << endl;
                continue;
            }
            vector<string> params(parts.begin() + 1, parts.end());
            auto paramMap = parseModifyParams(params);
            success = bookstore.modifyBook(paramMap);
        }
        else if (cmd == "import") {
            if (parts.size() < 3) {
                cout << "Invalid" << endl;
                continue;
            }
            if (currentPriv < 3) {
                cout << "Invalid" << endl;
                continue;
            }
            int quantity = stoi(parts[1]);
            double totalCost = stod(parts[2]);
            success = bookstore.importBooks(quantity, totalCost);
        }
        else if (cmd == "buy") {
            if (parts.size() < 3) {
                cout << "Invalid" << endl;
                continue;
            }
            if (currentPriv < 1) {
                cout << "Invalid" << endl;
                continue;
            }
            string ISBN = parts[1];
            int quantity = stoi(parts[2]);
            if (bookstore.buyBook(ISBN, quantity)) {
                cout << fixed << setprecision(2) << quantity * bookstore.showBooks("-ISBN", ISBN)[0].price << endl;
                continue;
            } else {
                cout << "Invalid" << endl;
                continue;
            }
        }
        else if (cmd == "show" && parts.size() >= 2 && parts[1] == "finance") {
            if (currentPriv < 7) {
                cout << "Invalid" << endl;
                continue;
            }
            int count = -1;
            if (parts.size() >= 3) {
                count = stoi(parts[2]);
                if (count > bookstore.getTransactionCount()) {
                    cout << "Invalid" << endl;
                    continue;
                }
                if (count == 0) {
                    cout << endl;
                    continue;
                }
            }
            double income = bookstore.getTotalIncome(count);
            double expenditure = bookstore.getTotalExpenditure(count);
            cout << "+ " << fixed << setprecision(2) << income << " - " << expenditure << endl;
            continue;
        }
        else if (cmd == "show") {
            if (currentPriv < 1) {
                cout << "Invalid" << endl;
                continue;
            }
            string type = "";
            string value = "";
            if (parts.size() >= 2) {
                auto p = parseShowParam(parts[1]);
                type = p.first;
                value = p.second;
            }
            auto books = bookstore.showBooks(type, value);
            for (const auto& book : books) {
                cout << book.ISBN << "\t" << book.name << "\t" << book.author << "\t"
                     << book.keyword << "\t" << fixed << setprecision(2) << book.price << "\t" << book.stock << endl;
            }
            if (books.empty()) {
                cout << endl;
            }
            continue;
        }
        else if (cmd == "report" && parts.size() >= 2 && parts[1] == "finance") {
            if (currentPriv < 7) {
                cout << "Invalid" << endl;
                continue;
            }
            cout << "Financial Report" << endl;
            cout << "Total Income: " << fixed << setprecision(2) << bookstore.getTotalIncome() << endl;
            cout << "Total Expenditure: " << bookstore.getTotalExpenditure() << endl;
            cout << "Net Profit: " << fixed << setprecision(2) << (bookstore.getTotalIncome() - bookstore.getTotalExpenditure()) << endl;
            continue;
        }
        else if (cmd == "report" && parts.size() >= 2 && parts[1] == "employee") {
            if (currentPriv < 7) {
                cout << "Invalid" << endl;
                continue;
            }
            auto logs = bookstore.getEmployeeLogs();
            cout << "Employee Work Report" << endl;
            for (const auto& log : logs) {
                cout << log.userID << ": " << log.command << endl;
            }
            continue;
        }
        else if (cmd == "log") {
            if (currentPriv < 7) {
                cout << "Invalid" << endl;
                continue;
            }
            cout << "System Log" << endl;
            cout << "Total Transactions: " << bookstore.getTransactionCount() << endl;
            cout << "Total Income: " << fixed << setprecision(2) << bookstore.getTotalIncome() << endl;
            cout << "Total Expenditure: " << bookstore.getTotalExpenditure() << endl;
            continue;
        }
        else {
            cout << "Invalid" << endl;
            continue;
        }

        if (!success) {
            cout << "Invalid" << endl;
        }
    }

    return 0;
}
