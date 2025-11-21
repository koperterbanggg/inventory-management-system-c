#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX 10
#define MAX_NAME_LENGTH 100
#define MAX_CATEGORY_LENGTH 15

typedef struct Barang {
    char id[6];
    char namaBarang[MAX_NAME_LENGTH];
    int hargaBarang;
    char kategori[MAX_CATEGORY_LENGTH];
} Barang;

typedef struct HistoryNode {
    Barang bg;
    char note[25];
    struct HistoryNode* next;
} HistoryNode;

HistoryNode* histHead;

char categories[][MAX_CATEGORY_LENGTH] = {
    "Makanan",
    "Elektronik",
    "Pakaian",
    "Lainnya"
};

typedef struct HashNode {
    Barang bg;
    struct HashNode* next;
} HashNode;

HashNode* buckets[MAX];
int size;

typedef struct PriorityQueue {
    Barang bg[MAX];
    int size;
} PriorityQueue;

PriorityQueue q;

typedef struct RollbackStack {
    Barang bg[MAX];
    int top;
} RollbackStack;

RollbackStack st;

void initialize() {
    for (int i = 0; i < MAX; i++) {
        buckets[i] = NULL;
    }
    size = 0;
    histHead = NULL;
    q.size = 0;
    st.top = -1;
}

HistoryNode* createHistoryNode(Barang bg, const char note[]) {
    HistoryNode* newNode = malloc(sizeof(HistoryNode));
    newNode->bg = bg;
    strcpy(newNode->note, note);
    newNode->next = NULL;
    return newNode;
}

void addHistory(Barang bg, const char note[]) {
    HistoryNode* newNode = createHistoryNode(bg, note);
    if (!histHead) {
        histHead = newNode;
        return;
    }
    HistoryNode* temp = histHead;
    while (temp->next) {
        temp = temp->next;
    }
    temp->next = newNode;
}

HashNode* createNode(Barang bg) {
    HashNode* newNode = malloc(sizeof(HashNode));
    newNode->bg = bg;
    newNode->next = NULL;
    return newNode;
}

unsigned int hash(const char id[]) {
    int sum = 0;
    for (int i = 0; i < strlen(id); i++) {
        sum += id[i];
    }
    return sum % MAX;
}

int isValidName(const char name[]) {
    size_t len = strlen(name);
    if (len < 3 || len > 90) {
        printf("3-90 characters inclusive!\n");
        return 0;
    }
    if (islower(name[0])) {
        printf("First letter must be uppercase!\n");
        return 0;
    }
    return 1;
}

int isValidPrice(int price) {
    if (price < 1000 || price > 1000000) {
        printf("Price must be between 1000 and 1000000 inclusive!\n");
        return 0;
    }
    return 1;
}

int isValidCategory(const char kategori[]) {
    for (int i = 0; i < sizeof(categories) / sizeof(categories[0]); i++) {
        if (strcmp(categories[i], kategori) == 0) {
            return 1;
        }
    }
    printf("Invalid category!\n");
    return 0;
}

char* generateID() {
    srand(time(NULL));
    char* id = malloc(sizeof(char) * 6);
    id[0] = 'B';
    id[1] = 'R';
    for (int i = 2; i < 5; i++) {
        id[i] = (rand() % 10) + '0';
    }
    id[5] = '\0';
    return id;
}

void insertBarang(const char id[], const char name[], int price, const char kategori[]) {
    Barang bg;
    strcpy(bg.id, id);
    strcpy(bg.namaBarang, name);
    bg.hargaBarang = price;
    strcpy(bg.kategori, kategori);
    
    addHistory(bg, "Insert Barang");
    HashNode* newNode = createNode(bg);
    int index = hash(id);
    
    if (!buckets[index]) {
        buckets[index] = newNode;
    } else {
        HashNode* head = buckets[index];
        while (head->next) {
            head = head->next;
        }
        head->next = newNode;
    }
    size++;
}

void inputInfoBarang() {
    char name[MAX_NAME_LENGTH];
    int price;
    char kategori[MAX_CATEGORY_LENGTH];
    
    do {
        printf("Input nama barang [huruf pertama gunakan huruf kapital] ");
        scanf(" %[^\n]", name);
    } while (!isValidName(name));
    
    do {
        printf("Input harga barang [1000 <= harga <= 1000000]: ");
        scanf("%d", &price);
    } while (!isValidPrice(price));
    
    do {
        printf("Kategori (case sensitive):\n");
        for (int i = 0; i < sizeof(categories) / sizeof(categories[0]); i++) {
            printf("%s\n", categories[i]);
        }
        printf(">> ");
        scanf(" %[^\n]", kategori);
    } while (!isValidCategory(kategori));
    
    const char* id = generateID();
    insertBarang(id, name, price, kategori);
    free((void*)id);
}

void removeBarang() {
    char id[6];
    char again;
    
    do {
        printf("Input ID yang akan dihapus ['Exit/exit' to return]: ");
        scanf(" %[^\n]", id);
        if (strcmp(id, "exit") == 0 || strcmp(id, "Exit") == 0) {
            return;
        }
        
        int index = hash(id);
        HashNode* head = buckets[index];
        HashNode* prev = NULL;
        
        while (head) {
            if (strcmp(id, head->bg.id) == 0) {
                printf("Barang %s dengan ID %s dihapus\n", head->bg.namaBarang, head->bg.id);
                addHistory(head->bg, "Remove Barang");
                if (prev) {
                    prev->next = head->next;
                } else {
                    buckets[index] = head->next;
                }
                free(head);
                size--;
                break;
            }
            prev = head;
            head = head->next;
        }
        
        printf("Hapus barang lain [y/n | case insensitive]: ");
        scanf(" %c", &again);
        again = tolower(again);
        
    } while (again == 'y');
}

HashNode* searchBarang(const char id[]) {
    int index = hash(id);
    HashNode* head = buckets[index];
    
    while (head) {
        if (strcmp(id, head->bg.id) == 0) {
            return head;
        }
        head = head->next;
    }
    return NULL;
}

void updateBarang() {
    char id[6];
    HashNode* node;
    
    do {
        printf("Input ID yang akan diperbarui ['Exit/exit' untuk return]: ");
        scanf(" %[^\n]", id);
        if (strcmp(id, "exit") == 0 || strcmp(id, "Exit") == 0) {
            return;
        }
        
        node = searchBarang(id);
        
        if (!node) {
            printf("ID tidak ditemukan atau invalid ID!\n");
            continue;
        }
        
        st.top++;
        st.bg[st.top] = node->bg;
        
        int opt;
        do {
            printf("1. Update Nama Barang\n2. Update Harga Barang\n3. Update Kategori\n4. Rollback\n5. Rollback to original\n6. Display updated item\n7. Return\n>> ");
            scanf("%d", &opt);
            
            switch (opt) {
                case 1:
                    printf("Input nama barang baru: ");
                    scanf(" %[^\n]", st.bg[st.top].namaBarang);
                    break;
                case 2:
                    printf("Input harga baru: ");
                    scanf("%d", &st.bg[st.top].hargaBarang);
                    break;
                case 3:
                    printf("Input kategori baru: ");
                    scanf(" %[^\n]", st.bg[st.top].kategori);
                    break;
                case 4:
                    if (st.top > 0) {
                        st.top--;
                        printf("Data rolled back to previous record\n");
                    } else {
                        printf("Nothing to rollback!\n");
                    }
                    break;
                case 5:
                    st.top = 0;
                    printf("Data rolled back to original\n");
                    break;
                case 6:
                    printf("Updated item:\nID: %s\nNama: %s\nHarga: Rp %d\nKategori: %s\n", st.bg[st.top].id, st.bg[st.top].namaBarang, st.bg[st.top].hargaBarang, st.bg[st.top].kategori);
                    break;
                case 7:
                    break;
                default:
                    printf("Wrong option!\n");
                    break;
            }
            
        } while (opt != 7);
        
        node->bg = st.bg[st.top];
        st.top = -1;
        addHistory(node->bg, "Update Barang");
        
    } while (1);
}

void displayTable() {
    if (!size) {
        printf("Warehouse is empty!\n");
        return;
    }
    printf("Warehouse stock:\n");
    for (int i = 0; i < MAX; i++) {
        HashNode* head = buckets[i];
        while (head) {
            printf("ID: %s | Nama: %s | Harga: Rp %d | Kategori: %s\n", head->bg.id, head->bg.namaBarang, head->bg.hargaBarang, head->bg.kategori);
            head = head->next;
        }
    }
}

void displayHistory() {
    if (!histHead) {
        printf("No history!\n");
        return;
    }
    HistoryNode* temp = histHead;
    printf("History:\n");
    while (temp) {
        printf("Action: %s | ID: %s | Nama: %s | Harga: Rp %d | Kategori: %s\n", temp->note, temp->bg.id, temp->bg.namaBarang, temp->bg.hargaBarang, temp->bg.kategori);
        temp = temp->next;
    }
}

int main() {
    int opt;
    initialize();
    
    do {
        printf("\nMenu:\n1. Input Info Barang\n2. Remove Barang\n3. Update Barang\n4. Display Table\n5. Display History\n6. Exit\n-> ");
        scanf("%d", &opt);
        
        switch (opt) {
            case 1:
                inputInfoBarang();
                break;
            case 2:
                removeBarang();
                break;
            case 3:
                updateBarang();
                break;
            case 4:
                displayTable();
                break;
            case 5:
                displayHistory();
                break;
            case 6:
                printf("Terimakasih telah menggunakan program ini.\n");
                break;
            default:
                printf("Pilihan tidak valid!\n");
                break;
        }
        
    } while (opt != 6);
    
    return 0;
}
