// Řešení IFJ, 23.9.2025
// Autor: Andrej Vadovsky,xvadova00,FIT

#include "symtable.h"

struct htab_item 
{
    htab_pair_t pair;        
    bool occupied;
    bool deleted;
};

struct htab
{
    size_t size;       
    size_t arr_size;    
    struct htab_item arr[]; 
};

htab_t *htab_init(size_t n)
{
    htab_t *tabulka=NULL;
    size_t size=((n*12)+9)/10; //zoberem rezervu 20% z predom odhadovanej velkosti n a zaokruhlujem nahor
    tabulka=malloc(sizeof(htab_t)+ sizeof(struct htab_item)*size);
    if(tabulka==NULL)
    {
        fprintf(stderr,"Inicialization failed\n");
        return NULL;
    }
    tabulka->size=0;
    tabulka->arr_size=size;
    for(size_t i=0;i<tabulka->arr_size;i++) 
    {
        tabulka->arr[i].occupied=0;
        tabulka->arr[i].deleted=0;
        tabulka->arr[i].pair.key=NULL;
        tabulka->arr[i].pair.value=0;
    }
    return tabulka;
}

htab_pair_t * htab_lookup_add(htab_t * t, htab_key_t key)
{
    int first=-1;
    if(t->size==t->arr_size)
    {
        return NULL;
    }
    size_t limitCalculator=0;
    size_t index=htab_hash_function(key)%t->arr_size;
    while(1)
    {
        if(t->arr[index].occupied==1 && strcmp(t->arr[index].pair.key,key)==0)
        {
            t->arr[index].pair.value++;
            return &t->arr[index].pair;
        }
        else if(t->arr[index].occupied==1 && strcmp(t->arr[index].pair.key,key)!=0)
        {
            if(index==t->arr_size-1)
            {
                index=-1;
            }
            index++;
            limitCalculator++;
            if(limitCalculator>=t->arr_size)
            {
                if(first==-1)
                {
                    return NULL;
                }
                t->size++;
                t->arr[first].pair.key=malloc(strlen(key)+1);
                if(t->arr[first].pair.key==NULL)
                {
                    return NULL;
                }
                strcpy((char*)t->arr[first].pair.key,key);
                t->arr[first].deleted=false;
                t->arr[first].occupied=true;
                t->arr[first].pair.value=1;
                return &t->arr[first].pair;
            }
            continue;
        }
        else if(t->arr[index].deleted==0 && t->arr[index].occupied==0)
        {
            t->size++;
            t->arr[index].pair.key=malloc(strlen(key)+1);
            if(t->arr[index].pair.key==NULL)
            {
                return NULL;
            }
            strcpy((char*)t->arr[index].pair.key,key);
            t->arr[index].deleted=false;
            t->arr[index].occupied=true;
            t->arr[index].pair.value=1;
            return &t->arr[index].pair;
        }
        else
        {
            first=index;
            if(index==t->arr_size-1)
            {
                index=-1;
            }
            index++;
        }
    }
}

size_t htab_size(const htab_t * t)
{
    return t->size;
}

size_t htab_bucket_count(const htab_t * t)
{
    return t->arr_size;
}

size_t htab_hash_function(const char *str) 
{
    uint32_t h=0;     
    const unsigned char *p;
    for(p=(const unsigned char*)str; *p!='\0'; p++)
        h = 65599*h + *p;
    return h;
}

void htab_clear(htab_t * t)
{
    for(size_t i=0;i<t->arr_size;i++)
    {
        if(t->arr[i].occupied==1)
        {
            free((char*)t->arr[i].pair.key);
            t->arr[i].occupied = false;
            t->arr[i].deleted = false;
            t->arr[i].pair.value=0;
            t->arr[i].pair.key = NULL;
        }
    }
    t->size=0;
}

void htab_free(htab_t * t)
{
    htab_clear(t);
    free(t);
}

void htab_for_each(htab_t * t, void (*f)(htab_pair_t *data))
{
    for(size_t i=0;i<t->arr_size;i++) 
    {
        if(t->arr[i].occupied==1)
        {
            f(&t->arr[i].pair); 
        }
    }
}

htab_pair_t * htab_find(htab_t * t, htab_key_t key)
{
    size_t limitCalculator=0;
    for(size_t i=htab_hash_function(key)%t->arr_size;limitCalculator<t->arr_size;i++)
    {
        if(t->arr[i].occupied==1)
        {
            if(strcmp(t->arr[i].pair.key,key)==0)
            {
                return &t->arr[i].pair;
            }   
        }
        limitCalculator++;
        if(i==t->arr_size-1)
        {
            i=-1;
        }
    }
    return NULL;
}

bool htab_erase(htab_t * t, htab_key_t key)
{
    size_t limitCalculator=0;
    for(size_t i=htab_hash_function(key)%t->arr_size;limitCalculator<t->arr_size;i++)
    {
        if(t->arr[i].occupied==1)
        {
            if(strcmp(t->arr[i].pair.key,key)==0)
            {
                free((char*)t->arr[i].pair.key);
                t->arr[i].occupied = false;
                t->arr[i].deleted = true;
                t->arr[i].pair.key = NULL;
                t->arr[i].pair.value = 0;
                t->size--;
            return true;
            }   
        }
        limitCalculator++;
        if(i==t->arr_size-1)
        {
            i=-1;
        }
    }
    return false;
}