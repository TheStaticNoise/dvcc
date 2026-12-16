#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h> 
#include <errno.h>
#include "lex.h"

typedef struct dvcc_vocab_entry {const char* tok; int32_t val;} dvcc_vocab_entry;


int main(int argc, char** argv, char** envp) {
  char* all = malloc(1024); // 1 kb 4 fun
  printf("Hello, dvcc!\n");
  for (size_t i = 1; i < argc; i++) {
    printf("%s\n", argv[i]);
  }

  lex_managed lexdata = lex_createmanaged();
  const dvcc_vocab_entry vocab[] = {{"test", 0},};
  for (size_t i = 0; i < sizeof(vocab) / sizeof(*vocab); i++) {
    if (lex_register_entry(&lexdata, vocab[i].tok, vocab[i].val)) {
      fprintf(stderr, "Error: bad token registration! id: %lu\n", i);
      return -1;
    };
  }
  lex_compiled lexcomp = lex_compile_vocab(&lexdata);
  lex_hashmap lexhashmap = lex_create_hashmap(&lexcomp, 512);
  lex_free_hashmap(&lexhashmap);
  lex_free_compiled(&lexcomp);
  lex_free_managed(&lexdata);

  free(all);
  return 0;
}
