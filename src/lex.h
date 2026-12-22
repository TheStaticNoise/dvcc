// DVCC lexer uses xxhash (specifically 64 bits) for its hashing!
// that's a lexer lib, so

#ifndef DVCC_LEXERGENERIC_H
#define DVCC_LEXERGENERIC_H

#ifdef __cplusplus
extern "C" {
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
#define LEX_VECINITSZ 16
#endif
#if (LEX_VECINITSZ <= 0)
#error "lexvecsize <= 0"
#endif

#define LEX_BAD_ENTRY ((uint64_t) -1)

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
  typedef struct lex_managed_linearID {
    char** data;
    size_t array_size;
    size_t size;
    int8_t errcode;
  } lex_managed_linearID;
  static inline lex_managed_linearID lex_new_mlinearID(void) {
    lex_managed_linearID mng;
    mng.array_size = LEX_VECINITSZ;
    mng.data = (char**) calloc(mng.array_size, sizeof(char*));
    mng.size = 0;
    mng.errcode = 0;
    if (!mng.data) mng.errcode = -1;
    return mng;
  }
  // takes ownership of name (must be heap allocated)
  static inline int lex_mlinear_pushback(lex_managed_linearID* id, char* name) {
    if (!id || !name || !id->data) return -1;
    if (id->size >= id->array_size) {
      size_t newsz = (id->array_size * 2) + 10;
      void* temp = realloc(id->data, sizeof(char*) * newsz);
      if (!temp) return -2;
      id->data = (char**) temp;
      id->array_size = newsz;
    }
    id->data[id->size++] = name;
    return 0;
  }
  static inline uint64_t lex_mlinear_search(const lex_managed_linearID* id, const char* search, size_t n) {
    if (!id || !search || !id->data) return LEX_BAD_ENTRY;
    for (size_t i = 0; i < id->size; i++) {
      if (strlen(id->data[i]) != n) continue;
      if (!memcmp(id->data[i], search, n)) return i;
    }
    return LEX_BAD_ENTRY;
  }
  static inline void lex_delete_mlinear(lex_managed_linearID* id) {
    if (!id) return;
    if (id->data)
      for (size_t i = 0; i < id->size; i++) free(id->data[i]);
    free(id->data);
    id->data = 0;
    id->size = 0;
    id->array_size = 0;
    id->errcode = -1;
  }
  static inline lex_vectorManaged lex_new_vecmanaged(size_t element_size) {
    lex_vectorManaged mng;
    mng.elsize = element_size;
    mng.array_size = LEX_VECINITSZ;
    mng.data = calloc(mng.array_size, mng.elsize);
    mng.size = 0;
    mng.errcode = 0;
    if (!mng.data) mng.errcode = -1;
    return mng;
  }
  static inline int lex_vecpushback(lex_vectorManaged* vec, void* data) {
    if (!data || !vec || !vec->data) return -1;
    if (vec->size >= vec->array_size) {
      size_t newsz = (vec->array_size * 2) + 10; 
      void* temp = realloc(vec->data, vec->elsize * newsz);
      if (!temp) return -2;
      vec->data = temp;
      vec->array_size = newsz;
    }
    // push back
    memcpy((unsigned char*) vec->data + (vec->size++ * vec->elsize), data, vec->elsize);
    return 0;
  }
  typedef enum lex_token_type {lex_none, lex_vocabtoken, lex_identifier, lex_data_index, lex_dq, lex_quote} lex_token_type;

  typedef struct lex_token {
    lex_token_type tok;
    uint64_t val;
    size_t start;
    size_t end;
  } lex_token;
  static inline void lex_free_managed(lex_managed* mng) {
    if (!mng) return;
    if (mng->buckets) {
      for (size_t i = 0; i < mng->ctn; i++) {
        if (!mng->buckets[i]) continue;
        for (size_t r = 0; r < mng->buckets[i]->size; r++)
          free(mng->buckets[i]->list[r].original.ptr);
        free(mng->buckets[i]->list);
        free(mng->buckets[i]);
      }
      free(mng->buckets);
    }
    mng->buckets = NULL;
    mng->ctn = 0;
    mng->errcode = -1;
  }
  static inline lex_managed lex_createmanaged(void) {
    lex_managed mng = {NULL, LEX_BUCKETCTN, 0};
    mng.buckets = (lex_bucket**) calloc(LEX_BUCKETCTN, sizeof(lex_bucket*));
    if (!mng.buckets) {
      mng.ctn = 0;
      mng.errcode = 1;
      return mng;
    }
    for (size_t i = 0; i < LEX_BUCKETCTN; i++) {
      lex_bucket* buck = (lex_bucket*) calloc(1, sizeof(lex_bucket));
      if (buck) {
        buck->cap = LEX_BUCKETSIZE;
        buck->list = (lex_entry*) calloc(buck->cap, sizeof(*buck->list));
      }
      if (!buck || !buck->list) {
        free(buck);
        lex_free_managed(&mng);
        mng.errcode = 1;
        return mng;
      }
      mng.buckets[i] = buck;
    }
    return mng;
  }
  static inline int lex_register_entry(lex_managed* instance, const char* entry, int64_t val) {
    if (!instance || !entry || !instance->buckets) return -1;
    size_t i = 0;
    for (; i < instance->ctn; i++) {
      if (instance->buckets[i]->size != instance->buckets[i]->cap) break; // free
    }
    if (i == instance->ctn) return -2; // later will add resizing
    lex_bucket* bucket = instance->buckets[i];
    size_t len = strlen(entry);
    char* temp = (char*) malloc(++len);
    if (!temp) return -3;
    memcpy(temp, entry, len);
    bucket->list[bucket->size].original.ptr = temp;
    bucket->list[bucket->size].original.size = len;
    bucket->list[bucket->size].val = val;
    bucket->size++;
    return 0;
  }
  static inline lex_compiled lex_compile_vocab(lex_managed* instance) {
    lex_compiled compiled = {0};
    if (!instance || !instance->buckets) {
      compiled.errcode = 1;
      return compiled;
    }
    size_t total_entries = 0, total_arena = 0;
    for (size_t i = 0; i < instance->ctn; i++) {
      total_entries += instance->buckets[i]->size;
      for (size_t r = 0; r < instance->buckets[i]->size; r++) {
        total_arena += instance->buckets[i]->list[r].original.size;
      }
    }
    compiled.list_size = total_entries;
    compiled.pool_size = total_arena;
    compiled.list = (lex_entry*) calloc(total_entries ? total_entries : 1, sizeof(lex_entry));
    compiled.pool = (char*) calloc(1, total_arena ? total_arena : 1);
    if (!compiled.list || !compiled.pool) {
      free(compiled.list);
      free(compiled.pool);
      compiled.list = NULL;
      compiled.pool = NULL;
      compiled.errcode = 1;
      return compiled;
    }
    // now we just copy data
    size_t indx_en = 0, off_pool = 0;
    for (size_t i = 0; i < instance->ctn; i++) {
      for (size_t r = 0; r < instance->buckets[i]->size; r++) {
        lex_entry* en = &instance->buckets[i]->list[r];
        lex_entry* des = &compiled.list[indx_en++];
        memcpy(compiled.pool + off_pool, en->original.ptr, en->original.size);
        des->original.ptr = compiled.pool + off_pool;
        des->original.size = en->original.size;
        des->hash = XXH3_64bits(des->original.ptr, des->original.size - 1);
        des->val = en->val;
        off_pool += en->original.size;
      }
    }
    return compiled;
  }
  static inline void lex_free_compiled(lex_compiled* comp) {
    if (!comp) return;
    free(comp->pool); // free's of NULL are safe
    comp->pool = NULL;
    free(comp->list);
    comp->list = NULL;

    // invalidate
    comp->errcode = -1; // dead
    comp->pool_size = 0;
    comp->list_size = 0;
  }
  static inline void lex_free_hashmap(lex_hashmap* hm) {
    if (!hm) return;
    free(hm->pool);
    hm->pool = NULL;
    hm->pool_size = 0;
    free(hm->bucket);
    hm->bucket = NULL;
    hm->bucket_size = 0;
    hm->errcode = -1;
  }
  static inline lex_hashmap lex_create_hashmap(const lex_compiled* data, size_t bucket_size) {
    lex_hashmap hm = {0};

    if (!data || data->errcode || !bucket_size || bucket_size < data->list_size) {
      hm.errcode = 1;
      return hm;
    }

    hm.pool = (char*) calloc(1, data->pool_size ? data->pool_size : 1);
    hm.bucket = (lex_bucket_entry*) calloc(bucket_size, sizeof(lex_bucket_entry));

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
      size_t index = data->list[i].hash % bucket_size;
      size_t probe = 0;

      while (probe < bucket_size && hm.bucket[index].alive) {
        index = (index + 1) % bucket_size;
        probe++;
      }

      if (probe == bucket_size) {
        lex_free_hashmap(&hm);
        hm.errcode = 3;
        return hm;
      }

      lex_bucket_entry* en = &hm.bucket[index];

      memcpy(&en->entry, &data->list[i], sizeof(lex_entry));

      en->entry.original.ptr =
        hm.pool + ((char*)data->list[i].original.ptr - data->pool);

      en->alive = 1;
    }

    return hm;
  }
  static inline uint64_t lookup(lex_hashmap* hm, const char* rd, size_t n) {
    if (!hm || !rd || !n || !hm->bucket ||
        hm->errcode || !hm->bucket_size)
      return LEX_BAD_ENTRY;

    uint64_t hash = XXH3_64bits(rd, n);
    size_t index = hash % hm->bucket_size;

    for (size_t probe = 0; probe < hm->bucket_size; probe++) {
      lex_bucket_entry* en = &hm->bucket[index];

      if (!en->alive)
        return LEX_BAD_ENTRY;

      if (en->entry.hash == hash &&
          en->entry.original.size == n + 1 &&
          !memcmp(en->entry.original.ptr, rd, n))
        return en->entry.val;

      index = (index + 1) % hm->bucket_size;
    }

    return LEX_BAD_ENTRY;
  }
  static inline int lex_emit_specials(
      lex_vectorManaged* tokens,
      lex_hashmap* hm,
      const char* source,
      size_t start,
      size_t end
      ) {
    size_t pos = start;

    while (pos <= end) {
      uint64_t val = LEX_BAD_ENTRY;
      size_t match_len = 0;

      // Longest match first
      for (size_t len = end - pos + 1; len > 0; len--) {
        val = lookup(hm, source + pos, len);

        if (val != LEX_BAD_ENTRY) {
          match_len = len;
          break;
        }
      }

      if (val == LEX_BAD_ENTRY)
        return 3;

      lex_token tok = {lex_vocabtoken, val, pos, pos + match_len - 1};

      if (lex_vecpushback(tokens, &tok))
        return 4;

      pos += match_len;
    }

    return 0;
  }
  typedef enum lex_chartype {
    lex_c_special, lex_c_identifier, lex_c_numeric, lex_c_dquote,
    lex_c_quote, lex_c_dot, lex_c_ignore
  } lex_chartype;
  static inline lex_chartype lex_classify(unsigned char c) {
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        c == '#' || c == '@' || c == '$' || c == '_' || c >= 0x80)
      return lex_c_identifier;
    if (c >= '0' && c <= '9') return lex_c_numeric;
    switch (c) {
      case '"': return lex_c_dquote;
      case '\'': return lex_c_quote;
      case '.': return lex_c_dot;
      case ' ': case '\t': case '\r': case '\n': case '\v': case '\f': case '\0':
        return lex_c_ignore;
      default: return lex_c_special;
    }
  }
  // a dot starts a number only if a digit follows it
  static inline int lex_dot_is_numeric(const char* s, size_t i, size_t n) {
    return i + 1 < n && s[i + 1] >= '0' && s[i + 1] <= '9';
  }
  // err: 0 ok, 1 bad args, 2 identifier table, 3 unknown special, 4 alloc, 5 unterminated quote
  static inline lex_vectorManaged lex(const char* source, lex_hashmap* hm, size_t n, lex_managed_linearID* identities, size_t* err) {
    lex_vectorManaged tokens = {0};
    if (!err) return tokens;
    *err = 0;
    if (!source || !hm || !identities) {*err = 1; return tokens;}
    if (n == 0) n = strlen(source);

    tokens = lex_new_vecmanaged(sizeof(lex_token));
    if (tokens.errcode) {*err = 4; return tokens;}

    uint64_t data_id = 0;
    size_t i = 0;
    while (i < n) {
      size_t start = i;
      lex_chartype type = lex_classify((unsigned char) source[i]);
      if (type == lex_c_dot)
        type = lex_dot_is_numeric(source, i, n) ? lex_c_numeric : lex_c_special;

      if (type == lex_c_ignore) {
        i++;
        continue;
      }

      if (type == lex_c_dquote || type == lex_c_quote) {
        char q = source[i++];
        while (i < n && source[i] != q) i += (source[i] == '\\') ? 2 : 1;
        if (i >= n) {*err = 5; return tokens;}
        // contents only, end == start - 1 for an empty literal
        lex_token tok = {q == '"' ? lex_dq : lex_quote, data_id++, start + 1, i - 1};
        if (lex_vecpushback(&tokens, &tok)) {*err = 4; return tokens;}
        i++; // closing quote
        continue;
      }

      if (type == lex_c_special) {
        for (i++; i < n; i++) {
          lex_chartype next = lex_classify((unsigned char) source[i]);
          if (next == lex_c_special) continue;
          if (next == lex_c_dot && !lex_dot_is_numeric(source, i, n)) continue;
          break;
        }
        int errcode = lex_emit_specials(&tokens, hm, source, start, i - 1);
        if (errcode) {*err = errcode; return tokens;}
        continue;
      }

      // identifier or number
      for (i++; i < n; i++) {
        lex_chartype next = lex_classify((unsigned char) source[i]);
        if (next == lex_c_identifier || next == lex_c_numeric) continue;
        if (type == lex_c_numeric && next == lex_c_dot) continue;
        break;
      }
      size_t len = i - start;

      if (type == lex_c_numeric) {
        lex_token tok = {lex_data_index, data_id++, start, i - 1};
        if (lex_vecpushback(&tokens, &tok)) {*err = 4; return tokens;}
        continue;
      }

      lex_token tok = {lex_vocabtoken, lookup(hm, source + start, len), start, i - 1};
      if (tok.val == LEX_BAD_ENTRY) {
        tok.tok = lex_identifier;
        tok.val = lex_mlinear_search(identities, source + start, len);
        if (tok.val == LEX_BAD_ENTRY) {
          char* name = (char*) malloc(len + 1);
          if (!name) {*err = 4; return tokens;}
          memcpy(name, source + start, len);
          name[len] = 0;
          if (lex_mlinear_pushback(identities, name)) {
            free(name);
            *err = 2;
            return tokens;
          }
          tok.val = identities->size - 1;
        }
      }
      if (lex_vecpushback(&tokens, &tok)) {*err = 4; return tokens;}
    }
    return tokens;
  }

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !DVCC_LEXERGENERIC_H
