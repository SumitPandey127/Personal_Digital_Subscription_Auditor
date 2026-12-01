#include <iostream>
#include <string>
#include <fstream>
#include <cstdio>
using namespace std;

const int MAX_SUBSCRIPTIONS = 50;
const int MAX_NAME_LENGTH = 59;
// Use the same data folder as CA2, even when VS Code runs from Downloads.
#ifndef SUBSCRIPTION_DATA_FOLDER
#define SUBSCRIPTION_DATA_FOLDER "C:/CPP/data/"
#endif
const string DATA_FOLDER = SUBSCRIPTION_DATA_FOLDER;
const string DATA_FILE = DATA_FOLDER + "subscriptions.dat";
const string TEMP_FILE = DATA_FOLDER + "subscriptions.tmp";
const string BACKUP_FILE = DATA_FOLDER + "subscriptions.bak";

// Same fixed-size binary record as CA2.
struct SubscriptionRecord {
    int subscriptionID;
    char platformName[60];
    float monthlyPrice;
};

bool validEnding(const string &line) {
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] != ' ' && line[i] != '\t' && line[i] != '\r') {
            return false;
        }
    }
    return true;
}
// Input validation using the same stream functions as CA2
int readInteger(const string &message, istream &in = cin) {
    int value;
    string remaining;
    while (true) {
        cout << message;
        if (in >> value) {
            getline(in, remaining);
            if (validEnding(remaining)) return value;
        } else {
            if (in.eof()) return 0;
            in.clear();
            getline(in, remaining);
        }
        if (!in) return 0;
        cout << "Invalid input! Enter a number.\n";
    }
}

float readPrice(istream &in = cin) {
    float price;
    string remaining;
    while (true) {
        cout << "Enter monthly price: Rs. ";
        if (in >> price) {
            getline(in, remaining);
            if (price > 0 && validEnding(remaining)) return price;
        } else {
            if (in.eof()) return 0;
            in.clear();
            getline(in, remaining);
        }
        if (!in) return 0;
        cout << "Invalid price! Enter a positive number.\n";
    }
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

int findID(Subscription subs[], int count, int id) {
    Subscription key(id, "");
    for (int i = 0; i < count; i++)
        if (subs[i] == key) return i;
    return -1;
}

bool writeRecord(ostream &file, const Subscription &s) {
    SubscriptionRecord r = {};
    s.toRecord(r);
    file.write((char *)&r, sizeof(r));
    return (bool)file;
}

bool loadSubscriptions(Subscription subs[], int &count) {
   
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
    while (count < MAX_SUBSCRIPTIONS && file.read((char *)&r, sizeof(r))) {
        r.platformName[MAX_NAME_LENGTH] = '\0';
        if (r.subscriptionID <= 0 || !(r.monthlyPrice > 0) ||
            r.platformName[0] == '\0' || findID(subs, count, r.subscriptionID) != -1) {
            cout << "Invalid or duplicate record in data file. Check the original file.\n";
            return false;
        }
        subs[count].fromRecord(r);
        count++;
    }
    if (file.bad() || (file.gcount() != 0 && file.gcount() != sizeof(r))) {
        cout << "Incomplete binary record. Check the data file.\n";
        return false;
    }
    if (count == MAX_SUBSCRIPTIONS && file.peek() != EOF) {
        cout << "Data file exceeds capacity.\n";
        return false;
    }
    Subscription::setTotalSubscriptions(count);
    cout << "Loaded " << count << " subscription(s) from binary file.\n";
    if (count == 0) cout << "The data file is empty. Use option 1 to add a subscription.\n";
    return true;
}

void addSubscription(Subscription subs[], int &count) {
    if (count >= MAX_SUBSCRIPTIONS) {
        cout << "Storage is full!\n";
        return;
    }
    Subscription s;
    cin >> s;
    if (!cin) return;
    if (s.getID() <= 0) {
        cout << "Subscription ID must be positive!\n";
        return;
    }
    if (findID(subs, count, s.getID()) != -1) {
        cout << "This subscription ID already exists!\n";
        return;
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
    subs[count] = s;
    count++;
    Subscription::setTotalSubscriptions(count);
    cout << "Subscription added and saved successfully!\n";
}

void viewSubscriptions(Subscription subs[], int count) {
    if (count == 0) {
        cout << "\nNo subscriptions available!\n";
        return;
    }

    int cheapest = 0;
    float total = 0;

    for (int i = 0; i < count; i++) {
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


void searchSubscription() {
    int id = readInteger("Enter subscription ID to search: ");
    if (!cin) return;
    fstream file(DATA_FILE, ios::in | ios::binary);
    if (!file) {
        cout << "Unable to open subscription data file.\n";
        return;
    }
    SubscriptionRecord r = {};
    for (int pos = 0; file; pos++) {
        file.seekg(pos * sizeof(r), ios::beg);
        if (!file.read((char *)&r, sizeof(r))) break;
        if (r.subscriptionID == id) {
            r.platformName[MAX_NAME_LENGTH] = '\0';
            Subscription s;
            s.fromRecord(r);
            cout << "Subscription found:\n" << s << endl;
            return;
        }
    }
    cout << "Subscription not found!\n";
}


void updateSubscription(Subscription subs[], int count) {
    int pos = findID(subs, count, readInteger("Enter ID to update: "));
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

bool rewriteFile(Subscription subs[], int count, int skip) {
    ifstream backup(BACKUP_FILE, ios::binary);
    if (backup) return false;
    backup.close();
    ofstream file(TEMP_FILE, ios::binary | ios::trunc);
    for (int i = 0; i < count && file; i++)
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


void deleteSubscription(Subscription subs[], int &count) {
    int pos = findID(subs, count, readInteger("Enter ID to delete: "));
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
    if (!rewriteFile(subs, count, pos)) {
        cout << "File replacement failed.\n";
        return;
    }
    for (int i = pos; i < count - 1; i++) subs[i] = subs[i + 1];
    count--;
    Subscription::setTotalSubscriptions(count);
    cout << "Subscription deleted successfully!\n";
}


int main() {
    Subscription subs[MAX_SUBSCRIPTIONS];
    int count = 0;
    int choice;
    if (!loadSubscriptions(subs, count)) return 1;
    do {
        cout << "\nPERSONAL DIGITAL SUBSCRIPTION AUDITOR - CA3\n"
             << "1. Add Subscription\n2. View All Subscriptions\n3. Search Subscription\n"
             << "4. Update Subscription\n5. Display Total Subscriptions\n"
             << "6. Delete Subscription\n7. Exit\n";
        choice = readInteger("Enter your choice: ");
        if (!cin) break;
        switch (choice) {
            case 1:
                addSubscription(subs, count);
                break;
            case 2:
                viewSubscriptions(subs, count);
                break;
            case 3:
                searchSubscription();
                break;
            case 4:
                updateSubscription(subs, count);
                break;
            case 5:
                Subscription::displayTotalSubscriptions();
                break;
            case 6:
                deleteSubscription(subs, count);
                break;
            case 7:
                cout << "Thank you!\n";
                break;
            default:
                cout << "Invalid choice!\n";
        }
    } while (choice != 7 && cin);
    return 0;
}
