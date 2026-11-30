#pragma once
#include "esp_err.h"
#include <stddef.h>
typedef struct { const unsigned char *data; size_t size; } esp_partition_t;
esp_err_t esp_partition_read(const esp_partition_t *, size_t, void *, size_t);
