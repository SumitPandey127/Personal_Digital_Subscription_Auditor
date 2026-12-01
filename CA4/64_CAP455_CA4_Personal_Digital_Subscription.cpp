#include <iostream>
#include <string>
#include <fstream>
#include <cstdio>
#include <vector>
#include <algorithm>
using namespace std;

const int MAX_SUBSCRIPTIONS = 50;
const int MAX_NAME_LENGTH = 59;
// Use the same data folder as CA2, even when VS Code runs from Downloads.
// Change this folder only if your CPP project moves to another location.
#ifndef SUBSCRIPTION_DATA_FOLDER
#define SUBSCRIPTION_DATA_FOLDER "C:/CPP/data/"
#endif
const string DATA_FOLDER = SUBSCRIPTION_DATA_FOLDER;
const string DATA_FILE = DATA_FOLDER + "subscriptions.dat";
const string CSV_FILE = DATA_FOLDER + "subscriptions.csv";
const string TEMP_FILE = DATA_FOLDER + "subscriptions.tmp";
const string BACKUP_FILE = DATA_FOLDER + "subscriptions.bak";

// Same fixed-size binary record as CA2.
struct SubscriptionRecord {
    int subscriptionID;
    char platformName[60];
    float monthlyPrice;
};
// CA4 custom exception and reusable numeric input template.
class SubscriptionException {
    string message;
public:
    SubscriptionException(const string &text) : message(text) {}
    string what() const { return message; }
};

template <class T>
T readNumber(const string &message, istream &in = cin) {
    T value;
    string remaining;
    while (true) {
        cout << message;
        if (in >> value) {
            getline(in, remaining);
            if (remaining.find_first_not_of(" \t\r") == string::npos)
                return value;
        } else {
            if (in.eof()) return 0;
            in.clear();
            getline(in, remaining);
        }
        if (!in) return 0;
        cout << "Invalid input! Enter a number.\n";
    }
}

int readInteger(const string &message, istream &in = cin) {
    return readNumber<int>(message, in);
}
float readPrice(istream &in = cin) {
    while (in) {
        float price = readNumber<float>("Enter monthly price: Rs. ", in);
        if (!in) return 0;
        if (price > 0) return price;
        cout << "Price must be positive.\n";
    }
    return 0;
}

string readPlatformName(istream &in = cin) {
    string name;
    while (true) {
        cout << "Enter platform name: ";
        if (!getline(in, name)) return "";
        bool hasText = false;
        bool valid = true;
        for (int i = 0; i < (int)name.length(); i++) {
            if (name[i] != ' ' && name[i] != '\t' && name[i] != '\r')
                hasText = true;
            if (name[i] == '\0') valid = false;
        }
        if (valid && hasText && name.length() <= MAX_NAME_LENGTH)
            return name;
        cout << "Name must contain text and be at most 59 characters.\n";
    }
}

// CA1 and CA2 base class with CA3 operators and virtual functions.
class Subscription {
private:
    int subscriptionID;
    string platformName;
    float monthlyPrice;
    static int totalSubscriptions;
public:
    Subscription() : subscriptionID(0), platformName(""), monthlyPrice(0) {}
    Subscription(int id, const string &name, float price = 0.0f)
        : subscriptionID(id), platformName(name), monthlyPrice(price) {}
    Subscription(const Subscription &s)
        : subscriptionID(s.subscriptionID), platformName(s.platformName), monthlyPrice(s.monthlyPrice) {}
    Subscription &operator=(const Subscription &s) {
        setDetails(s.subscriptionID, s.platformName, s.monthlyPrice);
        return *this;
    }
    virtual ~Subscription() {}
    void setDetails(int id, const string &name, float price) {
        this->subscriptionID = id;
        this->platformName = name;
        this->monthlyPrice = price;
    }
    int getID() const {
        return subscriptionID;
    }
    const string &getName() const {
        return platformName;
    }
    inline float getPrice() const {
        return monthlyPrice;
    }
    virtual void display() const;
    operator float() const {
        return monthlyPrice;
    }
    bool operator==(const Subscription &s) const {
        return subscriptionID == s.subscriptionID;
    }
    bool operator<(const Subscription &s) const {
        return monthlyPrice < s.monthlyPrice;
    }
    float operator+(const Subscription &s) const {
        return monthlyPrice + s.monthlyPrice;
    }
    void toRecord(SubscriptionRecord &r) const {
        r.subscriptionID = subscriptionID;
        r.monthlyPrice = monthlyPrice;
        int i = 0;
        for (; i < MAX_NAME_LENGTH && i < (int)platformName.length(); i++)
            r.platformName[i] = platformName[i];
        r.platformName[i] = '\0';
    }
    void fromRecord(const SubscriptionRecord &r) {
        setDetails(r.subscriptionID, r.platformName, r.monthlyPrice);
    }
    friend ostream &operator<<(ostream &out, const Subscription &s);
    friend istream &operator>>(istream &in, Subscription &s);
    friend void displaySubscriptionDetails(const Subscription &s);
    static void setTotalSubscriptions(int total) {
        totalSubscriptions = total;
    }
    static void displayTotalSubscriptions() {
        cout << "\nTotal subscriptions stored: " << totalSubscriptions << endl;
    }
};

int Subscription::totalSubscriptions = 0;
ostream &operator<<(ostream &out, const Subscription &s) {
    return out << "Subscription ID: " << s.subscriptionID
               << "\nPlatform Name: " << s.platformName
               << "\nMonthly Price: Rs. " << s.monthlyPrice;
}

istream &operator>>(istream &in, Subscription &s) {
    int id = readInteger("Enter subscription ID: ", in);
    if (!in || id <= 0) {
        s.setDetails(0, "", 0);
        return in;
    }
    string name = readPlatformName(in);
    if (!in) return in;
    float price = readPrice(in);
    if (in) s.setDetails(id, name, price);
    return in;
}

void Subscription::display() const {
    cout << *this << endl;
}

void displaySubscriptionDetails(const Subscription &s) {
    s.display();
}
// Two derived audit views add behavior, not extra binary fields.
class MonthlyAudit : public Subscription {
public:
    MonthlyAudit(const Subscription &s) : Subscription(s) {}
    void display() const override {
        Subscription::display();
    }
};
class AuditedSubscription : public Subscription {
public:
    AuditedSubscription(const Subscription &s) : Subscription(s) {}
    void display() const override {
        cout << "Annual Cost: Rs. " << getPrice() * 12.0 << endl;
    }
};
bool confirm(const string &message) {
    string answer;
    cout << message;
    getline(cin, answer);
    return answer == "y" || answer == "Y";
}

// Class template: reusable container with a fixed capacity.
template <class T>
class RecordStore {
    vector<T> records;
public:
    vector<T> &getRecords() { return records; }
    bool full() const { return records.size() >= MAX_SUBSCRIPTIONS; }
};

int findID(const vector<Subscription> &subs, int id) {
    Subscription key(id, "");
    auto it = find_if(subs.begin(), subs.end(),
        [&key](const Subscription &s) { return s == key; });
    if (it == subs.end()) return -1;
    return static_cast<int>(it - subs.begin());
}

bool writeRecord(ostream &file, const Subscription &s) {
    SubscriptionRecord r = {};
    s.toRecord(r);
    file.write((char *)&r, sizeof(r));
    return (bool)file;
}

bool loadSubscriptions(vector<Subscription> &subs) {
    // A leftover backup is retained for manual recovery, not overwritten.
    ifstream backup(BACKUP_FILE, ios::binary);
    if (backup) {
        cout << "Backup exists. Check data files before restarting.\n";
        return false;
    }
    cout << "Data file: " << DATA_FILE << endl;
    fstream file(DATA_FILE, ios::in | ios::binary);
    if (!file) {
        cout << "Cannot open the data file. Check that it exists and is readable.\n";
        cout << "For a new project, create an empty subscriptions.dat in the data folder.\n";
        return false;
    }
    SubscriptionRecord r = {};
    while (subs.size() < MAX_SUBSCRIPTIONS && file.read((char *)&r, sizeof(r))) {
        r.platformName[MAX_NAME_LENGTH] = '\0';
        if (r.subscriptionID <= 0 || !(r.monthlyPrice > 0) ||
            r.platformName[0] == '\0' || findID(subs, r.subscriptionID) != -1) {
            cout << "Invalid or duplicate record in data file. Check the original file.\n";
            return false;
        }
        Subscription item;
        item.fromRecord(r);
        subs.push_back(item);
    }
    if (file.bad() || (file.gcount() != 0 && file.gcount() != sizeof(r))) {
        cout << "Incomplete binary record. Check the data file.\n";
        return false;
    }
    if (subs.size() == MAX_SUBSCRIPTIONS && file.peek() != EOF) {
        cout << "Data file exceeds capacity.\n";
        return false;
    }
    Subscription::setTotalSubscriptions(static_cast<int>(subs.size()));
    cout << "Loaded " << subs.size() << " subscription(s) from binary file.\n";
    if (subs.empty()) cout << "The data file is empty. Use option 1 to add a subscription.\n";
    return true;
}

void addSubscription(vector<Subscription> &subs) {
    if (ifstream(BACKUP_FILE)) throw SubscriptionException("Check leftover backup first.");
    Subscription s;
    cin >> s;
    if (!cin) return;
    if (s.getID() <= 0) {
        throw SubscriptionException("Subscription ID must be positive!");
    }
    if (findID(subs, s.getID()) != -1) {
        throw SubscriptionException("This subscription ID already exists!");
    }
    fstream file(DATA_FILE, ios::out | ios::app | ios::binary);
    if (!file || !writeRecord(file, s)) {
        cout << "File write failed.\n";
        return;
    }
    file.close();
    if (!file) {
        cout << "File close failed.\n";
        return;
    }
    subs.push_back(s);
    Subscription::setTotalSubscriptions(static_cast<int>(subs.size()));
    cout << "Subscription added and saved successfully!\n";
}

// Display both audit views using base-class pointers.
void viewSubscriptions(const vector<Subscription> &subs) {
    if (subs.empty()) {
        cout << "\nNo subscriptions available!\n";
        return;
    }

    int cheapest = 0;
    float total = 0;

    for (int i = 0; i < static_cast<int>(subs.size()); i++) {
        Subscription *ptr = new MonthlyAudit(subs[i]);
        displaySubscriptionDetails(*ptr);
        delete ptr;

        ptr = new AuditedSubscription(subs[i]);
        ptr->display();
        delete ptr;

        // Find the cheapest subscription using overloaded <.
        if (subs[i] < subs[cheapest]) {
            cheapest = i;
        }

        // Calculate total using type conversion and overloaded +.
        if (i == 0) {
            total = (float)subs[i];
        } else {
            Subscription previous(0, "", total);
            total = previous + subs[i];
        }
        cout << endl;
    }

    cout << "\n========== SUBSCRIPTION AUDIT SUMMARY ==========\n";
    cout << "Total Monthly Cost: Rs. " << total << endl;
    cout << "Total Annual Cost: Rs. " << total * 12 << endl;
    cout << "Cheapest Subscription: "
         << subs[cheapest].getName() << endl;
}

// CA2 random-access search using seekg().
void searchSubscription(const vector<Subscription> &subs) {
    int id = readInteger("Enter subscription ID to search: ");
    if (!cin) return;
    fstream file(DATA_FILE, ios::in | ios::binary);
    if (!file) {
        cout << "Unable to open subscription data file.\n";
        return;
    }
    int pos = findID(subs, id);
    if (pos == -1) throw SubscriptionException("Subscription not found!");
    SubscriptionRecord r = {};
    file.seekg(pos * sizeof(r), ios::beg);
    if (!file.read((char *)&r, sizeof(r)) || r.subscriptionID != id)
        throw SubscriptionException("File record mismatch.");
    r.platformName[MAX_NAME_LENGTH] = '\0';
    Subscription s;
    s.fromRecord(r);
    cout << "Subscription found:\n" << s << endl;
}

// Confirm before writing the updated record using seekp().
void updateSubscription(vector<Subscription> &subs) {
    if (ifstream(BACKUP_FILE)) throw SubscriptionException("Check leftover backup first.");
    int pos = findID(subs, readInteger("Enter ID to update: "));
    if (!cin) return;
    if (pos == -1) {
        cout << "Subscription not found!\n";
        return;
    }
    cout << subs[pos] << endl;
    if (!confirm("Confirm update? (y/n): ")) {
        cout << "Update cancelled.\n";
        return;
    }
    string name = readPlatformName();
    if (!cin) return;
    float price = readPrice();
    if (!cin) return;
    Subscription updated(subs[pos].getID(), name, price);
    fstream file(DATA_FILE, ios::in | ios::out | ios::binary);
    SubscriptionRecord r = {};
    file.seekg(pos * sizeof(r), ios::beg);
    if (!file.read((char *)&r, sizeof(r)) || r.subscriptionID != updated.getID()) {
        cout << "File record mismatch. Update cancelled.\n";
        return;
    }
    file.seekp(pos * sizeof(r), ios::beg);
    if (!writeRecord(file, updated)) {
        cout << "File update failed.\n";
        return;
    }
    file.close();
    if (!file) {
        cout << "File close failed.\n";
        return;
    }
    subs[pos] = updated;
    cout << "Subscription updated and saved successfully!\n";
}
// Write a replacement before touching the original file.
bool rewriteFile(const vector<Subscription> &subs, int skip) {
    ifstream backup(BACKUP_FILE, ios::binary);
    if (backup) return false;
    backup.close();
    ofstream file(TEMP_FILE, ios::binary | ios::trunc);
    for (int i = 0; i < static_cast<int>(subs.size()) && file; i++)
        if (i != skip) writeRecord(file, subs[i]);
    file.close();
    if (!file) {
        remove(TEMP_FILE.c_str());
        return false;
    }
    if (rename(DATA_FILE.c_str(), BACKUP_FILE.c_str()) != 0) {
        remove(TEMP_FILE.c_str());
        return false;
    }
    if (rename(TEMP_FILE.c_str(), DATA_FILE.c_str()) != 0) {
        if (rename(BACKUP_FILE.c_str(), DATA_FILE.c_str()) != 0) cout << "Restore subscriptions.bak manually!\n";
        remove(TEMP_FILE.c_str());
        return false;
    }
    if (remove(BACKUP_FILE.c_str()) != 0) cout << "Remove leftover backup after checking data.\n";
    return true;
}

// Change the in-memory array only after successful file replacement.
void deleteSubscription(vector<Subscription> &subs) {
    int pos = findID(subs, readInteger("Enter ID to delete: "));
    if (!cin) return;
    if (pos == -1) {
        cout << "Subscription not found!\n";
        return;
    }
    cout << subs[pos] << endl;
    if (!confirm("Confirm delete? (y/n): ")) {
        cout << "Delete cancelled.\n";
        return;
    }
    if (!rewriteFile(subs, pos)) {
        cout << "File replacement failed.\n";
        return;
    }
    subs.erase(subs.begin() + pos);
    Subscription::setTotalSubscriptions(static_cast<int>(subs.size()));
    cout << "Subscription deleted successfully!\n";
}

// Sort a copy so the original binary record positions stay unchanged.
void sortSubscriptions(vector<Subscription> subs) {
    sort(subs.begin(), subs.end());
    viewSubscriptions(subs);
}

void countExpensive(const vector<Subscription> &subs) {
    float limit = readPrice();
    if (!cin) return;
    auto result = count_if(subs.begin(), subs.end(),
        [limit](const Subscription &s) { return s.getPrice() > limit; });
    cout << "Subscriptions above Rs. " << limit << ": " << result << endl;
}

// Quote CSV names and escape quotes; protect spreadsheet formula prefixes.
string csvName(string name) {
    size_t first = name.find_first_not_of(" \t\r\n");
    if (first != string::npos && string("=+-@").find(name[first]) != string::npos)
        name = "'" + name;
    string result = "\"";
    for (char c : name) {
        if (c == '"') result += '"';
        result += c;
    }
    return result + "\"";
}

void exportToCSV(const vector<Subscription> &subs) {
    ofstream file(CSV_FILE);
    if (!file) throw SubscriptionException("Cannot create CSV file.");
    file << "ID,Platform,Monthly Cost,Annual Cost\n";
    double total = 0;
    for (const Subscription &s : subs) {
        file << s.getID() << ',' << csvName(s.getName()) << ','
             << s.getPrice() << ',' << s.getPrice() * 12.0 << '\n';
        total += s.getPrice();
    }
    file << ",Total," << total << ',' << total * 12 << '\n';
    file.close();
    if (!file) throw SubscriptionException("CSV export failed.");
    cout << "CSV exported successfully: " << CSV_FILE << endl;
}

int main() {
    RecordStore<Subscription> store;
    vector<Subscription> &subs = store.getRecords();
    if (!loadSubscriptions(subs)) return 1;
    int choice;
    do {
        cout << "\nPERSONAL DIGITAL SUBSCRIPTION AUDITOR - CA4\n"
             << "1. Add Subscription\n2. View All Subscriptions\n3. Search Subscription\n"
             << "4. Update Subscription\n5. Display Total Subscriptions\n"
             << "6. Delete Subscription\n7. Sort Subscriptions by Price\n"
             << "8. Count Subscriptions Above Price\n9. Export to CSV\n10. Exit\n";
        choice = readInteger("Enter your choice: ");
        if (!cin) break;
        try {
            switch (choice) {
                case 1:
                    if (store.full()) throw SubscriptionException("Storage is full!");
                    addSubscription(subs); break;
                case 2: viewSubscriptions(subs); break;
                case 3: searchSubscription(subs); break;
                case 4: updateSubscription(subs); break;
                case 5: Subscription::displayTotalSubscriptions(); break;
                case 6: deleteSubscription(subs); break;
                case 7: sortSubscriptions(subs); break;
                case 8: countExpensive(subs); break;
                case 9: exportToCSV(subs); break;
                case 10: cout << "Thank you!\n"; break;
                default: throw SubscriptionException("Invalid choice!");
            }
        } catch (const SubscriptionException &e) {
            cout << "Error: " << e.what() << endl;
        }
    } while (choice != 10 && cin);
    return 0;
}
