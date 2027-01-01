/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef MAP_H_
#define MAP_H_

#include <std/mm.h>

#define MAP_INITIAL_CAPACITY 16
#define MAP_LOAD_FACTOR      0.5

typedef struct {
    long  key;
    void* value;
    int   used;
} map_entry_t;

typedef struct {
    long          capacity;
    long          index;
    map_entry_t*  entries;
} map_iter_t;

typedef struct {
    /* information flags */
    int           cmp : 1;  /* cmp ability           */
    unsigned long hash;     /* map hash for cmp      */
    char          compr;    /* map compressed state  */

    /* map information   */
    long          size;     /* count of used entries */
    long          capacity; /* entier entries size   */
    map_entry_t*  entries;  /* map body              */
} map_t;

/* Map doesn't save a general hash sum */
#define MAP_NO_CMP 0

/* Map will save a general hash sum for fast comparison
   Note: This flag will force map to re-hash it's general hash sum in every Write-operation */
#define MAP_CMP    1

/* map_init function allocate memory for map memory and setup all necessary flags.
   This map uses linearprob approuch as hashing strategy. 
   Params:
       - `m` - Map object.
       - `cmp` - Support map_equals function flag.
                 Note: map_equals works only with two m.cmp maps.
                 Note 2: Use MAP_NO_CMP and MAP_CMP flags for this field.
   
   Returns 1 if initialization succeeds, otherwise 0. */
int map_init(map_t* m, int cmp);

/* map_put function save void* data to map with k-key.
   Params:
       - `m` - Map object. 
       - `k` - Long key.
       - `v` - Data for store.
               Note: Data can be not only an allocated data. 
                     For instance, to store integeres, just provide them with (void*).
   
   Returns 1 if insertion succeeds, otherwise 0. */
int map_put(map_t* m, long k, void* v);

/* map_get function will store pointer (or value) in v from m map.
   Params:
       - `m` - Map object.
       - `k` - Object key for loading from map.
       - `v` - Target location for loading.
               Note: This function will return POINTER to object, not a copy.
               Note 2: To retrive a value, use (void**)&something structure.
   
   Returns 1 if lookup succeeds, otherwise 0. */
int map_get(map_t* m, long k, void** v);

/* map_copy function copy all content and information from src to dst map.
   Note: ! Don't map_init(dst, ...) before map_copy, due to background allocation in map_copy !
   Params:
       - `dst` - Destination map for copy process.
       - `src` - Source map, where data is taken.
   
   Returns 1 if copying succeeds, otherwise 0. */
int map_copy(map_t* dst, map_t* src);

/* map_remove function will remove data from map with provided key.
   Note: This function will not free data, that placed by this key.
         You should do it by youreself. 
   Params:
       - `m` - Map object.
       - `k` - Object key for remove.
   
   Returns 1 if removal succeeds, otherwise 0. */
int map_remove(map_t* m, long k);

/* map_iter_init init iterator on map's head.
   Params:
       - `m` - Map object for iteration.
       - `it` - Iterator.
   
   Returns 1 if initialization succeeds, otherwise 0. */
int map_iter_init(map_t* m, map_iter_t* it);

/* map_iter_next moves iterator till next used entry in map and return it.
   Params:
       - `it` - Iterator.
       - `d` - Target location for loading.
               Note: This function will return POINTER to object, not a copy.
               Note 2: To retrive a value, use (void**)&something structure.
   
   Returns 1 if this is not the end, otherwise 0. */
int map_iter_next(map_iter_t* it, void** d);

/* map_isempty simply return 0 if map isn't empty. Otherwise, this function will return 1.
   Params:
       - `m` - Map object.
   
   Return 0 if map isn't empty. Otherwise, this function will return 1. */
int map_isempty(map_t* m);

/* map_equals compare two maps with O(n) complexity. It can be reach thru hash usage.
   Note: This function accepts only maps with MAP_CMP flags.
   Params:
       - `f` - First map.
       - `s` - Second map.
   
   Returns 1 if maps are equal, otherwise 0. */
int map_equals(map_t* f, map_t* s);

/* map_compress re-builds entier map into the linear array. The main idea behind this function is usage
   key field of each entry as index in linear array. This solution increases map travercing, if keys are:
       - Non-negative.
       - Uniq.
       - Not sparced:
           key[i] - key[j] <= 2 | abc(i - j) == 1
   Note: This function will set compr flag to 1. This will change behaviour of next functions:
       - map_put
       - map_get
       - map_remove
   
   Params:
       - `m` - Map object.
   
   Returns 1 if compression succeeds, otherwise 0. */
int map_compress(map_t* m);

/* Counter-operation to map_compress. Simply recalculates possitions of each entry in reallocated map.
   Params:
       - `m` - Map object.
   
   Returns 1 if decompression succeeds, otherwise 0. */
int map_decompress(map_t* m);

/* map_free dealocates occupied memory for map.
   Note: This function won't to deallocate values in entries.
   Params:
       - `m` - Map objects.
   
   Returns 1 if freeing succeeds, otherwise 0. */
int map_free(map_t* m);

/* map_free_force dealocates occupied memory for map.
   Params:
       - `m` - Map objects.
   
   Returns 1 if freeing succeeds, otherwise 0. */
int map_free_force(map_t* m);

/* map_free_force dealocates occupied memory for map.
   Params:
       - `m` - Map objects.
       - `op` - Element deallocation function.
   
   Returns 1 if freeing succeeds, otherwise 0. */
int map_free_force_op(map_t* m, int (*op)(void*));

/* Intersect map by keys and comparison operation
   Params:
    - `dst` - Initialized output intersection set.
    - `a` - A set.
    - `b` - B set.
    - `op` - Optional comparison operation.
    - `copy` - Optional copy operation (will copy elements instead of pointer).
    
    Returns 1 if succeeds. */
int map_intersect_op(map_t* dst, map_t* a, map_t* b, int (*op)(void*, void*), void* (*copy)(void*));

#define CONCAT2(a,b) a##b
#define CONCAT(a,b)  CONCAT2(a,b)

#define map_foreach(v, lst)                                                              \
    map_iter_t CONCAT(__it_, __LINE__);                                                  \
    map_iter_init((lst), &CONCAT(__it_, __LINE__));                                      \
    void* CONCAT(__val_, __LINE__);                                                      \
    int CONCAT(__ok_, __LINE__);                                                         \
    while ((CONCAT(__ok_, __LINE__) = map_iter_next(&CONCAT(__it_, __LINE__),            \
                                                    (void**)&CONCAT(__val_, __LINE__)))) \
        for (v = CONCAT(__val_, __LINE__); CONCAT(__ok_, __LINE__);                      \
             CONCAT(__ok_, __LINE__) = 0)

#endif