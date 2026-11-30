/*
 *  header.c — CRADOSSE (Korg NTS-3 kaoss pad kit, genericfx, logue SDK v2)
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *
 *  Chaîne DSP :
 *    Entrée -> XY morph 2D -> SATURATION (tube / tape / transistor)
 *           -> pré/de-emphasis -> DISTORSION (ADAA + tone + feedback)
 *           -> COMPRESSION PARALLÈLE -> CRUSHER (mid/side) -> porte adaptative
 *           -> largeur stéréo dynamique -> AGC -> exciter -> DC block 5Hz -> soft clip
 *
 *  Règles du SDK NTS-3 (genericfx_unit_header_t) :
 *    - Structure imbriquée : .common (unit_header_t) + .default_mappings
 *    - .header_size = sizeof(genericfx_unit_header_t)
 *    - .num_params = 8 exactement (UNIT_MAX_PARAM_COUNT)
 *    - .name : 19 caractères max, jeu ASCII restreint (lettres, chiffres, espace, - et _)
 *    - .dev_id : unique, jamais 0x00000000 ni les ids KORG ; voir developer_ids.md du SDK
 *    - .default_mappings : assignation de chaque paramètre au pad X / Y ou au slider
 *      FX DEPTH (modifiable ensuite par l'utilisateur sur l'appareil)
 */

#include "unit_genericfx.h"

const __unit_header genericfx_unit_header_t unit_header = {
    .common = {
        .header_size = sizeof(genericfx_unit_header_t),
        .target = UNIT_TARGET_PLATFORM | k_unit_module_genericfx,
        .api = UNIT_API_VERSION,
        .dev_id = 0x44443732U,   // "DD72"
        .unit_id = 0x00000001U,
        .version = 0x00011800U,  // v1.24.0
        .name = "CRADOSSE",
        .num_params = 8,
        .params = {
            // min, max, center, init, type, frac, frac_mode, reserved, name
            {0, 19, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"PRESETS"}},      // 0 : preset (0-19)
            {0, 100, 0, 22, k_unit_param_type_percent, 0, 0, 0, {"DRIVE"}},      // 1 : drive saturation
            {0, 2, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"TYPE"}},          // 2 : TUBE / TAPE / TRANS
            {0, 100, 0, 0, k_unit_param_type_percent, 0, 0, 0, {"DIST"}},        // 3 : drive distorsion
            {0, 100, 0, 68, k_unit_param_type_percent, 0, 0, 0, {"TONE"}},       // 4 : tone distorsion
            {0, 100, 0, 15, k_unit_param_type_percent, 0, 0, 0, {"COMP"}},        // 5 : quantité de compression
            {0, 100, 0, 41, k_unit_param_type_percent, 0, 0, 0, {"MIX"}},        // 6 : mix compression parallèle
            {0, 100, 0, 0, k_unit_param_type_percent, 0, 0, 0, {"RATE"}},        // 7 : réduction de fréquence
        },
    },
    .default_mappings = {
        // assign, curve, curve_polarity, min, max, value
        {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 19, 0},     // PRESETS
        {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 100, 22},   // DRIVE
        {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 2, 0},      // TYPE
        {k_genericfx_param_assign_y, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 0, 100, 0},          // DIST <- pad Y
        {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 100, 68},      // TONE <- pad X
        {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 100, 15},   // COMP
        {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 100, 41},   // MIX
        {k_genericfx_param_assign_depth, k_genericfx_curve_exp, k_genericfx_curve_unipolar, 0, 100, 0},      // RATE <- slider
    },
};
