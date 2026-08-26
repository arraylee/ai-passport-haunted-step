#include "platform_internal.h"

#include "haunted/board_config.h"

#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

#include <string.h>

static const char *TAG = "haunted_save";
static bool s_ready;
static uint8_t s_scratch[HAUNTED_SAVE_RECORD_SIZE];
static uint8_t s_encoded[HAUNTED_SAVE_RECORD_SIZE];

typedef struct {
    bool valid;
    uint32_t generation;
} nvs_slot_t;

static bool open_namespace(nvs_open_mode_t mode, nvs_handle_t *handle)
{
    return s_ready && nvs_open(HAUNTED_NVS_NAMESPACE, mode, handle) == ESP_OK;
}

static bool read_blob(nvs_handle_t handle, const char *key, uint8_t *bytes)
{
    size_t length = HAUNTED_SAVE_RECORD_SIZE;
    return nvs_get_blob(handle, key, bytes, &length) == ESP_OK
        && length == HAUNTED_SAVE_RECORD_SIZE;
}

static nvs_slot_t inspect_key(nvs_handle_t handle, const char *key)
{
    nvs_slot_t slot = {0};
    haunted_persistent_t ignored;
    slot.valid = read_blob(handle, key, s_scratch)
        && haunted_save_decode(s_scratch, &ignored, &slot.generation);
    return slot;
}

bool haunted_save_nvs_init(void)
{
    const esp_err_t result = nvs_flash_init();
    s_ready = result == ESP_OK;
    if (!s_ready) {
        ESP_LOGE(TAG, "NVS init failed without erasing existing data: %s",
            esp_err_to_name(result));
    }
    return s_ready;
}

bool haunted_save_nvs_load(haunted_persistent_t *state, uint32_t *generation)
{
    if (!state || !generation) return false;
    haunted_save_defaults(state);
    *generation = 0;
    nvs_handle_t handle;
    if (!open_namespace(NVS_READONLY, &handle)) return s_ready;
    const nvs_slot_t a = inspect_key(handle, HAUNTED_NVS_SAVE_A);
    const nvs_slot_t b = inspect_key(handle, HAUNTED_NVS_SAVE_B);
    const char *key = !a.valid ? (b.valid ? HAUNTED_NVS_SAVE_B : NULL)
        : !b.valid || a.generation > b.generation ? HAUNTED_NVS_SAVE_A : HAUNTED_NVS_SAVE_B;
    bool decoded = key && read_blob(handle, key, s_scratch)
        && haunted_save_decode(s_scratch, state, generation);
    nvs_close(handle);
    if (!decoded) {
        haunted_save_defaults(state);
        *generation = 0;
    }
    return true;
}

bool haunted_save_nvs_store(const haunted_persistent_t *state, uint32_t generation)
{
    if (!state || !haunted_save_encode(s_encoded, state, generation)) return false;
    nvs_handle_t handle;
    if (!open_namespace(NVS_READWRITE, &handle)) return false;
    const nvs_slot_t a = inspect_key(handle, HAUNTED_NVS_SAVE_A);
    const nvs_slot_t b = inspect_key(handle, HAUNTED_NVS_SAVE_B);
    const bool write_b = a.valid && (!b.valid || b.generation < a.generation);
    const char *key = write_b ? HAUNTED_NVS_SAVE_B : HAUNTED_NVS_SAVE_A;
    bool ok = nvs_set_blob(handle, key, s_encoded, sizeof(s_encoded)) == ESP_OK
        && nvs_commit(handle) == ESP_OK;
    uint32_t verified_generation = 0;
    haunted_persistent_t verified = {0};
    ok = ok && read_blob(handle, key, s_scratch)
        && memcmp(s_scratch, s_encoded, sizeof(s_encoded)) == 0
        && haunted_save_decode(s_scratch, &verified, &verified_generation)
        && verified_generation == generation;
    nvs_close(handle);
    ESP_LOGI(TAG, "save generation=%lu slot=%c verified=%d",
        (unsigned long)generation, write_b ? 'B' : 'A', ok);
    return ok;
}
