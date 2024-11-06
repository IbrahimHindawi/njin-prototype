#pragma once

#include <core.h>
#include <SDL.h>
#include <glad/glad.h>

#define fops_buffer_size 1024 * 1024
char fops_buffer[fops_buffer_size];

void platformReadFile(const char *file_path);
