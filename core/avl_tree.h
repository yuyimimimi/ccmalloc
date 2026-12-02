#pragma once

#ifndef  AVL_TREE_H
#define  AVL_TREE_H



struct __Avl_tree_node {
    int key;
    void* value;
    int height;
    memory_deallocator_t Avl_tree_node_free_fn;
    struct __Avl_tree_node* left;
    struct __Avl_tree_node* right;
};

struct Avl_tree_head
{
    struct __Avl_tree_node* root;
    memory_allocator_t Avl_tree_node_alloc_fn;
    memory_deallocator_t   Avl_tree_node_free_fn;
    memory_allocator_t Avl_tree_head_alloc_fn;
    memory_deallocator_t   Avl_tree_head_free_fn;
};

static inline struct Avl_tree_head* __Avl_tree_create(memory_allocator_t head_alloc_fn, memory_allocator_t node_alloc_fn, memory_deallocator_t head_free_fn, memory_deallocator_t node_free_fn)
{
    if (head_alloc_fn == NULL || node_alloc_fn == NULL || head_free_fn == NULL || node_free_fn == NULL) 
        return NULL;
    struct Avl_tree_head* new = (struct Avl_tree_head*)head_alloc_fn(sizeof(struct Avl_tree_head));
    if (new == NULL) {
        return NULL;
    }
    new->root = NULL;
    new->Avl_tree_node_alloc_fn = node_alloc_fn;
    new->Avl_tree_node_free_fn = node_free_fn;
    new->Avl_tree_head_alloc_fn = head_alloc_fn;
    new->Avl_tree_head_free_fn = head_free_fn;
    return new;
}


static inline void __Avl_tree_delete_head(struct Avl_tree_head* head) 
{
    if(head->Avl_tree_head_free_fn)
    head->Avl_tree_head_free_fn(head);
}
static inline struct Avl_tree_head* __Avl_tree_head_copy(struct Avl_tree_head* old,
    memory_allocator_t head_alloc_fn, memory_allocator_t node_alloc_fn,
    memory_deallocator_t head_free_fn, memory_deallocator_t node_free_fn
)
{
    if (old == NULL) return NULL;
    if (head_alloc_fn == NULL) head_alloc_fn = old->Avl_tree_head_alloc_fn;
    if (node_alloc_fn == NULL) node_alloc_fn = old->Avl_tree_node_alloc_fn;
    if (head_free_fn == NULL) head_free_fn = old->Avl_tree_head_free_fn;
    if (node_free_fn == NULL) node_free_fn = old->Avl_tree_node_free_fn;
    struct Avl_tree_head* new = __Avl_tree_create(head_alloc_fn, node_alloc_fn, head_free_fn, node_free_fn);
    if (new == NULL) return NULL;
    return new;
}

static inline struct __Avl_tree_node* __Avl_tree_node_create(struct Avl_tree_head* head, int key, void* value)
{
    struct __Avl_tree_node* new = (struct __Avl_tree_node*)head->Avl_tree_node_alloc_fn(sizeof(struct __Avl_tree_node));
    if (new == NULL) {
        return NULL;
    }
    new->key = key;
    new->value = value;
    new->height = 0; // New node is initially added at leaf
    new->left = NULL;
    new->right = NULL;
    new->Avl_tree_node_free_fn = head->Avl_tree_node_free_fn;
    return new;
}

static inline void __Avl_tree_node_delete(struct __Avl_tree_node* node) {
    node->Avl_tree_node_free_fn(node);
}

static inline struct __Avl_tree_node* __Avl_tree_node_copy(struct Avl_tree_head* new_tree, struct __Avl_tree_node* cp_node)
{
    struct __Avl_tree_node* new = __Avl_tree_node_create(new_tree, cp_node->key, cp_node->value);
    new->height = cp_node->height;
    return new;
}

static inline int __Avl_tree_copy(struct Avl_tree_head* new_tree,
    struct __Avl_tree_node** node,
    struct __Avl_tree_node** new_node)
{
    int flag = 0;
    if (*node != NULL)
    {
        struct __Avl_tree_node* new = __Avl_tree_node_copy(new_tree, *node); //���ƽڵ� 
        if (new == NULL) return -1;
        *new_node = new;
        if ((*node)->left) {
            flag = __Avl_tree_copy(new_tree, &(*node)->left, &(*new_node)->left);
        }
        if (flag == -1) return -1;
        if ((*node)->right) {
            flag = __Avl_tree_copy(new_tree, &(*node)->right, &(*new_node)->right);
        }
        if (flag == -1) return -1;
    }
    return 0;
}

static inline void __Avl_tree_destory(struct __Avl_tree_node* root)
{
    if (root == NULL) return;
    if (root->left) {
        __Avl_tree_destory(root->left);
    }
    if (root->right) {
        __Avl_tree_destory(root->right);
    }
    __Avl_tree_node_delete(root);
}

static inline int __Avl_tree_check_need_rotate(struct __Avl_tree_node* node)
{
    int L = -1;
    int R = -1;
    if (node->left)
        L = node->left->height;
    if (node->right)
        R = node->right->height;
    return L - R;
}


static inline int __Avl_tree_node_height_update(struct __Avl_tree_node* node)
{
    int height_L = -1;
    int height_R = -1;

    if (node->left) height_L = node->left->height;
    if (node->right)height_R = node->right->height;

    int new_height = ((height_L) > (height_R) ? (height_L) : (height_R)) + 1;

    if (new_height != node->height) {
        node->height = new_height;
        return 1;
    }
    else {
        return 0;
    }
}
static inline struct __Avl_tree_node* __Avl_tree_left_rotate(struct __Avl_tree_node* unbalance_node)//������������
{
    struct __Avl_tree_node* R = unbalance_node->right;
    struct __Avl_tree_node* RL = unbalance_node->right->left;
    R->left = unbalance_node;
    unbalance_node->right = RL;
    __Avl_tree_node_height_update(unbalance_node);
    __Avl_tree_node_height_update(R);
    return R;
}

static inline struct __Avl_tree_node* __Avl_tree_right_rotate(struct __Avl_tree_node* unbalance_node)
{
    struct __Avl_tree_node* L = unbalance_node->left;
    struct __Avl_tree_node* LR = unbalance_node->left->right;
    L->right = unbalance_node;
    unbalance_node->left = LR;
    __Avl_tree_node_height_update(unbalance_node);
    __Avl_tree_node_height_update(L);
    return L;
}
static inline struct __Avl_tree_node* __Avl_tree_rotate_RL(struct __Avl_tree_node* unbalance_node)
{
    unbalance_node->right = __Avl_tree_right_rotate(unbalance_node->right);
    return __Avl_tree_left_rotate(unbalance_node);
}
static inline struct __Avl_tree_node* __Avl_tree_rotate_LR(struct __Avl_tree_node* unbalance_node)
{
    unbalance_node->left = __Avl_tree_left_rotate(unbalance_node->left);
    return __Avl_tree_right_rotate(unbalance_node);
}

static inline struct __Avl_tree_node* __Avl_tree_rotate_node(struct __Avl_tree_node* unbalance_node)
{
    int balance = __Avl_tree_check_need_rotate(unbalance_node);
    int child_balance;

    if (balance > 1)
    {
        child_balance = __Avl_tree_check_need_rotate(unbalance_node->left);
        if (child_balance >= 0)  // LL���
        {
            return __Avl_tree_right_rotate(unbalance_node);
        }
        else  // LR���  
        {
            return __Avl_tree_rotate_LR(unbalance_node);
        }
    }
    else if (balance == -2)
    {
        child_balance = __Avl_tree_check_need_rotate(unbalance_node->right);
        if (child_balance <= 0)  // RR���
        {
            return __Avl_tree_left_rotate(unbalance_node);
        }
        else  // RL���
        {
            return __Avl_tree_rotate_RL(unbalance_node);
        }
    }
    return NULL;
}

static inline int __Avl_tree_insert_node(struct __Avl_tree_node** node, struct __Avl_tree_node* new)
{
    int flag = 0;

    if (*node == NULL) {
        *node = new;
        new->height = 0;
        return 1;          //�ɹ�����
    }
    else if ((*node)->key == new->key)
    {
        return -1;        //����ʧ��
    }
    else if ((*node)->key > new->key)
    {
        flag = __Avl_tree_insert_node(&(*node)->left, new);
    }
    else
    {
        flag = __Avl_tree_insert_node(&(*node)->right, new);
    }

    if (flag == -1) { //����ʧ��
        return -1;
    }
    if (flag == 0) {  //����ɹ�����������߶�
        return 0;
    }
    if (flag == 1)
    {
        if (__Avl_tree_node_height_update(*node))
        {
            if (__Avl_tree_check_need_rotate(*node) > 1 || __Avl_tree_check_need_rotate(*node) < -1) { // ����Ƿ�ʧ�� (ƽ������ > 1 �� < -1)
                *node = __Avl_tree_rotate_node(*node);
                return 1;
            }
            return 1;
        }
        return 0;
    }
}

static inline struct __Avl_tree_node* __Avl_tree_find_max(struct __Avl_tree_node* node) {
    if (node->right) {
        return __Avl_tree_find_max(node->right);
    }
    else
        return node;
}
static inline struct __Avl_tree_node* __Avl_tree_find_mini(struct __Avl_tree_node* node) {
    if (node->left) {
        return __Avl_tree_find_mini(node->left);
    }
    else
        return node;
}

static inline int __Avl_tree_delete_node(struct __Avl_tree_node** node, int key)
{
    if (*node == NULL)
    {
        return -1; // ɾ��ʧ�ܣ�δ�ҵ��ڵ�
    }

    int flag = 1;
    if (key < (*node)->key)
    {
        flag = __Avl_tree_delete_node(&(*node)->left, key);
    }
    else if (key > (*node)->key)
    {
        flag = __Avl_tree_delete_node(&(*node)->right, key);
    }
    else
    {
        struct __Avl_tree_node* temp = *node;

        if ((*node)->left == NULL)
        {
            *node = (*node)->right;     // ������������Ϊ NULL����Ϊ�¸�
            flag = 2;                   // �ڵ㱻�Ƴ����߶�һ������ (����ԭ������Ϊ NULL)
        }
        else if ((*node)->right == NULL)
        {
            *node = (*node)->left;          // ��������Ϊ�¸�
            flag = 2;                       // �ڵ㱻�Ƴ����߶�һ������
        }
        else   // �ҵ��������е���С�ڵ� (Successor) ���滻��ǰ�ڵ�
        {
            struct __Avl_tree_node* successor = __Avl_tree_find_mini((*node)->right);
            (*node)->key = successor->key;
            (*node)->value = successor->value;
            flag = __Avl_tree_delete_node(&(*node)->right, successor->key);
        }
        if (flag == 2) //ɾ����һ���ڵ�
        {
            __Avl_tree_node_delete(temp); //ɾ�����ͷŵĽڵ�
            return 1;   // ����1 ��ʾ�ڵ㱻ɾ���Ҹ߶ȿ��ܼ���
        }
    }
    if (flag == 0)
    {
        return 0; // ɾ���ɹ��߶Ȳ�����߲���Ҫ�����߶�
    }
    if (flag == -1)   //ɾ��ʧ����ֱ�ӷ���
    {
        return -1;
    }
    if (flag == 1)
    {
        __Avl_tree_node_height_update(*node);
        if (__Avl_tree_check_need_rotate(*node) > 1 || __Avl_tree_check_need_rotate(*node) < -1)// ����Ƿ�ʧ�� (ƽ������ > 1 �� < -1)
        {
            *node = __Avl_tree_rotate_node(*node);
        }
        return 1;
    }
}



static void** __Avl_tree_select_value(struct __Avl_tree_node* node, int key)
{
    if (node == NULL) return NULL;
    if (key == (int)node->key) {
        return &node->value;
    }
    else if (key < (int)node->key) {
        return __Avl_tree_select_value(node->left, key);
    }
    else {
        return __Avl_tree_select_value(node->right, key);
    }
}



static void** __avl_tree_find_ceiling(struct __Avl_tree_node* node, int key) //寻找最小上界
{
    if (node == NULL) return NULL;
    if (key == node->key) {                                      //如果匹配直接返回
        return &node->value;
    }
    else if (key < node->key) {
        void** data = __avl_tree_find_ceiling(node->left, key); //检查左子树的返回值
        return (data == NULL)? &node->value : data;
    }
    else {
        return __avl_tree_find_ceiling(node->right, key);
    }
}


//---------------------------------�·�Ϊ����ӿ�---------------------------------//



static void inline Avl_tree_change_node_alloc_fn(struct Avl_tree_head* tree, memory_allocator_t new_alloc_fn, memory_deallocator_t new_free_fn)
{
    tree->Avl_tree_node_alloc_fn = new_alloc_fn;
    tree->Avl_tree_node_free_fn = new_free_fn;
}

static void Avl_tree_format(struct Avl_tree_head* tree_head, memory_allocator_t node_alloc_fn, memory_deallocator_t node_free_fn)
{
    tree_head->root = NULL;
    tree_head->Avl_tree_head_alloc_fn = NULL;
    tree_head->Avl_tree_head_free_fn = NULL;
    tree_head->Avl_tree_node_alloc_fn = node_alloc_fn;
    tree_head->Avl_tree_node_free_fn = node_free_fn;
}

static inline struct  Avl_tree_head* Avl_tree_create(memory_allocator_t head_alloc_fn, memory_allocator_t node_alloc_fn,
    memory_deallocator_t head_free_fn, memory_deallocator_t node_free_fn)
{
    return __Avl_tree_create(head_alloc_fn, node_alloc_fn, head_free_fn, node_free_fn);
}


static void Avl_tree_destory(struct Avl_tree_head* tree)
{
    __Avl_tree_destory(tree->root);
    __Avl_tree_delete_head(tree);
}


static struct Avl_tree_head* Avl_tree_copy(struct Avl_tree_head* old,
    memory_allocator_t head_alloc_fn, memory_allocator_t node_alloc_fn,
    memory_deallocator_t head_free_fn, memory_deallocator_t node_free_fn
)
{
    struct Avl_tree_head* new = __Avl_tree_head_copy(old, head_alloc_fn, node_alloc_fn, head_free_fn, node_free_fn);
    if (new == NULL) return NULL;

    int flag = __Avl_tree_copy(new, &old->root, &new->root);
    if (flag == -1) {
        Avl_tree_destory(new);
    }
    return new;
}


static inline int Avl_tree_save_value(struct Avl_tree_head* head, int key, void* value)
{
    if (head == NULL)return -1;
    struct __Avl_tree_node* new = __Avl_tree_node_create(head, key, value);
    if (new == NULL) 
    {
        //printf("can not create node\n");
        return -ENOMEM;
    }
    int ret = __Avl_tree_insert_node(&head->root, new);
    if (ret == -1) 
    {
        //printf("can not insert node\n");
        __Avl_tree_node_delete(new);
        return -EEXIST;
    }    
    return ret;
} 

static inline int Avl_tree_delete_value(struct Avl_tree_head* head, int key)
{
    if (head == NULL)return -1;
    return __Avl_tree_delete_node(&head->root, key);
}


static inline void* Avl_tree_select_value(struct Avl_tree_head* head, int key) //����дʽ���ƣ�����ʱ�򲻼���
{
    struct __Avl_tree_node* node = head->root;
    void** data = __Avl_tree_select_value(node, key);
    return *data;
}

static inline void* avl_tree_select_ceiling(struct Avl_tree_head* head, int key)
{
    struct __Avl_tree_node* node = head->root;
    void** data = __avl_tree_find_ceiling(node, key);
    if (data == NULL) 
        return NULL;
    return *data;
}

static inline void Avl_tree_change_value(struct Avl_tree_head* head, void* value, int key) //����дʽ���ƣ�����ʱ�򲻼���
{
    struct __Avl_tree_node* node = head->root;
    void** data = __Avl_tree_select_value(node, key);
    *data = value;
}

static void Avl_tree_swap_alloc_fn(struct Avl_tree_head* this, memory_allocator_t node_alloc_fn, memory_deallocator_t node_free_fn)
{
    this->Avl_tree_node_alloc_fn = node_alloc_fn;
    this->Avl_tree_node_free_fn = node_free_fn;
}

#endif // 0



