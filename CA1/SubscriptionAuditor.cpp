#include <iostream>
#include <string>
using namespace std;

class Subscription {
private:
    int subscriptionID;
    string platformName;
    float monthlyPrice;

    static int totalSubscriptions;

public:

    // Set subscription details
    void setDetails(int id, const string &name, float price) {
        this->subscriptionID = id;
        this->platformName = name;
        this->monthlyPrice = price;

        totalSubscriptions++;
    }

    // Inline getter function
    inline float getPrice() const {
        return monthlyPrice;
    }

    int getID() const {
        return subscriptionID;
    }

    // Friend function
    friend void displaySubscriptionDetails(const Subscription &s);

    // Static member function
    static void displayTotalSubscriptions() {
        cout << "\nTotal subscriptions added: "
             << totalSubscriptions << endl;
    }
};

// Initialize static data member
int Subscription::totalSubscriptions = 0;


// Friend function to display subscription details
void displaySubscriptionDetails(const Subscription &s) {
    cout << "\nSubscription ID: " << s.subscriptionID << endl;
    cout << "Platform Name: " << s.platformName << endl;
    cout << "Monthly Price: Rs. " << s.monthlyPrice << endl;
}


// Read integer input
int readInteger(string message) {
    int value;

    while (true) {
        cout << message;

        if (cin >> value) {
            return value;
        }

        cout << "Invalid input! Please enter a number.\n";

        cin.clear();
        cin.ignore(1000, '\n');
    }
}


// Read price input
float readPrice() {
    float price;

    while (true) {
        cout << "Enter monthly price: Rs. ";

        if (cin >> price && price > 0) {
            return price;
        }

        cout << "Invalid price! Please enter a positive number.\n";

        cin.clear();
        cin.ignore(1000, '\n');
    }
}


// Read platform name
string readPlatformName() {
    string name;

    while (true) {
        cout << "Enter platform name: ";
        getline(cin, name);

        if (name != "") {
            return name;
        }

        cout << "Platform name cannot be empty!\n";
    }
}


// Add a new subscription
void addSubscription(Subscription subs[], int &count) {

    if (count >= 50) {
        cout << "\nSubscription storage is full!\n";
        return;
    }

    int id = readInteger("\nEnter subscription ID: ");

    if (id <= 0) {
        cout << "Subscription ID must be positive!\n";
        return;
    }

    // Check for duplicate ID
    for (int i = 0; i < count; i++) {
        if (subs[i].getID() == id) {
            cout << "This subscription ID already exists!\n";
            return;
        }
    }

    cin.ignore(1000, '\n');

    string name = readPlatformName();

    float price = readPrice();

    // Pointer to object
    Subscription *ptr = &subs[count];

    ptr->setDetails(id, name, price);

    count++;

    cout << "\nSubscription added successfully!\n";
}


// Display all subscriptions
void viewSubscriptions(Subscription subs[], int count) {

    if (count == 0) {
        cout << "\nNo subscriptions available!\n";
        return;
    }

    // Pointer to the first object
    Subscription *ptr = subs;

    cout << "\n========== SUBSCRIPTION DETAILS ==========\n";

    // Pointer arithmetic
    for (int i = 0; i < count; i++) {
        displaySubscriptionDetails(*(ptr + i));
    }
}


// Main function
int main() {

    // Array of 50 objects
    Subscription subs[50];

    int count = 0;
    int choice;

    do {
        cout << "\n====================================\n";
        cout << " PERSONAL DIGITAL SUBSCRIPTION AUDITOR\n";
        cout << "====================================\n";

        cout << "1. Add Subscription\n";
        cout << "2. View All Subscriptions\n";
        cout << "3. Display Total Subscriptions\n";
        cout << "4. Exit\n";

        choice = readInteger("\nEnter your choice: ");

        switch (choice) {

            case 1:
                addSubscription(subs, count);
                break;

            case 2:
                viewSubscriptions(subs, count);
                break;

            case 3:
                Subscription::displayTotalSubscriptions();
                break;

            case 4:
                cout << "\nThank you for using the application!\n";
                break;

            default:
                cout << "\nInvalid choice! Please try again.\n";
        }

    } while (choice != 4);

    return 0;
}