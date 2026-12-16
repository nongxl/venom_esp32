/* Auto-generated Golden Test Vectors for ESP32-S3 boot self-check. */
#pragma once

#include "venom_model_weights.h"

#define VENOM_NUM_TEST_VECTORS 8

typedef struct {
    float x_raw[VENOM_INPUT_DIM];
    int expected_emotion;
    int expected_desire;
    int expected_behavior;
    int expected_monologue;
    float expected_action_params[VENOM_NUM_ACTION_PARAMS];
} VenomGoldenVector;

static const VenomGoldenVector VENOM_GOLDEN_VECTORS[VENOM_NUM_TEST_VECTORS] = {
    {
        /* x_raw */ {
    7.46699989e-01f, 6.97499990e-01f, 2.48099998e-01f, 2.24399999e-01f, 2.21799999e-01f, 4.86299992e-01f, 8.47999975e-02f, 6.98300004e-01f,
    4.94100004e-01f, 4.81500000e-01f, 2.38399997e-01f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 3.11101168e-01f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (anxious) */ 3,
        /* expected_desire (hide) */ 3,
        /* expected_behavior (warning) */ 9,
        /* expected_monologue */ 3,
        /* expected_action_params */ {
    5.34605086e-01f, 8.34954202e-01f, 4.90740716e-01f, 5.77780247e-01f, 4.82609808e-01f, 5.51057719e-02f, 2.72317529e+00f
        }
    },
    {
        /* x_raw */ {
    2.00200006e-01f, 4.30999994e-02f, 2.11899996e-01f, 6.78300023e-01f, 3.68099988e-01f, 8.86399984e-01f, 5.73000014e-02f, 4.65999991e-01f,
    1.23099998e-01f, 5.18999994e-02f, 9.72299993e-01f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 7.91914761e-01f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f,
    0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (exhausted) */ 5,
        /* expected_desire (recover) */ 7,
        /* expected_behavior (sleep) */ 10,
        /* expected_monologue */ 14,
        /* expected_action_params */ {
    8.47129226e-02f, 1.06223926e-01f, 4.83701341e-02f, 3.65198068e-02f, 4.41998802e-02f, 3.33963670e-02f, 9.35234833e+00f
        }
    },
    {
        /* x_raw */ {
    6.35900021e-01f, 9.44000036e-02f, 7.61900008e-01f, 7.64599979e-01f, 4.35000002e-01f, 1.72800004e-01f, 6.13399982e-01f, 6.24300003e-01f,
    2.85200000e-01f, 2.08800003e-01f, 9.13699985e-01f, 6.72900021e-01f, 4.91999984e-02f, 0.00000000e+00f, 5.03496766e-01f, 0.00000000e+00f,
    1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (curious) */ 1,
        /* expected_desire (explore) */ 0,
        /* expected_behavior (probe_hunt) */ 6,
        /* expected_monologue */ 9,
        /* expected_action_params */ {
    3.49089235e-01f, 2.78736860e-01f, 8.12305391e-01f, 2.77161449e-01f, 1.26932487e-01f, 3.40520769e-01f, 2.22065687e+00f
        }
    },
    {
        /* x_raw */ {
    7.35599995e-01f, 3.51900011e-01f, 7.71099985e-01f, 7.32200027e-01f, 6.85100019e-01f, 3.19299996e-01f, 3.28900009e-01f, 7.66499996e-01f,
    5.28599977e-01f, 2.54400015e-01f, 8.10100019e-01f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 2.99354941e-01f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (trusting) */ 6,
        /* expected_desire (interact) */ 5,
        /* expected_behavior (approach) */ 4,
        /* expected_monologue */ 1,
        /* expected_action_params */ {
    4.49984342e-01f, 1.91255614e-01f, 7.64828205e-01f, 2.85104930e-01f, 1.23097524e-01f, 8.41957629e-01f, 1.26630604e+00f
        }
    },
    {
        /* x_raw */ {
    6.66100025e-01f, 9.25000012e-01f, 7.16999993e-02f, 2.35499993e-01f, 1.81899995e-01f, 2.57400006e-01f, 1.18400000e-01f, 5.77400029e-01f,
    6.85000002e-01f, 7.11799979e-01f, 4.08499986e-01f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 3.28843147e-01f, 0.00000000e+00f,
    1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (agitated) */ 4,
        /* expected_desire (hide) */ 3,
        /* expected_behavior (warning) */ 9,
        /* expected_monologue */ 3,
        /* expected_action_params */ {
    5.12701690e-01f, 8.53415370e-01f, 5.37503898e-01f, 5.66473007e-01f, 4.77837324e-01f, 5.33210486e-02f, 2.77068281e+00f
        }
    },
    {
        /* x_raw */ {
    5.04899979e-01f, 1.42800003e-01f, 5.36099970e-01f, 8.68200004e-01f, 6.98899984e-01f, 1.68500006e-01f, 1.63299993e-01f, 4.97500002e-01f,
    2.28000000e-01f, 6.04000017e-02f, 9.77599978e-01f, 2.52000000e-02f, 1.49000004e-01f, 0.00000000e+00f, 6.01218104e-01f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    1.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (trusting) */ 6,
        /* expected_desire (interact) */ 5,
        /* expected_behavior (approach) */ 4,
        /* expected_monologue */ 1,
        /* expected_action_params */ {
    3.80246222e-01f, 1.78595528e-01f, 7.43177295e-01f, 2.59410858e-01f, 1.15014456e-01f, 7.91884601e-01f, 1.95997548e+00f
        }
    },
    {
        /* x_raw */ {
    6.57000005e-01f, 8.61800015e-01f, 1.76400006e-01f, 9.82000008e-02f, 1.20800003e-01f, 3.20699990e-01f, 1.81000009e-02f, 6.26100004e-01f,
    6.94400012e-01f, 7.54000008e-01f, 3.33600014e-01f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 2.72827953e-01f, 1.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (agitated) */ 4,
        /* expected_desire (hide) */ 3,
        /* expected_behavior (warning) */ 9,
        /* expected_monologue */ 3,
        /* expected_action_params */ {
    5.37494123e-01f, 8.71469975e-01f, 5.34578681e-01f, 5.92840016e-01f, 4.98280257e-01f, 5.10724187e-02f, 2.55708218e+00f
        }
    },
    {
        /* x_raw */ {
    8.31099987e-01f, 2.87200004e-01f, 5.72000027e-01f, 5.60000002e-01f, 7.73500025e-01f, 2.13400006e-01f, 2.04799995e-01f, 9.88399982e-01f,
    3.38699996e-01f, 4.11599994e-01f, 6.11500025e-01f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 2.12298036e-01f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (trusting) */ 6,
        /* expected_desire (interact) */ 5,
        /* expected_behavior (approach) */ 4,
        /* expected_monologue */ 1,
        /* expected_action_params */ {
    4.77222621e-01f, 2.95332789e-01f, 6.96560085e-01f, 3.76012683e-01f, 1.82750285e-01f, 8.12382817e-01f, 1.52792621e+00f
        }
    }
};

/* Returns 0 if all golden vectors match PyTorch within max_tol (e.g. 1e-4f), else failure count. */
static inline int venom_run_golden_self_test(float max_tol) {
    int failures = 0;
    for (int i = 0; i < VENOM_NUM_TEST_VECTORS; ++i) {
        int pred_emo = -1, pred_des = -1, pred_beh = -1;
        int pred_mon_top3[3] = {-1, -1, -1};
        float pred_params[VENOM_NUM_ACTION_PARAMS];
        venom_student_infer_with_monologue(VENOM_GOLDEN_VECTORS[i].x_raw, &pred_emo, &pred_des, &pred_beh, pred_params, pred_mon_top3);
        if (pred_emo != VENOM_GOLDEN_VECTORS[i].expected_emotion ||
            pred_des != VENOM_GOLDEN_VECTORS[i].expected_desire ||
            pred_beh != VENOM_GOLDEN_VECTORS[i].expected_behavior ||
            pred_mon_top3[0] != VENOM_GOLDEN_VECTORS[i].expected_monologue) {
            failures++;
            continue;
        }
        for (int p = 0; p < VENOM_NUM_ACTION_PARAMS; ++p) {
            if (fabsf(pred_params[p] - VENOM_GOLDEN_VECTORS[i].expected_action_params[p]) > max_tol) {
                failures++;
                break;
            }
        }
    }
    return failures;
}
