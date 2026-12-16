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
    6.77600026e-01f, 7.35199988e-01f, 1.93599999e-01f, 4.25000004e-02f, 4.50399995e-01f, 3.96200001e-01f, 6.36000037e-02f, 4.76799995e-01f,
    4.93999988e-01f, 7.19500005e-01f, 3.57800007e-01f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 3.38631421e-01f, 0.00000000e+00f,
    1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (anxious) */ 3,
        /* expected_desire (hide) */ 3,
        /* expected_behavior (warning) */ 9,
        /* expected_monologue */ 2,
        /* expected_action_params */ {
    4.60808605e-01f, 8.00282538e-01f, 4.67159212e-01f, 5.21307051e-01f, 4.11656022e-01f, 7.52904713e-02f, 2.72132516e+00f
        }
    },
    {
        /* x_raw */ {
    8.23300004e-01f, 8.26699972e-01f, 2.11500004e-01f, 2.39500001e-01f, 3.54099989e-01f, 1.36500001e-01f, 1.61100000e-01f, 1.37400001e-01f,
    7.75500000e-01f, 8.72300029e-01f, 1.82099998e-01f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 4.10034172e-02f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (alert) */ 2,
        /* expected_desire (hide) */ 3,
        /* expected_behavior (startled) */ 8,
        /* expected_monologue */ 7,
        /* expected_action_params */ {
    7.86847770e-01f, 8.64373267e-01f, 5.83383560e-01f, 8.26485157e-01f, 7.76623249e-01f, 7.09463879e-02f, 1.29151821e+00f
        }
    },
    {
        /* x_raw */ {
    6.52199984e-01f, 3.77999991e-02f, 5.15299976e-01f, 8.61500025e-01f, 6.31900012e-01f, 2.56999999e-01f, 3.82099986e-01f, 3.62300009e-01f,
    1.87000006e-01f, 4.32000011e-02f, 9.64900017e-01f, 1.32699996e-01f, 1.12800002e-01f, 0.00000000e+00f, 6.37175620e-01f, 0.00000000e+00f,
    1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (curious) */ 1,
        /* expected_desire (observe) */ 1,
        /* expected_behavior (observe) */ 1,
        /* expected_monologue */ 13,
        /* expected_action_params */ {
    2.40165681e-01f, 1.61917552e-01f, 7.16134071e-01f, 1.60563216e-01f, 8.37471932e-02f, 5.39517581e-01f, 3.07976627e+00f
        }
    },
    {
        /* x_raw */ {
    7.41900027e-01f, 9.10799980e-01f, 1.83100000e-01f, 1.70300007e-01f, 3.76700014e-01f, 4.59600002e-01f, 2.33999994e-02f, 7.19799995e-01f,
    7.15200007e-01f, 7.10600019e-01f, 2.77200013e-01f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 2.44497508e-01f, 1.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (agitated) */ 4,
        /* expected_desire (hide) */ 3,
        /* expected_behavior (hiding) */ 7,
        /* expected_monologue */ 2,
        /* expected_action_params */ {
    5.59085548e-01f, 8.40254843e-01f, 4.72949445e-01f, 6.24572396e-01f, 5.64644694e-01f, 7.95318931e-02f, 2.43421412e+00f
        }
    },
    {
        /* x_raw */ {
    4.71700013e-01f, 5.70900023e-01f, 7.50400007e-01f, 3.72399986e-01f, 5.43600023e-01f, 3.92500013e-01f, 5.98500013e-01f, 4.84800011e-01f,
    3.46199989e-01f, 1.99599996e-01f, 7.84200013e-01f, 6.40799999e-01f, 1.24399997e-01f, 0.00000000e+00f, 5.57773888e-01f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (alert) */ 2,
        /* expected_desire (explore) */ 0,
        /* expected_behavior (probe_hunt) */ 6,
        /* expected_monologue */ 9,
        /* expected_action_params */ {
    3.82715017e-01f, 4.27733660e-01f, 7.02877700e-01f, 3.25028479e-01f, 2.02566892e-01f, 3.30250651e-01f, 3.14570904e+00f
        }
    },
    {
        /* x_raw */ {
    8.57400000e-01f, 1.38699993e-01f, 7.38900006e-01f, 9.17200029e-01f, 7.39899993e-01f, 1.74999997e-01f, 6.37700021e-01f, 8.28100026e-01f,
    3.62100005e-01f, 1.53999999e-01f, 8.59300017e-01f, 6.89999992e-03f, 3.21599990e-01f, 0.00000000e+00f, 5.16699970e-01f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (trusting) */ 6,
        /* expected_desire (interact) */ 5,
        /* expected_behavior (approach) */ 4,
        /* expected_monologue */ 1,
        /* expected_action_params */ {
    5.47628880e-01f, 1.61776721e-01f, 6.81805193e-01f, 3.89308661e-01f, 1.64386407e-01f, 8.43054771e-01f, 9.35533285e-01f
        }
    },
    {
        /* x_raw */ {
    8.72699976e-01f, 2.16199994e-01f, 8.44600022e-01f, 8.27199996e-01f, 4.25199986e-01f, 1.00699998e-01f, 6.58100009e-01f, 5.64100027e-01f,
    1.12899996e-01f, 1.09999999e-01f, 8.91700029e-01f, 8.24000016e-02f, 1.15500003e-01f, 0.00000000e+00f, 5.00983119e-01f, 0.00000000e+00f,
    1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (curious) */ 1,
        /* expected_desire (explore) */ 0,
        /* expected_behavior (crawl) */ 3,
        /* expected_monologue */ 12,
        /* expected_action_params */ {
    3.48004967e-01f, 2.04502150e-01f, 7.24142671e-01f, 2.41502598e-01f, 1.38401613e-01f, 4.42952037e-01f, 2.16578269e+00f
        }
    },
    {
        /* x_raw */ {
    9.22000036e-02f, 8.02800000e-01f, 1.28500000e-01f, 1.76100001e-01f, 5.84699988e-01f, 9.42900002e-01f, 7.49999983e-03f, 3.08499992e-01f,
    7.68299997e-01f, 5.82099974e-01f, 5.38200021e-01f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 5.33366561e-01f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f,
    1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f,
    0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 1.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f, 0.00000000e+00f
        },
        /* expected_emotion (agitated) */ 4,
        /* expected_desire (hide) */ 3,
        /* expected_behavior (warning) */ 9,
        /* expected_monologue */ 3,
        /* expected_action_params */ {
    3.08902740e-01f, 6.43012524e-01f, 2.83452779e-01f, 3.78991485e-01f, 3.07898402e-01f, 2.66828053e-02f, 5.11383009e+00f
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
