#pragma once
#include <core.h>
#include <stdio.h>

#define fops_buffer_size 1024 * 1024
extern char fops_buffer[fops_buffer_size];

void platformReadFile(const char *file_path);
#include "strops.h"

#define ropsCheckError_() ropsCheckError(__FILE__, __LINE__)
GLenum ropsCheckError(const char *file, int line);

