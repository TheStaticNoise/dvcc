#ifndef DVCC_LEXERGENERIC_H
#define DVCC_LEXERGENERIC_H
#include <unistd.h>
#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdlib.h>
#include <xxhash.h>
#include <string.h>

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
  typedef struct lex_compiled {
    lex_entry* list;
    int64_t size;
  } lex_compiled;
  lex_managed lex_createmanaged() {
    lex_managed mng = {.buckets = NULL, .ctn = LEX_BUCKETCTN, .errcode = 0};
    void* tmp = calloc(1, sizeof(void*) * LEX_BUCKETCTN);
    if (tmp == NULL) {
      mng.errcode = 1;
      return mng;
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
        mng.errcode = 1;
        return mng;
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
        mng.errcode = 1;
        return mng;
      }
    }
    return mng;
  }
  int lex_register_entry(lex_managed* instance, const char* entry, int64_t val) {
    if (!instance || !entry) return -1;
    int i = 0;
    for (; i < instance->ctn; i++) {
      if (instance->buckets[i]->size != instance->buckets[i]->cap) break; // free
    }
    if (i == instance->ctn) return -2; // later will add resizing
    lex_bucket* bucket = instance->buckets[i];
    size_t len = strlen(entry);
    char* temp = malloc(++len);
    if (!temp) return -3;
    memcpy(temp, entry, len);
    bucket->list[bucket->size].original.ptr = temp;
    bucket->list[bucket->size].original.size = len;
    bucket->list[bucket->size].val = val;
    bucket->size++;
    return 0;
  }
  lex_compiled lex_compile_vocab(lex_managed* instance) {
    size_t total = 0;
    for (int i = 0; i < instance->ctn; i++) {
      total += instance->buckets[i]->size;
    }

  }

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !DVCC_LEXERGENERIC_H
