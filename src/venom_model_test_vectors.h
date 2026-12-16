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
        /* expected_behavior (hiding) */ 7,
        /* expected_monologue */ 6,
        /* expected_action_params */ {
    5.48487902e-01f, 8.55800092e-01f, 5.07214069e-01f, 5.90888679e-01f, 4.90876883e-01f, 5.61935119e-02f, 2.23768759e+00f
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
        /* expected_monologue */ 33,
        /* expected_action_params */ {
    7.79504254e-02f, 9.39011723e-02f, 6.55298308e-02f, 3.90807353e-02f, 4.99069132e-02f, 4.64508273e-02f, 9.06024265e+00f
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
        /* expected_monologue */ 20,
        /* expected_action_params */ {
    4.66885179e-01f, 2.96865702e-01f, 8.56016040e-01f, 3.72499764e-01f, 1.45848826e-01f, 3.08760762e-01f, 1.60112858e+00f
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
    5.17214179e-01f, 2.30355307e-01f, 7.88937688e-01f, 3.70852321e-01f, 1.69105589e-01f, 8.29664946e-01f, 8.89727950e-01f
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
        /* expected_monologue */ 5,
        /* expected_action_params */ {
    5.52192211e-01f, 8.81782711e-01f, 4.95854467e-01f, 6.09633505e-01f, 5.04441202e-01f, 3.86801623e-02f, 2.27852392e+00f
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
        /* expected_monologue */ 38,
        /* expected_action_params */ {
    3.27073127e-01f, 1.76491022e-01f, 7.06837177e-01f, 2.15149760e-01f, 9.87992287e-02f, 7.92696238e-01f, 1.88994825e+00f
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
        /* expected_monologue */ 5,
        /* expected_action_params */ {
    5.59339821e-01f, 8.90474081e-01f, 5.15105486e-01f, 6.19779587e-01f, 4.99865502e-01f, 3.72851528e-02f, 2.08519030e+00f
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
    4.24304813e-01f, 4.23104346e-01f, 7.31837869e-01f, 3.52262229e-01f, 1.87611982e-01f, 6.77880049e-01f, 1.43258286e+00f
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
