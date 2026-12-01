#include "firmware_info.h"
#include "esp_app_desc.h"
#include "esp_idf_version.h"
#include "sdkconfig.h"

#define VERSION_TEXT_IMPL(value) #value
#define VERSION_TEXT(value) VERSION_TEXT_IMPL(value)

// Override ESP-IDF's weak descriptor instead of inheriting the Arduino SDK's
// project name, version and compile date. Keep chip/eFuse constraints intact.
const esp_app_desc_t esp_app_desc __attribute__((section(".rodata_desc"), used)) = {
    .magic_word = ESP_APP_DESC_MAGIC_WORD,
#ifdef CONFIG_BOOTLOADER_APP_SECURE_VERSION
    .secure_version = CONFIG_BOOTLOADER_APP_SECURE_VERSION,
#endif
    .version = VARIO_FIRMWARE_VERSION,
    .project_name = "varyo",
    .time = __TIME__,
    .date = __DATE__,
    .idf_ver = "v" VERSION_TEXT(ESP_IDF_VERSION_MAJOR) "."
        VERSION_TEXT(ESP_IDF_VERSION_MINOR) "." VERSION_TEXT(ESP_IDF_VERSION_PATCH),
    .min_efuse_blk_rev_full = CONFIG_ESP_EFUSE_BLOCK_REV_MIN_FULL,
    .max_efuse_blk_rev_full = CONFIG_ESP_EFUSE_BLOCK_REV_MAX_FULL,
    .mmu_page_size = 31 - __builtin_clz(CONFIG_MMU_PAGE_SIZE),
};

_Static_assert(sizeof(VARIO_FIRMWARE_VERSION) <= sizeof(esp_app_desc.version),
               "Firmware version exceeds image metadata field");
