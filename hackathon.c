#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ITEMS 100
#define NAME_LEN  50

typedef struct {
    char  name[NAME_LEN];
    int   qty;
    float price;
    int   minLevel;   /* reorder when qty < minLevel */
} Item;

Item inv[MAX_ITEMS];
int  count = 0;

/* ---------- input helpers ---------- */
void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (!fgets(buf, size, stdin)) { buf[0] = '\0'; return; }
    buf[strcspn(buf, "\n")] = '\0';
}

int readInt(const char *prompt) {
    char buf[32];
    int v;
    while (1) {
        readLine(prompt, buf, sizeof buf);
        if (sscanf(buf, "%d", &v) == 1 && v >= 0) return v;
        printf("  Enter a non-negative whole number.\n");
    }
}

float readFloat(const char *prompt) {
    char buf[32];
    float v;
    while (1) {
        readLine(prompt, buf, sizeof buf);
        if (sscanf(buf, "%f", &v) == 1 && v >= 0) return v;
        printf("  Enter a non-negative number.\n");
    }
}

/* case-insensitive compare */
int ciEqual(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

/* case-insensitive substring test */
int ciContains(const char *text, const char *pat) {
    size_t n = strlen(text), m = strlen(pat);
    if (m == 0) return 1;
    for (size_t i = 0; i + m <= n; i++) {
        size_t j = 0;
        while (j < m && tolower((unsigned char)text[i + j]) == tolower((unsigned char)pat[j])) j++;
        if (j == m) return 1;
    }
    return 0;
}

int findByName(const char *name) {
    for (int i = 0; i < count; i++)
        if (ciEqual(inv[i].name, name)) return i;
    return -1;
}

void printHeader(void) {
    printf("%-20s %8s %10s %8s %12s\n", "Item", "Qty", "Price", "Min", "Value");
    printf("-------------------------------------------------------------\n");
}

void printItem(const Item *it) {
    printf("%-20s %8d %10.2f %8d %12.2f\n",
           it->name, it->qty, it->price, it->minLevel, it->qty * it->price);
}

/* ---------- features ---------- */
void addStock(void) {
    char name[NAME_LEN];
    readLine("Item name: ", name, sizeof name);
    if (name[0] == '\0') { printf("Name cannot be empty.\n"); return; }

    int idx = findByName(name);
    if (idx >= 0) {
        int add = readInt("Quantity to add: ");
        inv[idx].qty += add;
        printf("Updated %s: stock is now %d.\n", inv[idx].name, inv[idx].qty);
        return;
    }
    if (count == MAX_ITEMS) { printf("Inventory full.\n"); return; }

    Item *it = &inv[count];
    strncpy(it->name, name, NAME_LEN - 1);
    it->name[NAME_LEN - 1] = '\0';
    it->qty      = readInt("Quantity: ");
    it->price    = readFloat("Unit price: ");
    it->minLevel = readInt("Minimum level: ");
    count++;
    printf("Added new item %s.\n", it->name);
}

void sellStock(void) {
    char name[NAME_LEN];
    readLine("Item name: ", name, sizeof name);
    int idx = findByName(name);
    if (idx < 0) { printf("Item not found.\n"); return; }

    int sell = readInt("Quantity to sell: ");
    if (sell > inv[idx].qty) {
        printf("Insufficient stock. Only %d available.\n", inv[idx].qty);
        return;
    }
    inv[idx].qty -= sell;
    printf("Sold %d x %s for %.2f. Remaining: %d.\n",
           sell, inv[idx].name, sell * inv[idx].price, inv[idx].qty);
    if (inv[idx].qty < inv[idx].minLevel)
        printf("  ** Below minimum level (%d) - reorder needed! **\n", inv[idx].minLevel);
}

void searchItem(void) {
    int choice = readInt("Search by (1) name  (2) quantity: ");
    int found = 0;

    if (choice == 1) {
        char pat[NAME_LEN];
        readLine("Name (or part of it): ", pat, sizeof pat);
        for (int i = 0; i < count; i++)
            if (ciContains(inv[i].name, pat)) {
                if (!found) printHeader();
                printItem(&inv[i]);
                found = 1;
            }
    } else if (choice == 2) {
        int q = readInt("Exact quantity: ");
        for (int i = 0; i < count; i++)
            if (inv[i].qty == q) {
                if (!found) printHeader();
                printItem(&inv[i]);
                found = 1;
            }
    } else {
        printf("Invalid choice.\n");
        return;
    }
    if (!found) printf("No matching items.\n");
}

void reorderList(void) {
    int found = 0;
    for (int i = 0; i < count; i++)
        if (inv[i].qty < inv[i].minLevel) {
            if (!found) {
                printf("%-20s %8s %8s %10s\n", "Item", "Qty", "Min", "Shortfall");
                printf("---------------------------------------------------\n");
            }
            printf("%-20s %8d %8d %10d\n", inv[i].name, inv[i].qty,
                   inv[i].minLevel, inv[i].minLevel - inv[i].qty);
            found = 1;
        }
    if (!found) printf("All items are at or above minimum level.\n");
}

/* ---------- level up: qsort report ---------- */
int cmpValueDesc(const void *a, const void *b) {
    const Item *x = a, *y = b;
    float vx = x->qty * x->price, vy = y->qty * y->price;
    if (vx < vy) return 1;
    if (vx > vy) return -1;
    return 0;
}

void stockReport(void) {
    if (count == 0) { printf("Inventory is empty.\n"); return; }

    Item copy[MAX_ITEMS];                 /* sort a copy, keep original order */
    memcpy(copy, inv, count * sizeof(Item));
    qsort(copy, count, sizeof(Item), cmpValueDesc);

    float total = 0;
    printHeader();
    for (int i = 0; i < count; i++) {
        printItem(&copy[i]);
        total += copy[i].qty * copy[i].price;
    }
    printf("-------------------------------------------------------------\n");
    printf("%-48s %12.2f\n", "Total inventory value:", total);
}

/* ---------- main ---------- */
int main(void) {
    int choice;
    do {
        printf("\n===== INVENTORY MANAGEMENT =====\n");
        printf("1. Add stock\n2. Sell stock\n3. Search item\n");
        printf("4. Reorder list (below minimum)\n5. Stock report (sorted by value)\n0. Exit\n");
        choice = readInt("Choice: ");
        printf("\n");
        switch (choice) {
            case 1: addStock();    break;
            case 2: sellStock();   break;
            case 3: searchItem();  break;
            case 4: reorderList(); break;
            case 5: stockReport(); break;
            case 0: printf("Goodbye!\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);
    return 0;
}