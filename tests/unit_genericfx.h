#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define __unit_callback
#define __unit_header

#define UNIT_MAX_PARAM_COUNT (8)
#define UNIT_GENERICFX_MAX_PARAM_COUNT (UNIT_MAX_PARAM_COUNT)
#define UNIT_PARAM_NAME_LEN (21)
#define UNIT_PARAM_NAME_SIZE (UNIT_PARAM_NAME_LEN + 1)
#define UNIT_NAME_LEN (19)
#define UNIT_NAME_SIZE (UNIT_NAME_LEN + 1)

#define k_unit_module_genericfx 7U
#define k_unit_target_nts3_kaoss (6U << 8)
#define UNIT_TARGET_PLATFORM (k_unit_target_nts3_kaoss)
#define UNIT_TARGET_PLATFORM_MASK (0x7FU << 8)
#define UNIT_TARGET_PLATFORM_IS_COMPAT(tgt) \
  ((((tgt) & UNIT_TARGET_PLATFORM_MASK) == k_unit_target_nts3_kaoss))

#define k_unit_api_2_0_0 ((2U << 16) | (0U << 8) | (0U))
#define UNIT_API_VERSION (k_unit_api_2_0_0)
#define UNIT_API_MAJOR_MASK (0x7FU << 16)
#define UNIT_API_MINOR_MASK (0x7FU << 8)
#define UNIT_API_IS_COMPAT(api) \
  ((((api) & UNIT_API_MAJOR_MASK) == (UNIT_API_VERSION & UNIT_API_MAJOR_MASK)) && \
   (((api) & UNIT_API_MINOR_MASK) <= (UNIT_API_VERSION & UNIT_API_MINOR_MASK)))

enum {
  k_unit_err_none = 0,
  k_unit_err_target = -1,
  k_unit_err_api_version = -2,
  k_unit_err_samplerate = -4,
  k_unit_err_geometry = -8,
  k_unit_err_memory = -16,
  k_unit_err_undef = -32,
};

enum {
  k_unit_param_type_none = 0U,
  k_unit_param_type_percent,
  k_unit_param_type_db,
  k_unit_param_type_cents,
  k_unit_param_type_semi,
  k_unit_param_type_oct,
  k_unit_param_type_hertz,
  k_unit_param_type_khertz,
  k_unit_param_type_bpm,
  k_unit_param_type_msec,
  k_unit_param_type_sec,
  k_unit_param_type_enum,
  k_unit_param_type_strings,
};

typedef enum {
  k_unit_touch_phase_began = 0U,
  k_unit_touch_phase_moved,
  k_unit_touch_phase_ended,
  k_unit_touch_phase_stationary,
  k_unit_touch_phase_cancelled,
  k_num_unit_touch_phases,
} unit_touch_phase_t;

enum {
  k_genericfx_param_assign_none = 0U,
  k_genericfx_param_assign_x,
  k_genericfx_param_assign_y,
  k_genericfx_param_assign_depth,
  k_num_genericfx_param_assign
};

enum {
  k_genericfx_curve_linear = 0U,
  k_genericfx_curve_exp,
  k_genericfx_curve_log,
  k_genericfx_curve_toggle,
  k_genericfx_curve_minclip,
  k_genericfx_curve_maxclip,
  k_num_genericfx_curve
};

enum {
  k_genericfx_curve_unipolar = 0U,
  k_genericfx_curve_bipolar,
  k_num_genericfx_curve_polarity
};

typedef void unit_runtime_base_context_t;
typedef const float *(*unit_runtime_genericfx_get_raw_input_ptr)(void);
typedef uint8_t *(*unit_runtime_sdram_alloc_ptr)(size_t size);
typedef void (*unit_runtime_sdram_free_ptr)(const uint8_t *mem);
typedef size_t (*unit_runtime_sdram_avail_ptr)(void);

typedef struct unit_runtime_genericfx_context {
  uint32_t touch_area_width;
  uint32_t touch_area_height;
  unit_runtime_genericfx_get_raw_input_ptr get_raw_input;
} unit_runtime_genericfx_context_t;

typedef struct unit_runtime_hooks {
  const unit_runtime_base_context_t *runtime_context;
  unit_runtime_sdram_alloc_ptr sdram_alloc;
  unit_runtime_sdram_free_ptr sdram_free;
  unit_runtime_sdram_avail_ptr sdram_avail;
} unit_runtime_hooks_t;

#pragma pack(push, 1)
typedef struct unit_runtime_desc {
  uint32_t target;
  uint32_t api;
  uint32_t samplerate;
  uint16_t frames_per_buffer;
  uint8_t input_channels;
  uint8_t output_channels;
  unit_runtime_hooks_t hooks;
} unit_runtime_desc_t;

typedef struct unit_param {
  int16_t min;
  int16_t max;
  int16_t center;
  int16_t init;
  uint8_t type;
  uint8_t frac : 4;
  uint8_t frac_mode : 1;
  uint8_t reserved : 3;
  char name[UNIT_PARAM_NAME_SIZE];
} unit_param_t;

typedef struct unit_header {
  uint32_t header_size;
  uint32_t target;
  uint32_t api;
  uint32_t dev_id;
  uint32_t unit_id;
  uint32_t version;
  char name[UNIT_NAME_SIZE];
  uint32_t reserved0;
  uint32_t reserved1;
  uint32_t num_params;
  unit_param_t params[UNIT_MAX_PARAM_COUNT];
} unit_header_t;

typedef struct genericfx_param_mapping {
  uint8_t assign;
  uint8_t curve : 7;
  uint8_t curve_polarity : 1;
  int16_t min;
  int16_t max;
  int16_t value;
} genericfx_param_mapping_t;

typedef struct genericfx_unit_header {
  unit_header_t common;
  genericfx_param_mapping_t default_mappings[UNIT_GENERICFX_MAX_PARAM_COUNT];
} genericfx_unit_header_t;
#pragma pack(pop)

extern const genericfx_unit_header_t unit_header;

#ifdef __cplusplus
}
#endif
