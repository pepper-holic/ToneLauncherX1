#ifndef _UTF8_TEXT_H
#define _UTF8_TEXT_H

#include <stddef.h>

// Replaces everything that isn't valid UTF-8 with question marks, such as a letter that was cut in half.
// A browser closes the connection when it receives such text
void utf8_text_repair(char* text);

// Makes the text fit into "size" bytes with the 0 at the end, without cutting a letter in half
void utf8_text_cut(char* text, size_t size);

#endif
