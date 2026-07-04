#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define MAX_ID_LEN 13
#define MAX_NAME_LEN 32
#define MAX_COLLEGE_LEN 64
#define MAX_COURSE_ID_LEN 9
#define MAX_COURSE_NAME_LEN 64
#define MAX_SEMESTER_LEN 7
#define MAX_DATE_LEN 11
#define DEFAULT_FILE "records.csv"
#define BUCKET_COUNT 2048

typedef struct {
    char student_id[MAX_ID_LEN];
    char name[MAX_NAME_LEN];
    char college[MAX_COLLEGE_LEN];
    char course_id[MAX_COURSE_ID_LEN];
    char course_name[MAX_COURSE_NAME_LEN];
    float credit;
    char semester[MAX_SEMESTER_LEN];
    char enroll_date[MAX_DATE_LEN];
    int score;
} Record;

typedef void (*TraverseCallback)(const Record* record, void* arg);

/* ========== 双向链表 ========== */
typedef struct ListNode {
    Record data;
    struct ListNode* prev;
    struct ListNode* next;
} ListNode;

typedef struct {
    ListNode* head;
    ListNode* tail;
    int size;
} LinkedList;

LinkedList* list_init();
int list_insert(LinkedList* list, const Record* record);
int list_delete(LinkedList* list, const char* student_id, const char* course_id);
Record* list_find_by_key(LinkedList* list, const char* student_id, const char* course_id);
Record* list_find_by_student_id(LinkedList* list, const char* student_id, int* count);
void list_traverse(LinkedList* list, TraverseCallback callback, void* arg);
void list_sort_by_score(LinkedList* list, int ascending);
int list_size(LinkedList* list);
void list_destroy(LinkedList* list);

/* ========== AVL平衡树 ========== */
typedef struct AVLNode {
    Record data;
    struct AVLNode* left;
    struct AVLNode* right;
    int height;
} AVLNode;

typedef struct {
    AVLNode* root;
    int size;
} AVLTree;

AVLTree* avl_init();
int avl_insert(AVLTree* tree, const Record* record);
int avl_delete(AVLTree* tree, const char* student_id, const char* course_id);
Record* avl_find(AVLTree* tree, const char* student_id, const char* course_id);
Record* avl_find_by_student_id(AVLTree* tree, const char* student_id, int* count);
void avl_traverse(AVLTree* tree, TraverseCallback callback, void* arg);
Record* avl_sort_by_score(AVLTree* tree, int ascending, int* count);
int avl_size(AVLTree* tree);
void avl_destroy(AVLTree* tree);

/* ========== 哈希表 ========== */
typedef struct HashNode {
    Record data;
    struct HashNode* next;
} HashNode;

typedef struct {
    HashNode** buckets;
    int bucket_count;
    int size;
} HashTable;

HashTable* hash_init(int bucket_count);
int hash_insert(HashTable* table, const Record* record);
int hash_delete(HashTable* table, const char* student_id, const char* course_id);
Record* hash_find(HashTable* table, const char* student_id, const char* course_id);
Record* hash_find_by_student_id(HashTable* table, const char* student_id, int* count);
void hash_traverse(HashTable* table, TraverseCallback callback, void* arg);
Record* hash_sort_by_score(HashTable* table, int ascending, int* count);
int hash_size(HashTable* table);
void hash_destroy(HashTable* table);

/* ========== 文件IO ========== */
int load_records_from_csv(const char* filename, Record** records);
int save_records_to_csv(const char* filename, const Record* records, int count);

/* ========== 数据生成 ========== */
Record* generate_records(int n);
void generate_and_save(const char* filename, int n);

/* ========== 工具函数 ========== */
typedef struct {
    char course_name[MAX_COURSE_NAME_LEN];
    int course_name_fuzzy;
    char semester[MAX_SEMESTER_LEN];
    int score_min;
    int score_max;
    char college[MAX_COLLEGE_LEN];
} FilterCondition;

typedef struct {
    char field[32];
    int ascending;
} SortKey;

Record* filter_records(const Record* records, int count, const FilterCondition* cond, int* result_count);
void sort_records(Record* records, int count, SortKey* keys, int key_count);

typedef struct {
    char course_id[MAX_COURSE_ID_LEN];
    char course_name[MAX_COURSE_NAME_LEN];
    int count;
    int capacity;
    float usage_rate;
} CourseStat;
CourseStat* stat_course_enrollment(const Record* records, int count, int capacity, int* result_count);

typedef struct {
    char college[MAX_COLLEGE_LEN];
    int count;
} CollegeStat;
CollegeStat* stat_college_distribution(const Record* records, int count, int* result_count);

typedef struct {
    char level[16];
    int count;
    float ratio;
} ScoreStat;
ScoreStat* stat_score_distribution(const Record* records, int count, int* result_count);

int is_date_before(const char* date, const char* base_date);

/* ========== 性能测试 ========== */
void run_performance_test(int n);

/* ========== 函数实现 ========== */

/* --- 双向链表 --- */
LinkedList* list_init() {
    LinkedList* list = (LinkedList*)malloc(sizeof(LinkedList));
    if (!list) return NULL;
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    return list;
}

int list_insert(LinkedList* list, const Record* record) {
    ListNode* node;
    if (!list || !record) return -1;
    node = (ListNode*)malloc(sizeof(ListNode));
    if (!node) return -1;
    memcpy(&node->data, record, sizeof(Record));
    node->prev = NULL;
    node->next = NULL;
    if (list->size == 0) {
        list->head = node;
        list->tail = node;
    } else {
        list->tail->next = node;
        node->prev = list->tail;
        list->tail = node;
    }
    list->size++;
    return 0;
}

static ListNode* find_node(LinkedList* list, const char* student_id, const char* course_id) {
    ListNode* cur = list->head;
    while (cur) {
        if (strcmp(cur->data.student_id, student_id) == 0 &&
            strcmp(cur->data.course_id, course_id) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

int list_delete(LinkedList* list, const char* student_id, const char* course_id) {
    ListNode* node;
    if (!list || !student_id || !course_id) return -1;
    node = find_node(list, student_id, course_id);
    if (!node) return -1;
    if (node->prev) node->prev->next = node->next;
    else list->head = node->next;
    if (node->next) node->next->prev = node->prev;
    else list->tail = node->prev;
    free(node);
    list->size--;
    return 0;
}

Record* list_find_by_key(LinkedList* list, const char* student_id, const char* course_id) {
    ListNode* node = find_node(list, student_id, course_id);
    return node ? &node->data : NULL;
}

Record* list_find_by_student_id(LinkedList* list, const char* student_id, int* count) {
    int cnt, index;
    ListNode* cur;
    Record* result;
    if (!list || !student_id || !count) return NULL;
    cnt = 0;
    cur = list->head;
    while (cur) {
        if (strcmp(cur->data.student_id, student_id) == 0) cnt++;
        cur = cur->next;
    }
    if (cnt == 0) { *count = 0; return NULL; }
    result = (Record*)malloc(cnt * sizeof(Record));
    if (!result) { *count = 0; return NULL; }
    index = 0;
    cur = list->head;
    while (cur) {
        if (strcmp(cur->data.student_id, student_id) == 0) {
            memcpy(&result[index++], &cur->data, sizeof(Record));
        }
        cur = cur->next;
    }
    *count = cnt;
    return result;
}

void list_traverse(LinkedList* list, TraverseCallback callback, void* arg) {
    ListNode* cur;
    if (!list || !callback) return;
    cur = list->head;
    while (cur) {
        callback(&cur->data, arg);
        cur = cur->next;
    }
}

static ListNode* merge(ListNode* left, ListNode* right, int ascending) {
    ListNode dummy;
    ListNode* tail = &dummy;
    dummy.next = NULL;
    while (left && right) {
        int cmp = left->data.score - right->data.score;
        if (!ascending) cmp = -cmp;
        if (cmp <= 0) {
            tail->next = left;
            left->prev = tail;
            left = left->next;
        } else {
            tail->next = right;
            right->prev = tail;
            right = right->next;
        }
        tail = tail->next;
    }
    if (left) { tail->next = left; left->prev = tail; }
    if (right) { tail->next = right; right->prev = tail; }
    return dummy.next;
}

static ListNode* merge_sort(ListNode* head, int ascending) {
    ListNode *slow, *fast, *mid, *left, *right;
    if (!head || !head->next) return head;
    slow = head;
    fast = head->next;
    while (fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;
    }
    mid = slow->next;
    slow->next = NULL;
    if (mid) mid->prev = NULL;
    left = merge_sort(head, ascending);
    right = merge_sort(mid, ascending);
    return merge(left, right, ascending);
}

void list_sort_by_score(LinkedList* list, int ascending) {
    ListNode* cur;
    if (!list || list->size < 2) return;
    list->head = merge_sort(list->head, ascending);
    cur = list->head;
    while (cur && cur->next) cur = cur->next;
    list->tail = cur;
}

int list_size(LinkedList* list) {
    return list ? list->size : 0;
}

void list_destroy(LinkedList* list) {
    ListNode *cur, *next;
    if (!list) return;
    cur = list->head;
    while (cur) {
        next = cur->next;
        free(cur);
        cur = next;
    }
    free(list);
}

/* --- AVL树 --- */
static int compare_key(const Record* a, const Record* b) {
    int cmp = strcmp(a->student_id, b->student_id);
    return cmp != 0 ? cmp : strcmp(a->course_id, b->course_id);
}

static int get_height(AVLNode* node) {
    return node ? node->height : 0;
}

static void update_height(AVLNode* node) {
    int l = get_height(node->left);
    int r = get_height(node->right);
    node->height = (l > r ? l : r) + 1;
}

static int get_balance(AVLNode* node) {
    return get_height(node->left) - get_height(node->right);
}

static AVLNode* right_rotate(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;
    x->right = y;
    y->left = T2;
    update_height(y);
    update_height(x);
    return x;
}

static AVLNode* left_rotate(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;
    y->left = x;
    x->right = T2;
    update_height(x);
    update_height(y);
    return y;
}

static AVLNode* insert_node(AVLNode* node, const Record* record, int* success) {
    int cmp, balance;
    if (!node) {
        AVLNode* new_node = (AVLNode*)malloc(sizeof(AVLNode));
        if (!new_node) { *success = 0; return NULL; }
        memcpy(&new_node->data, record, sizeof(Record));
        new_node->left = new_node->right = NULL;
        new_node->height = 1;
        *success = 1;
        return new_node;
    }
    cmp = compare_key(record, &node->data);
    if (cmp < 0) node->left = insert_node(node->left, record, success);
    else if (cmp > 0) node->right = insert_node(node->right, record, success);
    else { *success = 0; return node; }
    update_height(node);
    balance = get_balance(node);
    if (balance > 1 && compare_key(record, &node->left->data) < 0)
        return right_rotate(node);
    if (balance < -1 && compare_key(record, &node->right->data) > 0)
        return left_rotate(node);
    if (balance > 1 && compare_key(record, &node->left->data) > 0) {
        node->left = left_rotate(node->left);
        return right_rotate(node);
    }
    if (balance < -1 && compare_key(record, &node->right->data) < 0) {
        node->right = right_rotate(node->right);
        return left_rotate(node);
    }
    return node;
}

static AVLNode* find_min_node(AVLNode* node) {
    while (node && node->left) node = node->left;
    return node;
}

static AVLNode* delete_node(AVLNode* node, const Record* key, int* success) {
    int cmp, balance;
    if (!node) { *success = 0; return NULL; }
    cmp = compare_key(key, &node->data);
    if (cmp < 0) node->left = delete_node(node->left, key, success);
    else if (cmp > 0) node->right = delete_node(node->right, key, success);
    else {
        if (!node->left || !node->right) {
            AVLNode* temp = node->left ? node->left : node->right;
            if (!temp) { temp = node; node = NULL; }
            else *node = *temp;
            free(temp);
            *success = 1;
        } else {
            AVLNode* temp = find_min_node(node->right);
            memcpy(&node->data, &temp->data, sizeof(Record));
            node->right = delete_node(node->right, &temp->data, success);
        }
    }
    if (!node) return node;
    update_height(node);
    balance = get_balance(node);
    if (balance > 1 && get_balance(node->left) >= 0)
        return right_rotate(node);
    if (balance > 1 && get_balance(node->left) < 0) {
        node->left = left_rotate(node->left);
        return right_rotate(node);
    }
    if (balance < -1 && get_balance(node->right) <= 0)
        return left_rotate(node);
    if (balance < -1 && get_balance(node->right) > 0) {
        node->right = right_rotate(node->right);
        return left_rotate(node);
    }
    return node;
}

static AVLNode* find_avl_node(AVLNode* node, const char* sid, const char* cid) {
    int cmp_id, cmp_c;
    if (!node) return NULL;
    cmp_id = strcmp(sid, node->data.student_id);
    if (cmp_id < 0) return find_avl_node(node->left, sid, cid);
    else if (cmp_id > 0) return find_avl_node(node->right, sid, cid);
    else {
        cmp_c = strcmp(cid, node->data.course_id);
        if (cmp_c < 0) return find_avl_node(node->left, sid, cid);
        else if (cmp_c > 0) return find_avl_node(node->right, sid, cid);
        else return node;
    }
}

static void in_order(AVLNode* node, TraverseCallback cb, void* arg) {
    if (node) {
        in_order(node->left, cb, arg);
        cb(&node->data, arg);
        in_order(node->right, cb, arg);
    }
}

static void collect_avl_nodes(AVLNode* node, Record* arr, int* idx) {
    if (node) {
        collect_avl_nodes(node->left, arr, idx);
        memcpy(&arr[(*idx)++], &node->data, sizeof(Record));
        collect_avl_nodes(node->right, arr, idx);
    }
}

static int cmp_score_asc(const void* a, const void* b) {
    return ((Record*)a)->score - ((Record*)b)->score;
}
static int cmp_score_desc(const void* a, const void* b) {
    return ((Record*)b)->score - ((Record*)a)->score;
}

static int count_by_sid(AVLNode* node, const char* sid) {
    int cmp;
    if (!node) return 0;
    cmp = strcmp(sid, node->data.student_id);
    if (cmp < 0) return count_by_sid(node->left, sid);
    else if (cmp > 0) return count_by_sid(node->right, sid);
    else return 1 + count_by_sid(node->left, sid) + count_by_sid(node->right, sid);
}

static void collect_by_sid(AVLNode* node, const char* sid, Record* arr, int* idx) {
    int cmp;
    if (!node) return;
    cmp = strcmp(sid, node->data.student_id);
    if (cmp < 0) collect_by_sid(node->left, sid, arr, idx);
    else if (cmp > 0) collect_by_sid(node->right, sid, arr, idx);
    else {
        collect_by_sid(node->left, sid, arr, idx);
        memcpy(&arr[(*idx)++], &node->data, sizeof(Record));
        collect_by_sid(node->right, sid, arr, idx);
    }
}

AVLTree* avl_init() {
    AVLTree* tree = (AVLTree*)malloc(sizeof(AVLTree));
    if (!tree) return NULL;
    tree->root = NULL;
    tree->size = 0;
    return tree;
}

int avl_insert(AVLTree* tree, const Record* record) {
    int success = 0;
    if (!tree || !record) return -1;
    tree->root = insert_node(tree->root, record, &success);
    if (success) tree->size++;
    return success ? 0 : -1;
}

int avl_delete(AVLTree* tree, const char* sid, const char* cid) {
    Record key;
    int success = 0;
    if (!tree || !sid || !cid) return -1;
    strncpy(key.student_id, sid, MAX_ID_LEN);
    strncpy(key.course_id, cid, MAX_COURSE_ID_LEN);
    tree->root = delete_node(tree->root, &key, &success);
    if (success) tree->size--;
    return success ? 0 : -1;
}

Record* avl_find(AVLTree* tree, const char* sid, const char* cid) {
    if (!tree || !sid || !cid) return NULL;
    return &find_avl_node(tree->root, sid, cid)->data;
}

Record* avl_find_by_student_id(AVLTree* tree, const char* sid, int* count) {
    int cnt, idx;
    Record* res;
    if (!tree || !sid || !count) return NULL;
    cnt = count_by_sid(tree->root, sid);
    if (cnt == 0) { *count = 0; return NULL; }
    res = (Record*)malloc(cnt * sizeof(Record));
    if (!res) { *count = 0; return NULL; }
    idx = 0;
    collect_by_sid(tree->root, sid, res, &idx);
    *count = cnt;
    return res;
}

void avl_traverse(AVLTree* tree, TraverseCallback cb, void* arg) {
    if (!tree || !cb) return;
    in_order(tree->root, cb, arg);
}

Record* avl_sort_by_score(AVLTree* tree, int ascending, int* count) {
    int n, idx;
    Record* arr;
    if (!tree || !count) return NULL;
    n = tree->size;
    if (n == 0) { *count = 0; return NULL; }
    arr = (Record*)malloc(n * sizeof(Record));
    if (!arr) { *count = 0; return NULL; }
    idx = 0;
    collect_avl_nodes(tree->root, arr, &idx);
    qsort(arr, n, sizeof(Record), ascending ? cmp_score_asc : cmp_score_desc);
    *count = n;
    return arr;
}

int avl_size(AVLTree* tree) {
    return tree ? tree->size : 0;
}

static void destroy_avl_node(AVLNode* node) {
    if (node) {
        destroy_avl_node(node->left);
        destroy_avl_node(node->right);
        free(node);
    }
}

void avl_destroy(AVLTree* tree) {
    if (!tree) return;
    destroy_avl_node(tree->root);
    free(tree);
}

/* --- 哈希表（修复版） --- */
static unsigned int hash_key(const char* sid, const char* cid, int bucket_count) {
    char key[MAX_ID_LEN + MAX_COURSE_ID_LEN];
    unsigned int hash = 0;
    int i = 0;
    snprintf(key, sizeof(key), "%s%s", sid, cid);
    while (key[i] != '\0') {
        hash = hash * 131 + (unsigned char)key[i];
        i++;
    }
    return hash % bucket_count;
}

HashTable* hash_init(int bucket_count) {
    HashTable* table;
    if (bucket_count <= 0) bucket_count = 1024;
    table = (HashTable*)malloc(sizeof(HashTable));
    if (!table) return NULL;
    table->buckets = (HashNode**)calloc(bucket_count, sizeof(HashNode*));
    if (!table->buckets) { free(table); return NULL; }
    table->bucket_count = bucket_count;
    table->size = 0;
    return table;
}

int hash_insert(HashTable* table, const Record* record) {
    unsigned int idx;
    HashNode *cur, *node;
    if (!table || !record) return -1;
    idx = hash_key(record->student_id, record->course_id, table->bucket_count);
    cur = table->buckets[idx];
    while (cur) {
        if (strcmp(cur->data.student_id, record->student_id) == 0 &&
            strcmp(cur->data.course_id, record->course_id) == 0)
            return -1;
        cur = cur->next;
    }
    node = (HashNode*)malloc(sizeof(HashNode));
    if (!node) return -1;
    memcpy(&node->data, record, sizeof(Record));
    node->next = table->buckets[idx];
    table->buckets[idx] = node;
    table->size++;
    return 0;
}

int hash_delete(HashTable* table, const char* sid, const char* cid) {
    unsigned int idx;
    HashNode *cur, *prev;
    if (!table || !sid || !cid) return -1;
    idx = hash_key(sid, cid, table->bucket_count);
    cur = table->buckets[idx];
    prev = NULL;
    while (cur) {
        if (strcmp(cur->data.student_id, sid) == 0 &&
            strcmp(cur->data.course_id, cid) == 0) {
            if (prev) prev->next = cur->next;
            else table->buckets[idx] = cur->next;
            free(cur);
            table->size--;
            return 0;
        }
        prev = cur;
        cur = cur->next;
    }
    return -1;
}

Record* hash_find(HashTable* table, const char* sid, const char* cid) {
    unsigned int idx;
    HashNode* cur;
    if (!table || !sid || !cid) return NULL;
    idx = hash_key(sid, cid, table->bucket_count);
    cur = table->buckets[idx];
    while (cur) {
        if (strcmp(cur->data.student_id, sid) == 0 &&
            strcmp(cur->data.course_id, cid) == 0)
            return &cur->data;
        cur = cur->next;
    }
    return NULL;
}

Record* hash_find_by_student_id(HashTable* table, const char* sid, int* count) {
    int cnt, index, i;
    Record* res;
    HashNode* cur;
    if (!table || !sid || !count) return NULL;
    cnt = 0;
    for (i = 0; i < table->bucket_count; i++) {
        cur = table->buckets[i];
        while (cur) {
            if (strcmp(cur->data.student_id, sid) == 0) cnt++;
            cur = cur->next;
        }
    }
    if (cnt == 0) { *count = 0; return NULL; }
    res = (Record*)malloc(cnt * sizeof(Record));
    if (!res) { *count = 0; return NULL; }
    index = 0;
    for (i = 0; i < table->bucket_count; i++) {
        cur = table->buckets[i];
        while (cur) {
            if (strcmp(cur->data.student_id, sid) == 0) {
                memcpy(&res[index++], &cur->data, sizeof(Record));
            }
            cur = cur->next;
        }
    }
    *count = cnt;
    return res;
}

void hash_traverse(HashTable* table, TraverseCallback cb, void* arg) {
    int i;
    HashNode* cur;
    if (!table || !cb) return;
    for (i = 0; i < table->bucket_count; i++) {
        cur = table->buckets[i];
        while (cur) {
            cb(&cur->data, arg);
            cur = cur->next;
        }
    }
}

Record* hash_sort_by_score(HashTable* table, int ascending, int* count) {
    int n, idx, i;
    Record* arr;
    HashNode* cur;
    if (!table || !count) return NULL;
    n = table->size;
    if (n == 0) { *count = 0; return NULL; }
    arr = (Record*)malloc(n * sizeof(Record));
    if (!arr) { *count = 0; return NULL; }
    idx = 0;
    for (i = 0; i < table->bucket_count; i++) {
        cur = table->buckets[i];
        while (cur) {
            memcpy(&arr[idx++], &cur->data, sizeof(Record));
            cur = cur->next;
        }
    }
    qsort(arr, n, sizeof(Record), ascending ? cmp_score_asc : cmp_score_desc);
    *count = n;
    return arr;
}

int hash_size(HashTable* table) {
    return table ? table->size : 0;
}

void hash_destroy(HashTable* table) {
    int i;
    HashNode *cur, *next;
    if (!table) return;
    for (i = 0; i < table->bucket_count; i++) {
        cur = table->buckets[i];
        while (cur) {
            next = cur->next;
            free(cur);
            cur = next;
        }
    }
    free(table->buckets);
    free(table);
}

/* --- 文件IO --- */
int load_records_from_csv(const char* filename, Record** records) {
    FILE* fp;
    int count, index;
    char line[1024];
    Record* arr;
    char *rest, *token;
    fp = fopen(filename, "r");
    if (!fp) return -1;
    count = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '\n' || line[0] == '\r') continue;
        count++;
    }
    if (count == 0) { fclose(fp); *records = NULL; return 0; }
    arr = (Record*)malloc(count * sizeof(Record));
    if (!arr) { fclose(fp); return -1; }
    rewind(fp);
    index = 0;
    while (fgets(line, sizeof(line), fp) && index < count) {
        if (line[0] == '\n' || line[0] == '\r') continue;
        line[strcspn(line, "\r\n")] = 0;
        rest = line;
        token = strtok_r(rest, ",", &rest);
        if (token) strncpy(arr[index].student_id, token, MAX_ID_LEN-1);
        token = strtok_r(rest, ",", &rest);
        if (token) strncpy(arr[index].name, token, MAX_NAME_LEN-1);
        token = strtok_r(rest, ",", &rest);
        if (token) strncpy(arr[index].college, token, MAX_COLLEGE_LEN-1);
        token = strtok_r(rest, ",", &rest);
        if (token) strncpy(arr[index].course_id, token, MAX_COURSE_ID_LEN-1);
        token = strtok_r(rest, ",", &rest);
        if (token) strncpy(arr[index].course_name, token, MAX_COURSE_NAME_LEN-1);
        token = strtok_r(rest, ",", &rest);
        if (token) arr[index].credit = atof(token);
        token = strtok_r(rest, ",", &rest);
        if (token) strncpy(arr[index].semester, token, MAX_SEMESTER_LEN-1);
        token = strtok_r(rest, ",", &rest);
        if (token) strncpy(arr[index].enroll_date, token, MAX_DATE_LEN-1);
        token = strtok_r(rest, ",", &rest);
        if (token) arr[index].score = atoi(token);
        index++;
    }
    fclose(fp);
    *records = arr;
    return index;
}

int save_records_to_csv(const char* filename, const Record* records, int count) {
    int i;
    FILE* fp = fopen(filename, "w");
    if (!fp) return -1;
    for (i = 0; i < count; i++) {
        fprintf(fp, "%s,%s,%s,%s,%s,%.1f,%s,%s,%d\n",
                records[i].student_id, records[i].name, records[i].college,
                records[i].course_id, records[i].course_name, records[i].credit,
                records[i].semester, records[i].enroll_date, records[i].score);
    }
    fclose(fp);
    return 0;
}

/* --- 数据生成 --- */
static const char surnames[] = "赵钱孙李周吴郑王冯陈褚卫蒋沈韩杨朱秦尤许何吕施张孔曹严华金魏陶姜";
#define SURNAMES_CNT (sizeof(surnames)-1)
static const char names[] = "伟芳娜敏静丽强磊军洋勇艳杰娟涛明超秀兰霞平刚桂英";
#define NAMES_CNT (sizeof(names)-1)
static const char* colleges[] = {
    "计算机科学与工程学院", "数学与统计学院", "电子信息工程学院",
    "机电工程学院", "外国语学院", "经济管理学院", "艺术设计学院", "土木建筑学院"
};
#define COLLEGE_CNT (sizeof(colleges)/sizeof(colleges[0]))

typedef struct {
    char id[MAX_COURSE_ID_LEN];
    char name[MAX_COURSE_NAME_LEN];
    float credit;
} CourseInfo;

static CourseInfo courses[] = {
    {"CS300102", "数据结构与算法", 3.5},
    {"CS300201", "操作系统原理", 3.0},
    {"CS300305", "数据库系统原理", 3.5},
    {"CS300403", "计算机网络", 3.0},
    {"CS300501", "软件工程", 3.0},
    {"MA200101", "高等数学", 4.0},
    {"MA200202", "线性代数", 2.5},
    {"MA200303", "概率论与数理统计", 3.0},
    {"EE200101", "电路原理", 3.5},
    {"EE200202", "模拟电子技术", 3.0},
    {"EN100101", "大学英语", 2.5},
    {"EN100202", "英语口语", 2.0},
    {"EC300101", "经济学原理", 3.0},
    {"EC300202", "管理学基础", 2.5}
};
#define COURSE_CNT (sizeof(courses)/sizeof(courses[0]))

static float rand_normal(float mean, float stddev) {
    float u1, u2, z;
    u1 = rand() / (float)RAND_MAX;
    u2 = rand() / (float)RAND_MAX;
    if (u1 < 1e-6) u1 = 1e-6;
    z = sqrtf(-2 * logf(u1)) * cosf(2 * (float)3.1415926535f * u2);
    return mean + z * stddev;
}

static void gen_name(char* buf) {
    int len, i;
    buf[0] = surnames[rand() % SURNAMES_CNT];
    len = (rand() % 2) + 1;
    for (i = 0; i < len; i++)
        buf[1+i] = names[rand() % NAMES_CNT];
    buf[1+len] = '\0';
}

static void gen_date(char* buf, int year, int semester) {
    int month, day;
    month = semester == 1 ? 2 + rand()%2 : 8 + rand()%2;
    day = 1 + rand()%28;
    snprintf(buf, MAX_DATE_LEN, "%04d-%02d-%02d", year, month, day);
}

Record* generate_records(int n) {
    int i;
    Record* records;
    if (n <= 0) return NULL;
    records = (Record*)malloc(n * sizeof(Record));
    if (!records) return NULL;
    srand((unsigned int)time(NULL));
    for (i = 0; i < n; i++) {
        int enroll_year = 2020 + rand()%5;
        int college_code = 1 + rand()%COLLEGE_CNT;
        int seq = 1 + rand()%999999;
        int c_idx = rand() % COURSE_CNT;
        int sem_year = enroll_year + rand()%3;
        int sem_num = 1 + rand()%2;
        int score = (int)rand_normal(75, 12);
        snprintf(records[i].student_id, MAX_ID_LEN, "%04d%02d%06d", enroll_year, college_code, seq);
        gen_name(records[i].name);
        strncpy(records[i].college, colleges[college_code-1], MAX_COLLEGE_LEN-1);
        strncpy(records[i].course_id, courses[c_idx].id, MAX_COURSE_ID_LEN-1);
        strncpy(records[i].course_name, courses[c_idx].name, MAX_COURSE_NAME_LEN-1);
        records[i].credit = courses[c_idx].credit;
        snprintf(records[i].semester, MAX_SEMESTER_LEN, "%04d-%02d", sem_year, sem_num);
        gen_date(records[i].enroll_date, sem_year, sem_num);
        if (score < 0) score = 0;
        if (score > 100) score = 100;
        records[i].score = score;
    }
    return records;
}

void generate_and_save(const char* filename, int n) {
    Record* records = generate_records(n);
    if (records) {
        save_records_to_csv(filename, records, n);
        free(records);
    }
}

/* --- 工具函数 --- */
static SortKey* g_sort_keys = NULL;
static int g_key_count = 0;

static int cmp_multi(const void* a, const void* b) {
    int i;
    const Record* ra = (const Record*)a;
    const Record* rb = (const Record*)b;
    for (i = 0; i < g_key_count; i++) {
        int cmp = 0;
        const char* f = g_sort_keys[i].field;
        if (strcmp(f, "score") == 0) cmp = ra->score - rb->score;
        else if (strcmp(f, "student_id") == 0) cmp = strcmp(ra->student_id, rb->student_id);
        else if (strcmp(f, "course_name") == 0) cmp = strcmp(ra->course_name, rb->course_name);
        else if (strcmp(f, "college") == 0) cmp = strcmp(ra->college, rb->college);
        else if (strcmp(f, "credit") == 0) {
            if (ra->credit > rb->credit) cmp = 1;
            else if (ra->credit < rb->credit) cmp = -1;
        }
        else if (strcmp(f, "enroll_date") == 0) cmp = strcmp(ra->enroll_date, rb->enroll_date);
        if (cmp != 0) return g_sort_keys[i].ascending ? cmp : -cmp;
    }
    return 0;
}

Record* filter_records(const Record* records, int count, const FilterCondition* cond, int* res_cnt) {
    int cnt, idx, i;
    Record* res;
    if (!records || !cond || !res_cnt) return NULL;
    cnt = 0;
    for (i = 0; i < count; i++) {
        int match = 1;
        if (cond->course_name[0]) {
            if (cond->course_name_fuzzy) {
                if (!strstr(records[i].course_name, cond->course_name)) match = 0;
            } else {
                if (strcmp(records[i].course_name, cond->course_name)) match = 0;
            }
        }
        if (cond->semester[0] && strcmp(records[i].semester, cond->semester)) match = 0;
        if (cond->score_min != -1 && records[i].score < cond->score_min) match = 0;
        if (cond->score_max != -1 && records[i].score > cond->score_max) match = 0;
        if (cond->college[0] && strcmp(records[i].college, cond->college)) match = 0;
        if (match) cnt++;
    }
    if (cnt == 0) { *res_cnt = 0; return NULL; }
    res = (Record*)malloc(cnt * sizeof(Record));
    if (!res) { *res_cnt = 0; return NULL; }
    idx = 0;
    for (i = 0; i < count; i++) {
        int match = 1;
        if (cond->course_name[0]) {
            if (cond->course_name_fuzzy) {
                if (!strstr(records[i].course_name, cond->course_name)) match = 0;
            } else {
                if (strcmp(records[i].course_name, cond->course_name)) match = 0;
            }
        }
        if (cond->semester[0] && strcmp(records[i].semester, cond->semester)) match = 0;
        if (cond->score_min != -1 && records[i].score < cond->score_min) match = 0;
        if (cond->score_max != -1 && records[i].score > cond->score_max) match = 0;
        if (cond->college[0] && strcmp(records[i].college, cond->college)) match = 0;
        if (match) memcpy(&res[idx++], &records[i], sizeof(Record));
    }
    *res_cnt = cnt;
    return res;
}

void sort_records(Record* records, int count, SortKey* keys, int key_count) {
    if (!records || count < 2 || !keys || !key_count) return;
    g_sort_keys = keys;
    g_key_count = key_count;
    qsort(records, count, sizeof(Record), cmp_multi);
}

CourseStat* stat_course_enrollment(const Record* records, int count, int capacity, int* res_cnt) {
    int max, cnt, i, j;
    CourseStat* stats;
    if (!records || !res_cnt) return NULL;
    max = 64;
    stats = (CourseStat*)malloc(max * sizeof(CourseStat));
    if (!stats) return NULL;
    cnt = 0;
    for (i = 0; i < count; i++) {
        int found = -1;
        for (j = 0; j < cnt; j++) {
            if (!strcmp(stats[j].course_id, records[i].course_id)) { found = j; break; }
        }
        if (found >= 0) stats[found].count++;
        else {
            if (cnt >= max) {
                max *= 2;
                stats = (CourseStat*)realloc(stats, max * sizeof(CourseStat));
            }
            strncpy(stats[cnt].course_id, records[i].course_id, MAX_COURSE_ID_LEN-1);
            strncpy(stats[cnt].course_name, records[i].course_name, MAX_COURSE_NAME_LEN-1);
            stats[cnt].count = 1;
            stats[cnt].capacity = capacity;
            cnt++;
        }
    }
    for (i = 0; i < cnt; i++)
        stats[i].usage_rate = (float)stats[i].count / capacity * 100;
    *res_cnt = cnt;
    return stats;
}

CollegeStat* stat_college_distribution(const Record* records, int count, int* res_cnt) {
    int max, cnt, i, j;
    CollegeStat* stats;
    if (!records || !res_cnt) return NULL;
    max = 32;
    stats = (CollegeStat*)malloc(max * sizeof(CollegeStat));
    if (!stats) return NULL;
    cnt = 0;
    for (i = 0; i < count; i++) {
        int found = -1;
        for (j = 0; j < cnt; j++) {
            if (!strcmp(stats[j].college, records[i].college)) { found = j; break; }
        }
        if (found >= 0) stats[found].count++;
        else {
            if (cnt >= max) {
                max *= 2;
                stats = (CollegeStat*)realloc(stats, max * sizeof(CollegeStat));
            }
            strncpy(stats[cnt].college, records[i].college, MAX_COLLEGE_LEN-1);
            stats[cnt].count = 1;
            cnt++;
        }
    }
    *res_cnt = cnt;
    return stats;
}

ScoreStat* stat_score_distribution(const Record* records, int count, int* res_cnt) {
    int c[5] = {0};
    int i;
    ScoreStat* stats;
    const char* levels[] = {"不及格", "及格", "中等", "良好", "优秀"};
    if (!records || !res_cnt) return NULL;
    stats = (ScoreStat*)malloc(5 * sizeof(ScoreStat));
    if (!stats) return NULL;
    for (i = 0; i < count; i++) {
        int s = records[i].score;
        if (s < 60) c[0]++;
        else if (s < 70) c[1]++;
        else if (s < 80) c[2]++;
        else if (s < 90) c[3]++;
        else c[4]++;
    }
    for (i = 0; i < 5; i++) {
        strncpy(stats[i].level, levels[i], 15);
        stats[i].count = c[i];
        stats[i].ratio = count > 0 ? (float)c[i]/count*100 : 0;
    }
    *res_cnt = 5;
    return stats;
}

int is_date_before(const char* date, const char* base) {
    return strcmp(date, base) < 0;
}

/* --- 性能测试 --- */
static double ms(clock_t s, clock_t e) {
    return (double)(e - s) * 1000.0 / CLOCKS_PER_SEC;
}

void run_performance_test(int n) {
    Record* data;
    int i, sc;
    LinkedList* list;
    AVLTree* tree;
    HashTable* table;
    clock_t s, e;
    ListNode* cur;
    Record* sorted;
    double mem;

    printf("===== 性能测试：%d 条记录 =====\n", n);
    data = generate_records(n);
    if (!data) { printf("数据生成失败\n"); return; }

    printf("\n--- 双向链表 ---\n");
    list = list_init();
    s = clock();
    for (i = 0; i < n; i++) list_insert(list, &data[i]);
    e = clock();
    printf("插入总耗时: %.2f ms\n", ms(s, e));

    s = clock();
    for (i = 0; i < 100; i++) {
        int idx = rand() % n;
        list_find_by_key(list, data[idx].student_id, data[idx].course_id);
    }
    e = clock();
    printf("单次查找平均: %.4f ms\n", ms(s,e)/100);

    s = clock();
    cur = list->head;
    while (cur) cur = cur->next;
    e = clock();
    printf("遍历耗时: %.2f ms\n", ms(s,e));

    s = clock();
    list_sort_by_score(list, 1);
    e = clock();
    printf("排序耗时: %.2f ms\n", ms(s,e));

    s = clock();
    for (i = 0; i < 100; i++) {
        int idx = rand() % n;
        list_delete(list, data[idx].student_id, data[idx].course_id);
    }
    e = clock();
    printf("单次删除平均: %.4f ms\n", ms(s,e)/100);
    printf("估算内存: %.2f MB\n", (double)sizeof(ListNode)*n/1024/1024);
    list_destroy(list);

    printf("\n--- AVL平衡树 ---\n");
    tree = avl_init();
    s = clock();
    for (i = 0; i < n; i++) avl_insert(tree, &data[i]);
    e = clock();
    printf("插入总耗时: %.2f ms\n", ms(s,e));

    s = clock();
    for (i = 0; i < 100; i++) {
        int idx = rand() % n;
        avl_find(tree, data[idx].student_id, data[idx].course_id);
    }
    e = clock();
    printf("单次查找平均: %.4f ms\n", ms(s,e)/100);

    s = clock();
    avl_traverse(tree, NULL, NULL);
    e = clock();
    printf("遍历耗时: %.2f ms\n", ms(s,e));

    s = clock();
    sorted = avl_sort_by_score(tree, 1, &sc);
    e = clock();
    printf("排序耗时: %.2f ms\n", ms(s,e));
    free(sorted);

    s = clock();
    for (i = 0; i < 100; i++) {
        int idx = rand() % n;
        avl_delete(tree, data[idx].student_id, data[idx].course_id);
    }
    e = clock();
    printf("单次删除平均: %.4f ms\n", ms(s,e)/100);
    printf("估算内存: %.2f MB\n", (double)sizeof(AVLNode)*n/1024/1024);
    avl_destroy(tree);

    printf("\n--- 哈希表(1024桶) ---\n");
    table = hash_init(1024);
    s = clock();
    for (i = 0; i < n; i++) hash_insert(table, &data[i]);
    e = clock();
    printf("插入总耗时: %.2f ms\n", ms(s,e));

    s = clock();
    for (i = 0; i < 100; i++) {
        int idx = rand() % n;
        hash_find(table, data[idx].student_id, data[idx].course_id);
    }
    e = clock();
    printf("单次查找平均: %.4f ms\n", ms(s,e)/100);

    s = clock();
    hash_traverse(table, NULL, NULL);
    e = clock();
    printf("遍历耗时: %.2f ms\n", ms(s,e));

    s = clock();
    sorted = hash_sort_by_score(table, 1, &sc);
    e = clock();
    printf("排序耗时: %.2f ms\n", ms(s,e));
    free(sorted);

    s = clock();
    for (i = 0; i < 100; i++) {
        int idx = rand() % n;
        hash_delete(table, data[idx].student_id, data[idx].course_id);
    }
    e = clock();
    printf("单次删除平均: %.4f ms\n", ms(s,e)/100);
    mem = (double)(sizeof(HashNode)*n + 1024*sizeof(HashNode*))/1024/1024;
    printf("估算内存: %.2f MB\n", mem);
    hash_destroy(table);

    free(data);
    printf("\n===== 测试完成 =====\n");
}

/* --- 主程序与交互菜单 --- */
static HashTable* g_table = NULL;

typedef struct {
    Record* array;
    int index;
    int capacity;
} CollectArg;

static void collect_cb(const Record* r, void* arg) {
    CollectArg* ca = (CollectArg*)arg;
    if (ca->index < ca->capacity)
        memcpy(&ca->array[ca->index++], r, sizeof(Record));
}

static Record* export_all(int* count) {
    int n;
    Record* arr;
    CollectArg ca;
    if (!g_table) { *count = 0; return NULL; }
    n = hash_size(g_table);
    if (n == 0) { *count = 0; return NULL; }
    arr = (Record*)malloc(n * sizeof(Record));
    if (!arr) { *count = 0; return NULL; }
    ca.array = arr;
    ca.index = 0;
    ca.capacity = n;
    hash_traverse(g_table, collect_cb, &ca);
    *count = ca.index;
    return arr;
}

static void print_record(const Record* r) {
    printf("%-12s %-8s %-16s %-10s %-16s %4.1f %-8s %-12s %3d\n",
           r->student_id, r->name, r->college, r->course_id,
           r->course_name, r->credit, r->semester, r->enroll_date, r->score);
}

static void print_all(const Record* arr, int cnt) {
    int i;
    if (cnt == 0) { printf("无记录\n"); return; }
    printf("%-12s %-8s %-16s %-10s %-16s %4s %-8s %-12s %3s\n",
           "学号", "姓名", "学院", "课程编号", "课程名", "学分", "学期", "选课日期", "成绩");
    printf("--------------------------------------------------------------------------------------------\n");
    for (i = 0; i < cnt; i++) print_record(&arr[i]);
    printf("共 %d 条记录\n", cnt);
}

static void menu_gen() {
    int n, cnt;
    Record* arr;
    printf("输入生成数量：");
    scanf("%d", &n);
    if (n <= 0) { printf("无效数量\n"); return; }
    generate_and_save(DEFAULT_FILE, n);
    printf("已生成 %d 条并保存到 %s\n", n, DEFAULT_FILE);
    if (g_table) hash_destroy(g_table);
    g_table = hash_init(BUCKET_COUNT);
    cnt = load_records_from_csv(DEFAULT_FILE, &arr);
    if (cnt > 0) {
        int i;
        for (i = 0; i < cnt; i++) hash_insert(g_table, &arr[i]);
        free(arr);
        printf("已加载 %d 条\n", cnt);
    }
}

static void menu_load() {
    char fn[256];
    Record* arr;
    int cnt, i;
    printf("文件名(默认%s)：", DEFAULT_FILE);
    scanf("%s", fn);
    if (!fn[0]) strcpy(fn, DEFAULT_FILE);
    cnt = load_records_from_csv(fn, &arr);
    if (cnt < 0) { printf("打开失败\n"); return; }
    if (g_table) hash_destroy(g_table);
    g_table = hash_init(BUCKET_COUNT);
    for (i = 0; i < cnt; i++) hash_insert(g_table, &arr[i]);
    free(arr);
    printf("加载成功，共 %d 条\n", cnt);
}

static void menu_save() {
    char fn[256];
    int cnt;
    Record* arr;
    if (!g_table || hash_size(g_table) == 0) { printf("无数据\n"); return; }
    printf("保存文件名(默认%s)：", DEFAULT_FILE);
    scanf("%s", fn);
    if (!fn[0]) strcpy(fn, DEFAULT_FILE);
    arr = export_all(&cnt);
    if (arr) {
        save_records_to_csv(fn, arr, cnt);
        free(arr);
        printf("已保存 %d 条\n", cnt);
    }
}

static void menu_insert() {
    Record r;
    if (!g_table) g_table = hash_init(BUCKET_COUNT);
    printf("学号："); scanf("%s", r.student_id);
    printf("姓名："); scanf("%s", r.name);
    printf("学院："); scanf("%s", r.college);
    printf("课程编号："); scanf("%s", r.course_id);
    printf("课程名称："); scanf("%s", r.course_name);
    printf("学分："); scanf("%f", &r.credit);
    printf("学期(如2024-02)："); scanf("%s", r.semester);
    printf("选课日期(YYYY-MM-DD)："); scanf("%s", r.enroll_date);
    printf("成绩："); scanf("%d", &r.score);
    if (hash_insert(g_table, &r) == 0) printf("插入成功\n");
    else printf("插入失败\n");
}

static void menu_del() {
    char sid[MAX_ID_LEN], cid[MAX_COURSE_ID_LEN];
    if (!g_table || !hash_size(g_table)) { printf("无数据\n"); return; }
    printf("学号："); scanf("%s", sid);
    printf("课程编号："); scanf("%s", cid);
    if (hash_delete(g_table, sid, cid) == 0) printf("删除成功\n");
    else printf("未找到记录\n");
}

static void menu_modify() {
    char sid[MAX_ID_LEN], cid[MAX_COURSE_ID_LEN];
    Record* r;
    if (!g_table || !hash_size(g_table)) { printf("无数据\n"); return; }
    printf("学号："); scanf("%s", sid);
    printf("课程编号："); scanf("%s", cid);
    r = hash_find(g_table, sid, cid);
    if (!r) { printf("未找到\n"); return; }
    printf("当前成绩：%d\n", r->score);
    printf("新成绩："); scanf("%d", &r->score);
    printf("修改成功\n");
}

static void menu_find() {
    int opt;
    if (!g_table || !hash_size(g_table)) { printf("无数据\n"); return; }
    printf("1.按学号查找 2.按课程名模糊查找：");
    scanf("%d", &opt);
    if (opt == 1) {
        char sid[MAX_ID_LEN];
        int cnt;
        Record* res;
        printf("学号："); scanf("%s", sid);
        res = hash_find_by_student_id(g_table, sid, &cnt);
        print_all(res, cnt);
        free(res);
    } else if (opt == 2) {
        char kw[MAX_COURSE_NAME_LEN];
        int total, cnt;
        Record *all, *res;
        FilterCondition cond;
        memset(&cond, 0, sizeof(cond));
        printf("关键字："); scanf("%s", kw);
        strncpy(cond.course_name, kw, MAX_COURSE_NAME_LEN-1);
        cond.course_name_fuzzy = 1;
        cond.score_min = cond.score_max = -1;
        all = export_all(&total);
        res = filter_records(all, total, &cond, &cnt);
        print_all(res, cnt);
        free(res); free(all);
    }
}

static void menu_filter() {
    FilterCondition cond;
    char buf[256];
    int total, cnt;
    Record *all, *res;
    if (!g_table || !hash_size(g_table)) { printf("无数据\n"); return; }
    memset(&cond, 0, sizeof(cond));
    cond.score_min = cond.score_max = -1;

    printf("课程名关键字(回车跳过)："); scanf("%s", buf);
    if (buf[0]) { strncpy(cond.course_name, buf, MAX_COURSE_NAME_LEN-1); cond.course_name_fuzzy = 1; }
    printf("学期(回车跳过)："); scanf("%s", buf);
    if (buf[0]) strncpy(cond.semester, buf, MAX_SEMESTER_LEN-1);
    printf("成绩下限(回车跳过)："); scanf("%s", buf);
    if (buf[0] && atoi(buf)>=0) cond.score_min = atoi(buf);
    printf("成绩上限(回车跳过)："); scanf("%s", buf);
    if (buf[0] && atoi(buf)>=0) cond.score_max = atoi(buf);
    printf("学院(回车跳过)："); scanf("%s", buf);
    if (buf[0]) strncpy(cond.college, buf, MAX_COLLEGE_LEN-1);

    all = export_all(&total);
    res = filter_records(all, total, &cond, &cnt);
    print_all(res, cnt);

    if (cnt > 0) {
        char ch;
        printf("导出到文件？(Y/N)："); scanf(" %c", &ch);
        if (ch == 'Y' || ch == 'y') {
            char fn[256];
            printf("文件名："); scanf("%s", fn);
            save_records_to_csv(fn, res, cnt);
            printf("已导出\n");
        }
    }
    free(res); free(all);
}

static void menu_sort() {
    int kcnt, i, total;
    SortKey keys[5];
    Record* all;
    if (!g_table || !hash_size(g_table)) { printf("无数据\n"); return; }
    printf("排序关键字数量：");
    scanf("%d", &kcnt);
    if (kcnt <=0 || kcnt >5) { printf("无效数量\n"); return; }
    printf("可选字段：score student_id course_name college enroll_date\n");
    for (i = 0; i < kcnt; i++) {
        printf("第%d个字段：", i+1); scanf("%s", keys[i].field);
        printf("升序1/降序0："); scanf("%d", &keys[i].ascending);
    }
    all = export_all(&total);
    sort_records(all, total, keys, kcnt);
    print_all(all, total);
    free(all);
}

static void menu_stat() {
    int opt, total, i;
    Record* all;
    if (!g_table || !hash_size(g_table)) { printf("无数据\n"); return; }
    printf("1.课程选课人数 2.学院分布 3.成绩分布：");
    scanf("%d", &opt);
    all = export_all(&total);
    if (opt == 1) {
        int cap, cnt;
        CourseStat* s;
        printf("课程容量："); scanf("%d", &cap);
        s = stat_course_enrollment(all, total, cap, &cnt);
        printf("%-10s %-16s %6s %6s %8s\n", "编号", "课程名", "人数", "容量", "使用率");
        for (i = 0; i < cnt; i++)
            printf("%-10s %-16s %6d %6d %7.1f%%\n",
                   s[i].course_id, s[i].course_name, s[i].count, s[i].capacity, s[i].usage_rate);
        free(s);
    } else if (opt == 2) {
        int cnt;
        CollegeStat* s;
        s = stat_college_distribution(all, total, &cnt);
        printf("%-16s %6s\n", "学院", "人数");
        for (i = 0; i < cnt; i++)
            printf("%-16s %6d\n", s[i].college, s[i].count);
        free(s);
    } else if (opt == 3) {
        int cnt;
        ScoreStat* s;
        s = stat_score_distribution(all, total, &cnt);
        printf("%-6s %6s %6s\n", "等级", "人数", "占比");
        for (i = 0; i < cnt; i++)
            printf("%-6s %6d %5.1f%%\n", s[i].level, s[i].count, s[i].ratio);
        free(s);
    }
    free(all);
}

static void menu_batch_del() {
    const char* base = "2023-09-01";
    int total, ecnt, i;
    Record* all;
    typedef struct { char sid[MAX_ID_LEN]; char cid[MAX_COURSE_ID_LEN]; } Key;
    Key* expire;
    char ch;

    if (!g_table || !hash_size(g_table)) { printf("无数据\n"); return; }
    printf("基准日期：2026-09-01，删除早于 %s 的记录\n", base);
    all = export_all(&total);
    expire = (Key*)malloc(total * sizeof(Key));
    ecnt = 0;
    for (i = 0; i < total; i++) {
        if (is_date_before(all[i].enroll_date, base)) {
            strncpy(expire[ecnt].sid, all[i].student_id, MAX_ID_LEN-1);
            strncpy(expire[ecnt].cid, all[i].course_id, MAX_COURSE_ID_LEN-1);
            ecnt++;
        }
    }
    printf("过期记录共 %d 条\n", ecnt);
    if (ecnt == 0) { free(expire); free(all); return; }
    printf("确认删除？(Y/N)："); scanf(" %c", &ch);
    if (ch == 'Y' || ch == 'y') {
        for (i = 0; i < ecnt; i++)
            hash_delete(g_table, expire[i].sid, expire[i].cid);
        printf("已删除 %d 条\n", ecnt);
    } else printf("已取消\n");
    free(expire);
    free(all);
}

static void print_menu() {
    printf("\n===== 选课记录管理系统 =====\n");
    printf("1. 生成测试数据\n");
    printf("2. 加载数据文件\n");
    printf("3. 保存数据文件\n");
    printf("4. 插入记录\n");
    printf("5. 删除记录\n");
    printf("6. 修改成绩\n");
    printf("7. 查找记录\n");
    printf("8. 多条件筛选\n");
    printf("9. 多关键字排序\n");
    printf("10. 统计分析\n");
    printf("11. 批量删除过期记录\n");
    printf("12. 多结构性能测试\n");
    printf("0. 退出\n");
    printf("请选择：");
}

int main() {
    int opt;
    g_table = hash_init(BUCKET_COUNT);
    while (1) {
        print_menu();
        scanf("%d", &opt);
        switch (opt) {
            case 1: menu_gen(); break;
            case 2: menu_load(); break;
            case 3: menu_save(); break;
            case 4: menu_insert(); break;
            case 5: menu_del(); break;
            case 6: menu_modify(); break;
            case 7: menu_find(); break;
            case 8: menu_filter(); break;
            case 9: menu_sort(); break;
            case 10: menu_stat(); break;
            case 11: menu_batch_del(); break;
            case 12: {
                int n;
                printf("测试数据规模："); scanf("%d", &n);
                if (n > 0) run_performance_test(n);
                break;
            }
            case 0:
                printf("正在保存并退出...\n");
                if (hash_size(g_table) > 0) {
                    int cnt;
                    Record* arr = export_all(&cnt);
                    if (arr) { save_records_to_csv(DEFAULT_FILE, arr, cnt); free(arr); }
                }
                hash_destroy(g_table);
                printf("再见！\n");
                return 0;
            default: printf("无效选项\n");
        }
    }
    return 0;
}
