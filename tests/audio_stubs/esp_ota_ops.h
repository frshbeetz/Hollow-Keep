#pragma once
struct esp_partition_t {size_t size;};
inline const esp_partition_t* esp_ota_get_running_partition(){static esp_partition_t p{0x760000};return &p;}
