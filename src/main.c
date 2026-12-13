#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h> 
#include <errno.h>

int main(int argc, char** argv, char** envp) {
  char* all = malloc(1024); // 1 kb 4 fun
  printf("Hello, dvcc!\n");
  for (int i = 1; i < argc; i++) {
    printf("%s\n", argv[i]);
  }
  free(all);
  return 0;
}
