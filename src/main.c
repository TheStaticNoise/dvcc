#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h> 
#include <errno.h>
#include "lex.h"

typedef struct dvcc_vocab_entry {const char* tok; int32_t val;} dvcc_vocab_entry;
// follows C99 or smth
typedef enum ctok {
  ct_einval,
  ct_identifier,
  ct_integer,
  ct_floating,
  ct_character,
  ct_string,
  ct_auto,
  ct_break,
  ct_case,
  ct_char,
  ct_const,
  ct_continue,
  ct_default,
  ct_do,
  ct_double,
  ct_else,
  ct_enum,
  ct_extern,
  ct_float,
  ct_for,
  ct_goto,
  ct_if,
  ct_inline,
  ct_int,
  ct_long,
  ct_register,
  ct_restrict,
  ct_return,
  ct_short,
  ct_signed,
  ct_sizeof,
  ct_static,
  ct_struct,
  ct_switch,
  ct_typedef,
  ct_union,
  ct_unsigned,
  ct_void,
  ct_volatile,
  ct_while,
  ct_bool,
  ct_complex,
  ct_imaginary,
  ct_lparen,
  ct_rparen,
  ct_lbracket,
  ct_rbracket,
  ct_lcurly,
  ct_rcurly,
  ct_semicol,
  ct_comma,
  ct_colon,
  ct_question,
  ct_dot,
  ct_ellipsis,
  ct_plus,
  ct_minus,
  ct_asterisk,
  ct_slash,
  ct_modulo,
  ct_increment,
  ct_decrement,
  ct_equ,
  ct_multiply_equ,
  ct_divide_equ,
  ct_modulo_equ,
  ct_plus_equ,
  ct_minus_equ,
  ct_left_shift_equ,
  ct_right_shift_equ,
  ct_and_equ,
  ct_xor_equ,
  ct_or_equ,
  ct_equals,
  ct_not_equals,
  ct_less,
  ct_greater,
  ct_less_equal,
  ct_greater_equal,
  ct_and,
  ct_or,
  ct_xor,
  ct_not,
  ct_left_shift,
  ct_right_shift,
  ct_logical_and,
  ct_logical_or,
  ct_logical_not,
  ct_arrow,
  ct_hash,
  ct_hashhash
} ctok;

static const dvcc_vocab_entry vocab[] = {
  {"auto", ct_auto},
  {"break", ct_break},
  {"case", ct_case},
  {"char", ct_char},
  {"const", ct_const},
  {"continue", ct_continue},
  {"default", ct_default},
  {"do", ct_do},
  {"double", ct_double},
  {"else", ct_else},
  {"enum", ct_enum},
  {"extern", ct_extern},
  {"float", ct_float},
  {"for", ct_for},
  {"goto", ct_goto},
  {"if", ct_if},
  {"inline", ct_inline},
  {"int", ct_int},
  {"long", ct_long},
  {"register", ct_register},
  {"restrict", ct_restrict},
  {"return", ct_return},
  {"short", ct_short},
  {"signed", ct_signed},
  {"sizeof", ct_sizeof},
  {"static", ct_static},
  {"struct", ct_struct},
  {"switch", ct_switch},
  {"typedef", ct_typedef},
  {"union", ct_union},
  {"unsigned", ct_unsigned},
  {"void", ct_void},
  {"volatile", ct_volatile},
  {"while", ct_while},
  {"_Bool", ct_bool},
  {"_Complex", ct_complex},
  {"_Imaginary", ct_imaginary},
  {"(", ct_lparen},
  {")", ct_rparen},
  {"[", ct_lbracket},
  {"]", ct_rbracket},
  {"{", ct_lcurly},
  {"}", ct_rcurly},
  {";", ct_semicol},
  {",", ct_comma},
  {":", ct_colon},
  {"?", ct_question},
  {".", ct_dot},
  {"...", ct_ellipsis},
  {"+", ct_plus},
  {"-", ct_minus},
  {"*", ct_asterisk},
  {"/", ct_slash},
  {"%", ct_modulo},
  {"++", ct_increment},
  {"--", ct_decrement},
  {"=", ct_equ},
  {"*=", ct_multiply_equ},
  {"/=", ct_divide_equ},
  {"%=", ct_modulo_equ},
  {"+=", ct_plus_equ},
  {"-=", ct_minus_equ},
  {"<<=", ct_left_shift_equ},
  {">>=", ct_right_shift_equ},
  {"&=", ct_and_equ},
  {"^=", ct_xor_equ},
  {"|=", ct_or_equ},
  {"==", ct_equals},
  {"!=", ct_not_equals},
  {"<", ct_less},
  {">", ct_greater},
  {"<=", ct_less_equal},
  {">=", ct_greater_equal},
  {"&", ct_and},
  {"|", ct_or},
  {"^", ct_xor},
  {"~", ct_not},
  {"<<", ct_left_shift},
  {">>", ct_right_shift},
  {"&&", ct_logical_and},
  {"||", ct_logical_or},
  {"!", ct_logical_not},
  {"#", ct_hash},
  {"##", ct_hashhash},
  {"<:", ct_lbracket},
  {":>", ct_rbracket},
  {"<%", ct_lcurly},
  {"%>", ct_rcurly},
  {"%:", ct_hash},
  {"%:%:", ct_hashhash}
};


int main(int argc, char** argv, char** envp) {
  char* all = malloc(1024); // 1 kb 4 fun
  printf("Hello, dvcc!\n");
  for (size_t i = 1; i < argc; i++) {
    printf("%s\n", argv[i]);
  }

  // preprocessor


  // lex
  char src[] = "int ()";
  size_t lex_err = 0;
  lex_managed lexdata = lex_createmanaged();
  for (size_t i = 0; i < sizeof(vocab) / sizeof(*vocab); i++) {
    if (lex_register_entry(&lexdata, vocab[i].tok, vocab[i].val)) {
      fprintf(stderr, "Error: bad token registration! {%s, %zu}\n", vocab[i].tok, i);
      return -1;
    };
  }
  lex_compiled lexcomp = lex_compile_vocab(&lexdata);
  lex_hashmap lexhashmap = lex_create_hashmap(&lexcomp, 2048);

  printf("hashmap err: %d\n", lexhashmap.errcode);
  printf("source length: %zu\n", strlen(src));
  printf("passed length: %zu\n", sizeof(src));
  lex_managed_linearID lex_lin = lex_new_mlinearID();
  lex_vectorManaged tokens = lex(src, &lexhashmap, sizeof(src), &lex_lin, &lex_err);
  printf("lex err: %lu, tok count: %lu\n", lex_err, tokens.size);
  if (lex_err) {return -1;}
  lex_free_hashmap(&lexhashmap);
  lex_free_compiled(&lexcomp);
  lex_free_managed(&lexdata);

  free(all);
  return 0;
}
