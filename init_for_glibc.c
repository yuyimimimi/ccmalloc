#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "core/ccmalloc.h"




static __thread struct thread_alloc_state tls_state = { 
    .cpu_number = -1
};

void* this_alloc(size_t size){
     if (tls_state.cpu_number == -1){
       thread_alloc_state_init(&tls_state,(struct ccmalloc *)page_map_start_address);
    }
    return ccmalloc_alloc((struct ccmalloc *)page_map_start_address,size,&tls_state);
}


void this_free(void* address){
    if(address == NULL){
        return; 
    }
    ccmalloc_free((struct ccmalloc *)page_map_start_address,&tls_state,address);
}


int this_init() 
{
    struct ccmalloc * ccmalloc =  ccmalloc_init(&config);
    if(ccmalloc == NULL){
        printf("can not init ccmalloc");
        while (1){} 
        return -1;
    }
    return 0;
}

