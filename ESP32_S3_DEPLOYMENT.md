# Venom Student 模型对接 ESP32-S3 端侧部署指南

本文档说明如何将 Model Foundry 训练产出的轻量级多任务 MLP（以 `models/train_445_mlp/final_student.pt` 和 `encoder.json` 为例）移植到 **ESP32-S3（如 M5StickS3）** 上运行本地实时行为决策。

---

## 1. 端侧模型规格与资源评估

| 项目 | 规格说明 |
| :--- | :--- |
| **网络结构** | 2 层全连接共享骨干（ReLU）+ 4 个并行输出头 |
| **输入维度** | `36` 维（11 个连续特征 + 25 个历史 One-Hot 特征） |
| **隐藏层** | `36 -> 64 (ReLU) -> 64 (ReLU)` |
| **输出头** | `emotional_state (7)`、`desire (8)`、`behavior (12)`、`action_parameters (7, Sigmoid)` |
| **总参数量** | **8,738**（Float32 权重仅约 **34.1 KB**；Int8 量化约 **9 KB**） |
| **Flash / RAM 占用** | 远低于 ESP32-S3（通常 8MB Flash / 512KB SRAM + PSRAM）限制 |
| **PC 端基准延迟** | `~0.01 ms`（ESP32-S3 240MHz 单核实测通常 `< 1 ms`） |

---

## 2. 端侧推理完整数据流

ESP32-S3 每次决策周期按以下 4 步执行：

### 步骤 1：构造 36 维原始特征向量 `x_raw[36]`
严格按照 [encoder.py](file:///d:/workspace/ModelFoundryOrchestrator/backend/tasks/venom/encoder.py) 的顺序拼接：
1. **连续特征（下标 `0..10`，共 11 维）**：
   - `0..5`: `energy, stress, curiosity, comfort, attachment, fatigue`（均在 `[0.0, 1.0]`）
   - `6`: `lux / 2000.0`（光强归一化）
   - `7`: `microphone_level`（`[0.0, 1.0]`）
   - `8`: `imu_intensity`（`[0.0, 1.0]`）
   - `9`: `device_stability`（`[0.0, 1.0]`）
   - `10`: `min(time_since_last_action, 3600.0) / 3600.0`（距上次动作秒数归一化）
2. **历史行为 One-Hot（下标 `11..22`，共 12 维）**：
   - 顺序：`idle, crawl, observe, curious_probe, hiding, sleep, startled, warning, grooming, silent_watch, mother_signal, recovery`
3. **历史情绪 One-Hot（下标 `23..29`，共 7 维）**：
   - 顺序：`calm, curious, alert, anxious, agitated, exhausted, trusting`
4. **近期交互 One-Hot（下标 `30..35`，共 6 维）**：
   - 顺序：`none, gentle_touch, voice_call, close_observation, sudden_shake, prolonged_neglect`

### 步骤 2：Z-score 标准化
读取训练产物 `encoder.json` 中的 `mean[36]` 与 `std[36]` 数组，对全部 36 维执行：
```c
x_norm[i] = (x_raw[i] - ENCODER_MEAN[i]) / ENCODER_STD[i];
```

### 步骤 3：前向推理与解码
- **3 个分类头**：对输出 logits 取 `argmax` 得到类别索引（无需做 `softmax`）。
- **7 个连续动作参数**（已过 `Sigmoid` 输出 `[0.0, 1.0]`）：
  - `0..5`（`speed, tension, eye_focus, impulse_strength, surface_instability, social_openness`）：直接作为 `[0.0, 1.0]` 物理值使用；
  - `6`（`pause_duration`）：乘以 `10.0` 还原为 `[0.0, 10.0]` 秒。

### 步骤 4：端侧安全软约束（推荐）
在驱动舵机/屏幕表情前，建议增加极简规则兜底：
- 若 `behavior == sleep` 或 `recovery`，限制 `speed = min(speed, 0.20f)`；
- 若 `energy < 0.15f`，限制 `speed = min(speed, 0.25f)`。

---

## 3. 两种 C/C++ 移植方案

### 方案 A：零依赖纯 C 静态头文件（最推荐，极简稳定）
由于网络仅有 2 层 `Linear + ReLU`，**不需要引入任何 TFLite Micro 或 ESP-DL 第三方库**，直接用 Python 将 `final_student.pt` 与 `encoder.json` 导出为 `venom_model_weights.h` 即可。

1. **Python 导出权重脚本示例**：
```python
import json, torch
from pathlib import Path

ckpt = torch.load("models/train_445_mlp/final_student.pt", map_location="cpu", weights_only=False)
enc = json.loads(Path("models/train_445_mlp/encoder.json").read_text(encoding="utf-8"))
sd = ckpt["state_dict"]

# 需导出的张量:
# backbone.0.weight (64, 36), backbone.0.bias (64)
# backbone.3.weight (64, 64), backbone.3.bias (64)
# emotion_head.weight/bias, desire_head.weight/bias, behavior_head.weight/bias
# action_head.0.weight (7, 64), action_head.0.bias (7)
# 以及 enc["mean"], enc["std"]
```

2. **ESP32-S3 纯 C 前向推理核心示例**：
```c
#include <math.h>

static inline float relu_f(float x) { return x > 0.0f ? x : 0.0f; }
static inline float sigmoid_f(float x) { return 1.0f / (1.0f + expf(-x)); }

static void linear_layer(const float *in, int in_dim,
                         const float *w, const float *b,
                         float *out, int out_dim, int apply_relu) {
    for (int o = 0; o < out_dim; ++o) {
        float sum = b[o];
        const float *w_row = w + o * in_dim;
        for (int i = 0; i < in_dim; ++i) {
            sum += in[i] * w_row[i];
        }
        out[o] = apply_relu ? relu_f(sum) : sum;
    }
}
```

### 方案 B：ONNX → TFLite Micro / ESP-DL（适合后续模型变大时）
若后续模型扩展为更大网络或需要 Int8 硬件 SIMD 加速，可按以下链路转换：
1. `torch.onnx.export(...)` 导出 `.onnx`；
2. 使用 `onnx2tf` 转为 `.tflite`（可选 Int8 量化）；
3. 使用 `xxd -i model.tflite > model_data.cc` 接入 `esp-tflite-micro` 组件。

---

## 4. 固件联调检查清单
- [ ] 确认固件中 `EMOTIONAL_STATES` / `DESIRES` / `BEHAVIORS` 枚举顺序与 [schema.py](file:///d:/workspace/ModelFoundryOrchestrator/backend/tasks/venom/schema.py) 完全一致。
- [ ] 用 PC 端 `evaluator.predict_single` 接口对同一组输入跑一次预测，与 ESP32-S3 串口打印结果逐一比对，确认数值误差 `< 1e-4`。
- [ ] 在设备端验证单次推理耗时与 FreeRTOS 任务栈占用（建议推理任务栈预留 `>= 4096` 字节）。
