// DVCC lexer uses xxhash (specifically 64 bits) for its hashing!
// that's a lexer lib, so

#ifndef DVCC_LEXERGENERIC_H
#define DVCC_LEXERGENERIC_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef LEX_VECINITSZ
  #define LEX_VECINITSZ 16
#endif
#if (LEX_VECINITSZ <= 0)
  #error "lexvecsize <= 0"
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <xxhash.h>

#ifndef LEX_BUCKETCTN 
#define LEX_BUCKETCTN 8
#endif

#ifndef LEX_BUCKETSIZE
#define LEX_BUCKETSIZE 64
#endif

#ifndef LEX_VECINITSZ
#define LEX_VECINITSZ 32
#endif

#define LEX_BAD_ENTRY (uint64_t) -1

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
    size_t size;
    size_t cap;
  } lex_bucket;
  typedef struct lex_managed {
    lex_bucket** buckets;
    size_t ctn;
    int8_t errcode;
  } lex_managed;
  typedef struct lex_compiled {
    lex_entry* list;
    char* pool;
    size_t list_size;
    size_t pool_size;
    int8_t errcode;
  } lex_compiled;
  typedef struct lex_bucket_entry {
    lex_entry entry;
    int8_t alive;
  } lex_bucket_entry;
  typedef struct lex_hashmap {
    lex_bucket_entry* bucket;
    char* pool;
    size_t pool_size;
    size_t bucket_size;
    int8_t errcode;
  } lex_hashmap;
  typedef struct lex_vectorManaged {
    void* data;
    size_t elsize;
    size_t array_size;
    size_t size;
    int8_t errcode;
  } lex_vectorManaged;
  inline lex_vectorManaged lex_new_vecmanaged(size_t element_size) {
    lex_vectorManaged mng;
    mng.elsize = element_size;
    mng.array_size = LEX_VECINITSZ;
    mng.data = calloc(mng.array_size, mng.elsize);
    mng.size = 0;
    mng.errcode = 0;
    if (!mng.data) mng.errcode = -1;
    return mng;
  }
  inline int lex_vecpushback(lex_vectorManaged* vec, void* data) {
    // recommended for new elements, reallocs if doesn't fit
    if (!data || !vec) return -1;
    if (vec->size >= vec->array_size) {
      // needs realloc
      size_t newsz = (vec->array_size * 2) + 10; // fixed coefficient
      void* temp = realloc(vec->data, vec->elsize * newsz);
      if (!temp) {
        return -2;
      }
      vec->data = temp;
      vec->array_size = newsz;
    }
    // push back
    memcpy((unsigned char*) vec->data + (vec->size++ * vec->elsize), data, vec->elsize);
    return 0;
  }
  typedef enum lex_token_type {lex_none, lex_vocabtoken, lex_identifier, lex_data_index} lex_token_type;
  
  typedef struct lex_token {
    lex_token_type tok;
    uint64_t val;
    size_t start;
    size_t end;
  } lex_token;
  lex_managed lex_createmanaged() {
    lex_managed mng = {.buckets = NULL, .ctn = LEX_BUCKETCTN, .errcode = 0};
    void* tmp = calloc(1, sizeof(void*) * LEX_BUCKETCTN);
    if (tmp == NULL) {
      mng.errcode = 1;
      return mng;
    }
    mng.buckets = tmp; // stupid clangd complaining
    for (size_t i = 0; i < LEX_BUCKETCTN; i++) {
      mng.buckets[i] = calloc(1, sizeof(lex_bucket));
      lex_bucket* buck = mng.buckets[i];
      if (!buck) {
        for (size_t r = 0; r < i; r++) {
          free(mng.buckets[r]->list);
          free(mng.buckets[r]);
        }
        free(mng.buckets);    
        mng.errcode = 1;
        mng.buckets = NULL;
        return mng;
      }
      buck->cap = LEX_BUCKETSIZE;
      buck->size = 0;
      buck->list = calloc(buck->cap, sizeof(*buck->list));
      if (!buck->list) {
        for (size_t r = 0; r < i; r++) {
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
    size_t i = 0;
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
    lex_compiled compiled = {0};
    size_t total_entries = 0, total_arena = 0;
    for (size_t i = 0; i < instance->ctn; i++) {
      total_entries += instance->buckets[i]->size;
      for (size_t r = 0; r < instance->buckets[i]->size; r++) {
        total_arena += instance->buckets[i]->list[r].original.size;
      }
    }
    compiled.list_size = total_entries;
    compiled.pool_size = total_arena * sizeof(char);
    compiled.list = calloc(1, compiled.list_size  * sizeof(lex_entry));
    compiled.pool = calloc(1, compiled.pool_size);
    if (!compiled.list || !compiled.pool) {
      free(compiled.list);
      free(compiled.pool);
      compiled.errcode = 1;
      return compiled;
    } 
    // now we just copy data
    int64_t indx_en = 0, off_pool = 0;
    for (size_t i = 0; i < instance->ctn; i++) {
      for (size_t r = 0; r < instance->buckets[i]->size; r++) {
        lex_entry* en = &instance->buckets[i]->list[r];
        lex_entry* des = &compiled.list[indx_en++];
        memcpy(compiled.pool + off_pool, en->original.ptr, en->original.size); // its null terminated by itself cuz the original size includes it
        des->original.ptr = compiled.pool + off_pool;
        des->original.size = en->original.size;
        des->hash = XXH3_64bits(des->original.ptr, des->original.size);
        des->val = en->val;
        off_pool += en->original.size;
      }
    }
    compiled.errcode = 0;
    return compiled;
  }
  void lex_free_compiled(lex_compiled* comp) {
    free(comp->pool); // free's of NULL are safe
    comp->pool = NULL;
    free(comp->list);
    comp->list = NULL;

    // invalidate
    comp->errcode = -1; // dead
    comp->pool_size = 0;
    comp->list_size = 0;
  }

  lex_hashmap lex_create_hashmap(const lex_compiled* data, size_t bucket_size) {
    lex_hashmap hm = {0};
    if (!data) {hm.errcode = 1; return hm;}
    if (bucket_size < data->list_size) {hm.errcode = 1; return hm;}
    hm.pool = calloc(1, data->pool_size);
    hm.bucket = calloc(1, bucket_size * sizeof(lex_bucket_entry));
    if (!hm.pool || !hm.bucket) {
      free(hm.pool);
      free(hm.bucket);
      hm.pool = NULL;
      hm.bucket = NULL;
      hm.errcode = 2;
      return hm;
    }
    hm.pool_size = data->pool_size;
    hm.bucket_size = bucket_size;
    memcpy(hm.pool, data->pool, hm.pool_size);
    for (size_t i = 0; i < data->list_size; i++) {
      size_t indx = data->list[i].hash % bucket_size;
      lex_bucket_entry* en = &hm.bucket[indx];
      if (en->alive) {
        hm.errcode = 3; // hashcol
        free(hm.pool);
        free(hm.bucket);
        hm.pool = NULL;
        hm.bucket = NULL;
        return hm;
      }
      memcpy(&en->entry, &data->list[i], sizeof(lex_entry));
      en->entry.original.ptr = hm.pool + ((char*) data->list[i].original.ptr - data->pool);
      en->alive = 1;
    }
    return hm;
  }
  void lex_free_managed(lex_managed* mng) {
    if (!mng) return;
    if (!mng->buckets) goto cleanup;
    for (size_t i = 0; i < mng->ctn; i++) {
      if (!mng->buckets[i]) continue;
      free(mng->buckets[i]->list);
      free(mng->buckets[i]);
    }
    free(mng->buckets);
cleanup:
    mng->buckets = NULL;
    mng->ctn = 0;
    mng->errcode = -1;
  }
  void lex_free_hashmap(lex_hashmap* hm) {
    if (!hm) return;
    free(hm->pool);
    hm->pool = NULL;
    hm->pool_size = 0;
    free(hm->bucket);
    hm->bucket= NULL;
    hm->bucket_size = 0;
    hm->errcode = -1;
  }
  uint64_t lookup(lex_hashmap* hm, const char* rd, size_t n) {
    if (!hm || !rd || !n || !hm->bucket || hm->errcode || !hm->bucket_size) return LEX_BAD_ENTRY;
    size_t index = XXH3_64bits(rd, n) % hm->bucket_size;
    if (!hm->bucket[index].entry.original.ptr || 
        n != hm->bucket[index].entry.original.size || !hm->bucket[index].alive) return LEX_BAD_ENTRY;
    if (!memcmp(hm->bucket[index].entry.original.ptr, rd, n)) return hm->bucket[index].entry.val;
    return LEX_BAD_ENTRY;
  } 
  lex_vectorManaged lex(const char* source, lex_hashmap* hm, size_t n, size_t* err) {
    if (n == 0) {
      n = strlen(source);
    }
    char types[256];
    typedef enum chartype {none, special, identifier, numeric, space, dquote, quote, dot, ignore, newline} chartype;
    uint16_t mutation_headers[10] = {
      0, // none
      1 << special, // special
      1 << identifier | 1 << numeric, // identifier
      1 << numeric | 1 << identifier | 1 << dot, // numeric
      0, // space
      0, // dquote
      0, // quote
      1 << numeric, // dot
      0, // ignore
      0 // newline
    };
    for (int i = 0; i < 256; i++) {
      switch (i) {
        case 'a' ... 'z':
        case 'A' ... 'Z':
        case '#':
        case '@':
        case '$':
        case '_':
        case 0x80 ... 0xFF:
          types[i] = identifier;
          break;
        case '0' ... '9':
          types[i] = numeric;
          break;
        case '\'':
          types[i] = quote;
          break;
        case '"':
          types[i] = dquote;
          break;
        case '.':
          types[i] = dot;
          break;
        case '\t':
        case '\r':
          types[i] = ignore;
          break;
        case '\n':
          types[i] = newline;
          break;
        case ' ':
          types[i] = space;
          break;
        default:
          types[i] = special;
          break;
      }
    }    
    lex_vectorManaged tokens = lex_new_vecmanaged(sizeof(lex_token));
    typedef enum tok {tok_none, tok_special, tok_identifier, tok_numeric} tok;
    tok token = tok_none;
    chartype a = none, b = none;
    char qtype = 0;
    size_t collector = 0;
    for (size_t i = 0; i < n; i++) {
      // loopstart
      b = types[source[i]];
      if (a == none && b != none) {
        switch (b) {
          case identifier: 
            token = tok_identifier;
            collector = i;
            a = b;
            break;
          case numeric:
            token = tok_numeric;
            collector = i;
            a = b;
            break;
          case space:
            continue;
          case quote:
          case dquote:
            qtype = source[i];
            collector = i;
            a = b;
            continue;
          case ignore:
            continue;
          case newline:
            continue;
          case dot:
            token = tok_numeric;
            collector = i;
            a = b;
            break;
          case special:
            token = tok_identifier;
            collector = i;
            a = b;
            break;
          case none:
            continue;
        }
      }
      if (!(mutation_headers[a] & (1 << b))) {
        // can't transform
        // drop path
        uint64_t tokenv = lookup(hm, source+collector, i - collector);
        if (tokenv == LEX_BAD_ENTRY) {
          // bad entry, either ignore or crash out;
          // currently: [crash]
          *err = 1;
          return tokens;
        }
      }
    }
  }



#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !DVCC_LEXERGENERIC_H
