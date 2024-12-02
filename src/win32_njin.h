#pragma once
#include <core.h>

#define fops_buffer_size 1024 * 1024
char fops_buffer[fops_buffer_size];

void platformReadFile(const char *file_path);

// #define FPS 60

GLenum ropsCheckError(const char *file, int line);
#define ropsCheckError_() ropsCheckError(__FILE__, __LINE__)
