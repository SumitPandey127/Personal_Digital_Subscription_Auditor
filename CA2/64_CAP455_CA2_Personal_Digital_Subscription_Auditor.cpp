#include <iostream>
#include <string>
#include <fstream>
using namespace std;

const int MAX_SUBSCRIPTIONS = 50;
const int MAX_NAME_LENGTH = 59;

// VS Code currently runs this source from C:\CPP\src\CA2.
// Go up two folders to reach C:\CPP\data\subscriptions.dat.
const char DATA_FILE[] = "../../data/subscriptions.dat";

// A binary file needs a fixed-size record (do not write std::string directly).
struct SubscriptionRecord {
    int subscriptionID;
    char platformName[60];
    float monthlyPrice;
};

class Subscription {
private:
    int subscriptionID;
    string platformName;
    float monthlyPrice;
    static int totalSubscriptions;

public:
    // Default constructor with initializer list.
    Subscription() : subscriptionID(0), platformName(""), monthlyPrice(0.0f) {
    }

    // Parameterized constructor; price has a default argument.
    Subscription(int id, const string &name, float price = 0.0f)
        : subscriptionID(id), platformName(name), monthlyPrice(price) {
    }

    // Copy constructor.
    Subscription(const Subscription &other)
        : subscriptionID(other.subscriptionID),
          platformName(other.platformName),
          monthlyPrice(other.monthlyPrice) {
    }

    // Destructor.
    ~Subscription() {
    }

    // CA1 function using the this pointer.
    void setDetails(int id, const string &name, float price) {
        this->subscriptionID = id;
        this->platformName = name;
        this->monthlyPrice = price;
    }

    inline float getPrice() const {
        return monthlyPrice;
    }

    int getID() const {
        return subscriptionID;
    }

    // Convert an object to a fixed-size record for the binary file.
    void toRecord(SubscriptionRecord &record) const {
        record.subscriptionID = subscriptionID;
        record.monthlyPrice = monthlyPrice;

        int i = 0;
        while (i < MAX_NAME_LENGTH && i < (int)platformName.length()) {
            record.platformName[i] = platformName[i];
            i++;
        }
        record.platformName[i] = '\0';
    }

    // Restore the object after reading a binary record.
    void fromRecord(const SubscriptionRecord &record) {
        setDetails(record.subscriptionID, record.platformName,
                   record.monthlyPrice);
    }

    friend void displaySubscriptionDetails(const Subscription &s);

    // Static count reflects the records saved and loaded, not function calls.
    static void setTotalSubscriptions(int total) {
        totalSubscriptions = total;
    }

    static void displayTotalSubscriptions() {
        cout << "\nTotal subscriptions added: "
             << totalSubscriptions << endl;
    }
};

int Subscription::totalSubscriptions = 0;

void displaySubscriptionDetails(const Subscription &s) {
    cout << "\nSubscription ID: " << s.subscriptionID << endl;
    cout << "Platform Name: " << s.platformName << endl;
    cout << "Monthly Price: Rs. " << s.monthlyPrice << endl;
}

int readInteger(const string &message) {
    int value;
    while (true) {
        cout << message;
        if (cin >> value) {
            cin.ignore(1000, '\n');
            return value;
        }
        cout << "Invalid input! Please enter a number.\n";
        cin.clear();
        cin.ignore(1000, '\n');
    }
}

float readPrice() {
    float price;
    while (true) {
        cout << "Enter monthly price: Rs. ";
        if (cin >> price && price > 0) {
            cin.ignore(1000, '\n');
            return price;
        }
        cout << "Invalid price! Please enter a positive number.\n";
        cin.clear();
        cin.ignore(1000, '\n');
    }
}

string readPlatformName() {
    string name;
    while (true) {
        cout << "Enter platform name: ";
        getline(cin, name);

        bool hasText = false;
        for (int i = 0; i < (int)name.length(); i++) {
            if (name[i] != ' ' && name[i] != '\t') {
                hasText = true;
                break;
            }
        }
        if (hasText && name.length() <= MAX_NAME_LENGTH) {
            return name;
        }
        cout << "Platform name must contain text and be at most 59 characters.\n";
    }
}

// CA2: load subscriptions from the binary file when the program starts.
void loadSubscriptions(Subscription subs[], int &count) {
    fstream file(DATA_FILE, ios::in | ios::binary);
    count = 0;

    if (!file) {
        cout << "\nNo saved subscriptions found, or data folder is not accessible.\n";
        Subscription::setTotalSubscriptions(0);
        return;
    }

    SubscriptionRecord record = {};
    while (count < MAX_SUBSCRIPTIONS &&
           file.read((char *)&record, sizeof(record))) {
        record.platformName[MAX_NAME_LENGTH] = '\0';
        subs[count].fromRecord(record);
        count++;
    }
    file.close();
    Subscription::setTotalSubscriptions(count);
    cout << "\nLoaded " << count << " subscription(s) from binary file.\n";
}

void addSubscription(Subscription subs[], int &count) {
    if (count >= MAX_SUBSCRIPTIONS) {
        cout << "\nSubscription storage is full!\n";
        return;
    }

    int id = readInteger("\nEnter subscription ID: ");
    if (id <= 0) {
        cout << "Subscription ID must be positive!\n";
        return;
    }

    for (int i = 0; i < count; i++) {
        if (subs[i].getID() == id) {
            cout << "This subscription ID already exists!\n";
            return;
        }
    }

    string name = readPlatformName();
    float price = readPrice();

    // Demonstrate parameterized and copy constructors.
    Subscription newSub(id, name, price);
    Subscription copiedSub(newSub);

    SubscriptionRecord record = {};
    copiedSub.toRecord(record);

    fstream file(DATA_FILE, ios::out | ios::app | ios::binary);
    if (!file) {
        cout << "Could not save subscription. Check the data folder path.\n";
        return;
    }

    file.write((char *)&record, sizeof(record));
    file.flush();
    if (!file) {
        cout << "Error writing the binary file!\n";
        file.close();
        return;
    }
    file.close();

    // Retain the pointer-to-object concept from CA1.
    Subscription *ptr = &subs[count];
    ptr->setDetails(id, name, price);
    count++;
    Subscription::setTotalSubscriptions(count);
    cout << "\nSubscription added and saved successfully!\n";
}

void viewSubscriptions(Subscription subs[], int count) {
    if (count == 0) {
        cout << "\nNo subscriptions available!\n";
        return;
    }

    cout << "\n========== SUBSCRIPTION DETAILS ==========\n";
    Subscription *ptr = subs;
    for (int i = 0; i < count; i++) {
        displaySubscriptionDetails(*(ptr + i));
    }
}

// Search a fixed-size record in the binary file using seekg().
void searchSubscription() {
    int id = readInteger("\nEnter subscription ID to search: ");
    fstream file(DATA_FILE, ios::in | ios::binary);
    if (!file) {
        cout << "Unable to open subscription data file.\n";
        return;
    }

    SubscriptionRecord record = {};
    bool found = false;
    int position = 0;

    while (true) {
        file.seekg(position * sizeof(record), ios::beg);
        if (!file.read((char *)&record, sizeof(record))) {
            break;
        }
        record.platformName[MAX_NAME_LENGTH] = '\0';
        if (record.subscriptionID == id) {
            Subscription result;
            result.fromRecord(record);
            cout << "\nSubscription found:\n";
            displaySubscriptionDetails(result);
            found = true;
            break;
        }
        position++;
    }
    file.close();

    if (!found) {
        cout << "\nSubscription not found!\n";
    }
}

// Update a record in place using seekg() and seekp().
void updateSubscription(Subscription subs[], int count) {
    int id = readInteger("\nEnter subscription ID to update: ");
    fstream file(DATA_FILE, ios::in | ios::out | ios::binary);
    if (!file) {
        cout << "Unable to open subscription data file.\n";
        return;
    }

    SubscriptionRecord record = {};
    int position = -1;
    for (int i = 0; i < count; i++) {
        file.seekg(i * sizeof(record), ios::beg);
        if (!file.read((char *)&record, sizeof(record))) {
            break;
        }
        if (record.subscriptionID == id) {
            position = i;
            break;
        }
    }

    if (position == -1) {
        cout << "\nSubscription not found!\n";
        file.close();
        return;
    }

    cout << "Enter updated subscription details:\n";
    string name = readPlatformName();
    float price = readPrice();

    Subscription updated(id, name, price);
    SubscriptionRecord updatedRecord = {};
    updated.toRecord(updatedRecord);

    file.clear();
    file.seekp(position * sizeof(updatedRecord), ios::beg);
    file.write((char *)&updatedRecord, sizeof(updatedRecord));
    file.flush();

    if (!file) {
        cout << "Error updating the binary file!\n";
        file.close();
        return;
    }
    file.close();

    subs[position].setDetails(id, name, price);
    cout << "\nSubscription updated and saved successfully!\n";
}

int main() {
    Subscription subs[MAX_SUBSCRIPTIONS];
    int count = 0;
    int choice;

    loadSubscriptions(subs, count);

    do {
        cout << "\n====================================\n";
        cout << " PERSONAL DIGITAL SUBSCRIPTION AUDITOR\n";
        cout << "====================================\n";
        cout << "1. Add Subscription\n";
        cout << "2. View All Subscriptions\n";
        cout << "3. Search Subscription\n";
        cout << "4. Update Subscription\n";
        cout << "5. Display Total Subscriptions\n";
        cout << "6. Exit\n";

        choice = readInteger("\nEnter your choice: ");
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
                cout << "\nThank you for using the application!\n";
                break;
            default:
                cout << "\nInvalid choice! Please try again.\n";
        }
    } while (choice != 6);
    return 0;
}
