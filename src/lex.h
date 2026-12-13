#ifndef DVCC_LEXERGENERIC_H
#define DVCC_LEXERGENERIC_H
#include <unistd.h>
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdlib.h>
#include <xxhash.h>

#define LEX_BUCKETCTN 8
#define LEX_BUCKETSIZE 64
// fucking nvim's auto ident gg=G
  typedef struct lex_managedptr {
    void* ptr;
    size_t size;
  } lex_mptr;
  typedef struct lex_entry {
    lex_mptr original;
    uint64_t hash;
    uint64_t val;
  } lex_entry;
  typedef struct lex_bucket {
    lex_entry* list;
    int64_t size;
    int64_t cap;
  } lex_bucket;
  typedef struct lex_managed {
    lex_bucket** buckets;
    int64_t ctn;
    int64_t errcode;
  } lex_managed;

  lex_managed lex_createmanaged() {
    lex_managed mng = {NULL, LEX_BUCKETCTN, 0};
    void* tmp = calloc(1, sizeof(void*) * LEX_BUCKETCTN);
    if (tmp == NULL) {
      return {NULL, 0, 1};
    }
    mng.buckets = tmp; // stupid clangd complaining
    for (int i = 0; i < LEX_BUCKETCTN; i++) {
      mng.buckets[i] = calloc(1, sizeof(lex_bucket));
      lex_bucket* buck = mng.buckets[i];
      if (!buck) {
        for (int r = 0; r < i; r++) {
          free(mng.buckets[r]->list);
          free(mng.buckets[r]);
        }
        free(mng.buckets);      
        return {NULL, 0, 1};
      }
      buck->cap = LEX_BUCKETSIZE;
      buck->size = 0;
      buck->list = calloc(buck->cap, sizeof(*buck->list));
      if (!buck->list) {
        for (int r = 0; r < i; r++) {
          free(mng.buckets[r]->list);
          free(mng.buckets[r]);
        }
        free(buck);
        free(mng.buckets);      
        return {NULL, 0, 1};
      }
    }
    return mng;
  }

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !DVCC_LEXERGENERIC_H
