/*
 MINI BANK MANAGEMENT SYSTEM
 Language: C (C99)
 Runs on: OnlineGDB and VS Code with GCC/MinGW

 EDUCATIONAL DEMO ONLY:
 - OTP is simulated and printed on the console.
 - Password/PIN hashing below is a simple demonstration hash, NOT production security.
 - Admin approval code is a demo code. Do not use this program for real banking.
 - Twilio SMS will be added in a later version through a separate integration.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_ACCOUNTS 100
#define MAX_STACK 100
#define MAX_QUEUE 100
#define DATA_FILE "bank_data.txt"
#define TX_FILE "transactions.txt"
#define ADMIN_CODE "1234"   /* Demo only: change before classroom demonstration */

typedef struct Transaction {
    char type[20];
    double amount;
    char date[20];
    int otherAccount;
    struct Transaction *next;
} Transaction;

typedef struct {
    int accountNo;
    char username[50];
    char mobile[20];
    unsigned long passwordHash;
    unsigned long recoveryHash;
    unsigned long pinHash;
    double balance;
    Transaction *history;
} Account;

typedef struct {
    char type[20];
    int accountNo;
    double amount;
} StackItem;

typedef struct {
    int fromAccount;
    int toAccount;
    double amount;
} TransferRequest;

Account accounts[MAX_ACCOUNTS];
int accountCount = 0;

StackItem actionStack[MAX_STACK];
int stackTop = -1;

TransferRequest requestQueue[MAX_QUEUE];
int front = 0, rear = -1, queueCount = 0;

void clearInput(void);
void readLine(const char *prompt, char *buffer, size_t size);
int readInt(const char *prompt);
double readAmount(const char *prompt);
void getDateTime(char *buffer, size_t size);
unsigned long hashText(const char *text);
int generateOTP(void);
int verifyOTP(const char *mobile);
int findAccount(int accountNo);
int findAccountByMobile(const char *mobile);
void addTransaction(int index, const char *type, double amount, int otherAccount);
void pushAction(const char *type, int accountNo, double amount);
void showRecentActions(void);
void enqueueTransfer(int from, int to, double amount);
int dequeueTransfer(TransferRequest *request);
void saveData(void);
void loadData(void);
void freeHistory(void);
void createAccount(void);
int login(void);
void accountMenu(int index);
void deposit(int index);
void withdraw(int index);
void checkBalance(int index);
void showHistory(int index);
void transferMoney(int index);
void forgotUsername(void);
void forgotPassword(void);
void accountRecovery(void);
void processTransferQueue(void);

void clearInput(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) { }
}

void readLine(const char *prompt, char *buffer, size_t size) {
    size_t len;
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        clearInput();
    }
}

int readInt(const char *prompt) {
    char line[80], *end;
    long value;
    while (1) {
        readLine(prompt, line, sizeof(line));
        value = strtol(line, &end, 10);
        while (*end && isspace((unsigned char)*end)) end++;
        if (line[0] != '\0' && *end == '\0') return (int)value;
        printf("Please enter a valid number.\n");
    }
}

double readAmount(const char *prompt) {
    char line[80], *end;
    double value;
    while (1) {
        readLine(prompt, line, sizeof(line));
        value = strtod(line, &end);
        while (*end && isspace((unsigned char)*end)) end++;
        if (line[0] != '\0' && *end == '\0' && value > 0.0) return value;
        printf("Please enter a valid amount greater than zero.\n");
    }
}

void getDateTime(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (local) strftime(buffer, size, "%Y-%m-%d %H:%M:%S", local);
    else snprintf(buffer, size, "Date unavailable");
}

/* Demonstration hash only. Use a modern password KDF in real applications. */
unsigned long hashText(const char *text) {
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*text++) != 0)
        hash = ((hash << 5) + hash) + (unsigned long)c;
    return hash;
}

int generateOTP(void) {
    return 100000 + rand() % 900000;
}

int verifyOTP(const char *mobile) {
    int otp = generateOTP();
    char entered[30];
    printf("\n[SIMULATED SMS] OTP for mobile %s is: %06d\n", mobile, otp);
    readLine("Enter 6-digit OTP: ", entered, sizeof(entered));
    if (atoi(entered) == otp && strlen(entered) == 6) {
        printf("OTP verified successfully.\n");
        return 1;
    }
    printf("Incorrect OTP.\n");
    return 0;
}

int findAccount(int accountNo) {
    int i;
    for (i = 0; i < accountCount; i++)
        if (accounts[i].accountNo == accountNo) return i;
    return -1;
}

int findAccountByMobile(const char *mobile) {
    int i;
    for (i = 0; i < accountCount; i++)
        if (strcmp(accounts[i].mobile, mobile) == 0) return i;
    return -1;
}

void addTransaction(int index, const char *type, double amount, int otherAccount) {
    Transaction *node = (Transaction *)malloc(sizeof(Transaction));
    if (!node) {
        printf("Warning: transaction history could not be updated (memory issue).\n");
        return;
    }
    strncpy(node->type, type, sizeof(node->type) - 1);
    node->type[sizeof(node->type) - 1] = '\0';
    node->amount = amount;
    node->otherAccount = otherAccount;
    getDateTime(node->date, sizeof(node->date));
    node->next = accounts[index].history;
    accounts[index].history = node;
}

void pushAction(const char *type, int accountNo, double amount) {
    if (stackTop == MAX_STACK - 1) {
        int i;
        for (i = 1; i < MAX_STACK; i++) actionStack[i - 1] = actionStack[i];
        stackTop--;
    }
    stackTop++;
    strncpy(actionStack[stackTop].type, type, sizeof(actionStack[stackTop].type) - 1);
    actionStack[stackTop].type[sizeof(actionStack[stackTop].type) - 1] = '\0';
    actionStack[stackTop].accountNo = accountNo;
    actionStack[stackTop].amount = amount;
}

void showRecentActions(void) {
    int i, shown = 0;
    printf("\n--- Recent System Actions (Stack: newest first) ---\n");
    for (i = stackTop; i >= 0 && shown < 10; i--, shown++)
        printf("%s | Account: %d | Amount: %.2f\n",
               actionStack[i].type, actionStack[i].accountNo, actionStack[i].amount);
    if (shown == 0) printf("No actions recorded yet.\n");
}

void enqueueTransfer(int from, int to, double amount) {
    if (queueCount == MAX_QUEUE) {
        printf("Transfer request queue is full.\n");
        return;
    }
    rear = (rear + 1) % MAX_QUEUE;
    requestQueue[rear].fromAccount = from;
    requestQueue[rear].toAccount = to;
    requestQueue[rear].amount = amount;
    queueCount++;
}

int dequeueTransfer(TransferRequest *request) {
    if (queueCount == 0) return 0;
    *request = requestQueue[front];
    front = (front + 1) % MAX_QUEUE;
    queueCount--;
    return 1;
}

void saveData(void) {
    FILE *fp = fopen(DATA_FILE, "w");
    FILE *tf;
    int i;
    Transaction *t;
    if (!fp) {
        printf("Could not save account data. Check folder permissions.\n");
        return;
    }
    fprintf(fp, "%d\n", accountCount);
    for (i = 0; i < accountCount; i++) {
        Account *a = &accounts[i];
        fprintf(fp, "%d|%s|%s|%lu|%lu|%lu|%.2f\n",
                a->accountNo, a->username, a->mobile,
                a->passwordHash, a->recoveryHash, a->pinHash, a->balance);
    }
    fclose(fp);

    tf = fopen(TX_FILE, "w");
    if (!tf) {
        printf("Account data saved, but transaction history could not be saved.\n");
        return;
    }
    for (i = 0; i < accountCount; i++) {
        for (t = accounts[i].history; t != NULL; t = t->next) {
            fprintf(tf, "%d|%s|%.2f|%s|%d\n", accounts[i].accountNo,
                    t->type, t->amount, t->date, t->otherAccount);
        }
    }
    fclose(tf);
}

void loadData(void) {
    FILE *fp = fopen(DATA_FILE, "r");
    FILE *tf;
    int count, i;
    char line[300];
    if (!fp) return;
    if (fscanf(fp, "%d\n", &count) != 1) {
        fclose(fp);
        return;
    }
    if (count < 0 || count > MAX_ACCOUNTS) count = 0;
    for (i = 0; i < count; i++) {
        Account a;
        if (!fgets(line, sizeof(line), fp)) break;
        if (sscanf(line, "%d|%49[^|]|%19[^|]|%lu|%lu|%lu|%lf",
                   &a.accountNo, a.username, a.mobile, &a.passwordHash,
                   &a.recoveryHash, &a.pinHash, &a.balance) == 7) {
            a.history = NULL;
            accounts[accountCount++] = a;
        }
    }
    fclose(fp);

    tf = fopen(TX_FILE, "r");
    if (!tf) return;
    while (fgets(line, sizeof(line), tf)) {
        int accNo, other;
        char type[20], date[20];
        double amount;
        int index;
        if (sscanf(line, "%d|%19[^|]|%lf|%19[^|]|%d",
                   &accNo, type, &amount, date, &other) == 5) {
            Transaction *node;
            index = findAccount(accNo);
            if (index < 0) continue;
            node = (Transaction *)malloc(sizeof(Transaction));
            if (!node) break;
            strcpy(node->type, type);
            strcpy(node->date, date);
            node->amount = amount;
            node->otherAccount = other;
            node->next = accounts[index].history;
            accounts[index].history = node;
        }
    }
    fclose(tf);
}

void freeHistory(void) {
    int i;
    for (i = 0; i < accountCount; i++) {
        Transaction *t = accounts[i].history;
        while (t) {
            Transaction *next = t->next;
            free(t);
            t = next;
        }
        accounts[i].history = NULL;
    }
}

void createAccount(void) {
    Account a;
    char password[50], recovery[50], pin[20], confirm[50];
    if (accountCount >= MAX_ACCOUNTS) {
        printf("Maximum account limit reached.\n");
        return;
    }
    printf("\n========== CREATE NEW ACCOUNT ==========\n");
    readLine("Choose username (no | character): ", a.username, sizeof(a.username));
    if (strlen(a.username) < 3 || strchr(a.username, '|')) {
        printf("Username must contain at least 3 characters and cannot contain |.\n");
        return;
    }
    {
        int i;
        for (i = 0; i < accountCount; i++) {
            if (strcmp(accounts[i].username, a.username) == 0) {
                printf("Username already exists.\n");
                return;
            }
        }
    }
    readLine("Enter mobile number (include country code, e.g. +91...): ",
             a.mobile, sizeof(a.mobile));
    if (strlen(a.mobile) < 10 || strchr(a.mobile, '|')) {
        printf("Please enter a valid mobile number.\n");
        return;
    }
    if (!verifyOTP(a.mobile)) return;

    readLine("Create password: ", password, sizeof(password));
    readLine("Confirm password: ", confirm, sizeof(confirm));
    if (strlen(password) < 4 || strcmp(password, confirm) != 0) {
        printf("Password mismatch or too short (minimum 4 characters for this demo).\n");
        return;
    }
    readLine("Create hidden recovery password (keep it secret): ", recovery, sizeof(recovery));
    if (strlen(recovery) < 4) {
        printf("Recovery password must be at least 4 characters.\n");
        return;
    }
    readLine("Create 4-digit security PIN: ", pin, sizeof(pin));
    if (strlen(pin) != 4 || strspn(pin, "0123456789") != 4) {
        printf("PIN must be exactly 4 digits.\n");
        return;
    }

    a.accountNo = 100001 + accountCount;
    a.passwordHash = hashText(password);
    a.recoveryHash = hashText(recovery);
    a.pinHash = hashText(pin);
    a.balance = 0.0;
    a.history = NULL;
    accounts[accountCount++] = a;
    addTransaction(accountCount - 1, "AccountOpen", 0.0, 0);
    pushAction("AccountCreated", a.accountNo, 0.0);
    saveData();
    printf("\nAccount created successfully!\nYour account number is: %d\n", a.accountNo);
    printf("Please remember your account number, username and PIN.\n");
}

int login(void) {
    char username[50], password[50], mobile[20];
    int i;
    unsigned long enteredHash;
    printf("\n========== CUSTOMER LOGIN ==========\n");
    readLine("Username: ", username, sizeof(username));
    readLine("Password: ", password, sizeof(password));
    enteredHash = hashText(password);
    for (i = 0; i < accountCount; i++) {
        if (strcmp(accounts[i].username, username) == 0 &&
            accounts[i].passwordHash == enteredHash) {
            strcpy(mobile, accounts[i].mobile);
            printf("Password verified. Mobile OTP verification required.\n");
            if (verifyOTP(mobile)) {
                printf("Login successful. Welcome, %s!\n", accounts[i].username);
                pushAction("Login", accounts[i].accountNo, 0.0);
                return i;
            }
            return -1;
        }
    }
    printf("Invalid username or password.\n");
    return -1;
}

void deposit(int index) {
    double amount = readAmount("Enter deposit amount: ");
    accounts[index].balance += amount;
    addTransaction(index, "Deposit", amount, 0);
    pushAction("Deposit", accounts[index].accountNo, amount);
    saveData();
    printf("Deposit successful. Updated balance: %.2f\n", accounts[index].balance);
}

void withdraw(int index) {
    char pin[20];
    double amount;
    readLine("Enter 4-digit security PIN: ", pin, sizeof(pin));
    if (hashText(pin) != accounts[index].pinHash || strlen(pin) != 4) {
        printf("Incorrect security PIN.\n");
        return;
    }
    amount = readAmount("Enter withdrawal amount: ");
    if (amount > accounts[index].balance) {
        printf("Insufficient balance. Available balance: %.2f\n", accounts[index].balance);
        return;
    }
    accounts[index].balance -= amount;
    addTransaction(index, "Withdraw", amount, 0);
    pushAction("Withdraw", accounts[index].accountNo, amount);
    saveData();
    printf("Withdrawal successful. Remaining balance: %.2f\n", accounts[index].balance);
}

void checkBalance(int index) {
    printf("\nAccount Number: %d\nAvailable Balance: %.2f\n",
           accounts[index].accountNo, accounts[index].balance);
}

void showHistory(int index) {
    Transaction *t = accounts[index].history;
    printf("\n========== TRANSACTION HISTORY ==========\n");
    if (!t) {
        printf("No transactions available.\n");
        return;
    }
    while (t) {
        printf("%-12s | Amount: %10.2f | Date: %s",
               t->type, t->amount, t->date);
        if (t->otherAccount != 0) printf(" | Other account: %d", t->otherAccount);
        printf("\n");
        t = t->next;
    }
}

void transferMoney(int index) {
    int receiver, receiverIndex;
    double amount;
    char pin[20], confirm[10];
    receiver = readInt("Enter receiver account number: ");
    receiverIndex = findAccount(receiver);
    if (receiverIndex < 0 || receiverIndex == index) {
        printf("Invalid receiver account number.\n");
        return;
    }
    amount = readAmount("Enter transfer amount: ");
    printf("Transfer summary: %.2f from account %d to account %d\n",
           amount, accounts[index].accountNo, receiver);
    readLine("Type YES to confirm transfer: ", confirm, sizeof(confirm));
    if (strcmp(confirm, "YES") != 0) {
        printf("Transfer cancelled.\n");
        return;
    }
    readLine("Enter 4-digit security PIN: ", pin, sizeof(pin));
    if (strlen(pin) != 4 || hashText(pin) != accounts[index].pinHash) {
        printf("Incorrect security PIN. Transfer cancelled.\n");
        return;
    }
    if (amount > accounts[index].balance) {
        printf("Insufficient balance. Transfer not processed.\n");
        return;
    }
    enqueueTransfer(accounts[index].accountNo, receiver, amount);
    processTransferQueue();
}

void processTransferQueue(void) {
    TransferRequest request;
    while (dequeueTransfer(&request)) {
        int fromIndex = findAccount(request.fromAccount);
        int toIndex = findAccount(request.toAccount);
        if (fromIndex < 0 || toIndex < 0 || fromIndex == toIndex) {
            printf("Queued transfer rejected: invalid account.\n");
            continue;
        }
        if (request.amount <= 0 || request.amount > accounts[fromIndex].balance) {
            printf("Queued transfer rejected: insufficient balance.\n");
            continue;
        }
        accounts[fromIndex].balance -= request.amount;
        accounts[toIndex].balance += request.amount;
        addTransaction(fromIndex, "TransferOut", request.amount, request.toAccount);
        addTransaction(toIndex, "TransferIn", request.amount, request.fromAccount);
        pushAction("Transfer", request.fromAccount, request.amount);
        saveData();
        printf("Transfer successful! New balance: %.2f\n", accounts[fromIndex].balance);
    }
}

void forgotUsername(void) {
    char mobile[20];
    int index;
    readLine("Enter registered mobile number: ", mobile, sizeof(mobile));
    index = findAccountByMobile(mobile);
    if (index < 0) {
        printf("No account found for this mobile number.\n");
        return;
    }
    if (verifyOTP(mobile))
        printf("Your username is: %s\n", accounts[index].username);
}

void forgotPassword(void) {
    char mobile[20], recovery[50], newPassword[50], confirm[50];
    int index;
    readLine("Enter registered mobile number: ", mobile, sizeof(mobile));
    index = findAccountByMobile(mobile);
    if (index < 0) {
        printf("No account found for this mobile number.\n");
        return;
    }
    if (!verifyOTP(mobile)) return;
    readLine("Enter your hidden recovery password: ", recovery, sizeof(recovery));
    if (hashText(recovery) != accounts[index].recoveryHash) {
        printf("Recovery password incorrect. Try account recovery instead.\n");
        return;
    }
    readLine("Enter new password: ", newPassword, sizeof(newPassword));
    readLine("Confirm new password: ", confirm, sizeof(confirm));
    if (strlen(newPassword) < 4 || strcmp(newPassword, confirm) != 0) {
        printf("Password mismatch or too short.\n");
        return;
    }
    accounts[index].passwordHash = hashText(newPassword);
    saveData();
    printf("Password changed successfully.\n");
}

void accountRecovery(void) {
    char mobile[20], answer[20], admin[30], newPassword[50], confirm[50];
    int index;
    readLine("Enter registered mobile number: ", mobile, sizeof(mobile));
    index = findAccountByMobile(mobile);
    if (index < 0) {
        printf("No account found for this mobile number. Please visit your bank (demo message).\n");
        return;
    }
    if (!verifyOTP(mobile)) return;
    printf("\nSimulated face verification: look at the camera (demo only).\n");
    readLine("Type MATCH to simulate a successful face check: ", answer, sizeof(answer));
    if (strcmp(answer, "MATCH") != 0) {
        printf("Face verification failed. Please visit your bank.\n");
        return;
    }
    printf("Face check passed. Admin approval is required.\n");
    readLine("Enter demo admin approval code: ", admin, sizeof(admin));
    if (strcmp(admin, ADMIN_CODE) != 0) {
        printf("Admin did not approve recovery. Please visit your bank.\n");
        return;
    }
    readLine("Enter new password: ", newPassword, sizeof(newPassword));
    readLine("Confirm new password: ", confirm, sizeof(confirm));
    if (strlen(newPassword) < 4 || strcmp(newPassword, confirm) != 0) {
        printf("Password mismatch or too short.\n");
        return;
    }
    accounts[index].passwordHash = hashText(newPassword);
    saveData();
    printf("Account recovery successful. Please log in with your new password.\n");
}

void accountMenu(int index) {
    int choice;
    do {
        printf("\n========== CUSTOMER MENU ==========\n");
        printf("Welcome, %s | Account: %d\n", accounts[index].username, accounts[index].accountNo);
        printf("1. Deposit Money\n");
        printf("2. Withdraw Money\n");
        printf("3. Check Balance\n");
        printf("4. Transfer Money\n");
        printf("5. Transaction History\n");
        printf("6. Logout\n");
        choice = readInt("Enter choice: ");
        switch (choice) {
            case 1: deposit(index); break;
            case 2: withdraw(index); break;
            case 3: checkBalance(index); break;
            case 4: transferMoney(index); break;
            case 5: showHistory(index); break;
            case 6: printf("Logged out successfully.\n"); break;
            default: printf("Invalid choice. Try again.\n");
        }
    } while (choice != 6);
}

int main(void) {
    int choice, index;
    srand((unsigned int)time(NULL));
    loadData();
    printf("============================================\n");
    printf("       MINI BANK MANAGEMENT SYSTEM\n");
    printf("============================================\n");
    do {
        printf("\n--------------- MAIN MENU ---------------\n");
        printf("1. Create New Account\n");
        printf("2. Customer Login\n");
        printf("3. Forgot Username\n");
        printf("4. Forgot Password\n");
        printf("5. Account Recovery (Face Demo + Admin)\n");
        printf("6. Show Recent System Actions (Stack)\n");
        printf("7. Exit\n");
        choice = readInt("Enter your choice: ");
        switch (choice) {
            case 1: createAccount(); break;
            case 2:
                index = login();
                if (index >= 0) accountMenu(index);
                break;
            case 3: forgotUsername(); break;
            case 4: forgotPassword(); break;
            case 5: accountRecovery(); break;
            case 6: showRecentActions(); break;
            case 7:
                saveData();
                printf("Thank you for using Mini Bank Management System.\n");
                break;
            default: printf("Invalid choice. Please select 1-7.\n");
        }
    } while (choice != 7);

    freeHistory();
    return 0;
}
