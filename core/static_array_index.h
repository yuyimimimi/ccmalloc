#ifndef STATIC_ARRAY_LIST_INDEX_H_
#define STATIC_ARRAY_LIST_INDEX_H_

struct static_array_index 
{
    size_t useful_nodes;
    size_t length;
    p_memory_deallocator_t this_free_fn;
    void* alloc_struct;
};




static inline size_t static_index_get_size(int length)
{
    size_t size = sizeof(struct static_array_index) + (sizeof(int) + sizeof(void*))*length;
    return size;
}

static inline struct static_array_index * static_index_create(void* alloc_struct,p_memory_allocator_t this_alloc_fn, p_memory_deallocator_t this_free_fn,int length)
{
    struct static_array_index *index = this_alloc_fn(alloc_struct,sizeof(struct static_array_index) + (sizeof(int) + sizeof(void*))*length);
    if(index == NULL) {
        return NULL;
    }
    index->useful_nodes = length;
    index->length = 0;
    index->this_free_fn = this_free_fn;
    index->alloc_struct = alloc_struct;
    return index;
}

static inline void  static_index_release(struct static_array_index *this){
    this->this_free_fn(this->alloc_struct,this);
}

static inline void* static_index_select(struct static_array_index *this,int key){
    int i = 0;
    int j = this->length;
    int k;

    int *  key_array = (int * )((char*)this + sizeof(struct static_array_index));
    void** data_array =(void**)((char*)this + sizeof(struct static_array_index) + sizeof(int) * this->useful_nodes);
    
    while(j != i)
    {
        k = (i+j) >> 1;
        if      (key_array[k] == key){
           return data_array[k];
        }
        else if (key_array[k] < key){
            i = k + 1 ;
        }
        else if (key_array[k] > key){
            j = k;
        }
    }
    return NULL;
}


static inline void* static_index_select_ceiling(struct static_array_index *this,int key){
    int i = 0;
    int j = this->length;
    int k;
    
    int *  key_array = (int * )((char*)this + sizeof(struct static_array_index));
    void** data_array =(void**)((char*)this + sizeof(struct static_array_index) + sizeof(int) * this->useful_nodes);
    while(j != i)
    {
        k = (i+j) >> 1;
        if  (key_array[k] == key){
            return data_array[k];
        }
        else if (key_array[k] < key){
            i = k + 1 ;
        }
        else if(key_array[k] > key){
            j = k;
        }
    }

    if(i < this->length){
        return data_array[i];
    }

    return NULL;
}

static inline int static_index_save(struct static_array_index *this, int key, void* data) {
    if (this->length == this->useful_nodes) {
        return -ENOMEM;
    }
    if (static_index_select(this, key) != NULL) {
        return -EEXIST;
    }

    int *key_array = (int *)((char*)this + sizeof(struct static_array_index));
    void **data_array = (void**)((char*)this + sizeof(struct static_array_index) + 
                                sizeof(int) * this->useful_nodes);

    int i = 0;
    for (; i < this->length; i++) {
        if (key_array[i] > key) {
            break;
        }
    }

    for (int j = this->length; j > i; j--) {
        key_array[j] = key_array[j - 1];
        data_array[j] = data_array[j - 1];
    }

    key_array[i] = key;
    data_array[i] = data;
    this->length++;
    return 0;
}



static inline void static_index_set_ceiling(struct static_array_index *this,int key,void* data)
{
    int i = 0;
    int j = this->length;
    int k;
    
    int *  key_array = (int * )((char*)this + sizeof(struct static_array_index));
    void** data_array =(void**)((char*)this + sizeof(struct static_array_index) + sizeof(int) * this->useful_nodes);

    while(j != i)
    {
        k = (i+j) >> 1;
        if      (key_array[k] == key){
            data_array[k] = data;
        }
        else if (key_array[k] < key){
            i = k + 1 ;
        }
        else if(key_array[k] > key){
            j = k;
        }
    }
    if(i < this->length){
        data_array[i] = data;
    }
}



static inline void* static_index_get_data(struct static_array_index *this,int number)
{
    if(number > this->length)
        return NULL;

    void** data_array =(void**)((char*)this + sizeof(struct static_array_index) + sizeof(int) * this->useful_nodes);

    return data_array[number];
}

static inline size_t static_index_get_length(struct static_array_index *this){
    return this->length;
}

#endif
