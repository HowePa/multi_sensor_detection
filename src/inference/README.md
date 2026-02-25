# 推理节点开发指南 - 添加新模型

本文档说明如何为 Inference 模块添加新的 AI 模型。

---

## 快速开始

添加新模型需要完成以下步骤：

1. 创建结果结构体（如需要）
2. 创建模型类
3. 注册到工厂
4. 更新 CMakeLists.txt
5. 添加配置文件

---

## 步骤详解

### 1. 创建结果结构体

如果新模型的输出格式与现有的 `DetResult` 或 `PoseResult` 不同，需要在 `InferResult.h` 中添加新的结果结构体。

**文件**: `include/inference/InferResult.h`

```cpp
struct SegmentationResult : public InferResult {
    cv::Mat mask;
    std::vector<int> class_ids;
    
    SegmentationResult() {
        model_type = "segmentation";
    }
};
```

**现有结果类型**：

| 结构体 | 用途 | 字段 |
|--------|------|------|
| `DetResult` | 目标检测 | `bboxes` (检测框列表) |
| `PoseResult` | 姿态估计 | `poses` (人体姿态列表) |

---

### 2. 创建模型类

创建头文件和实现文件。

**头文件**: `include/inference/SegmentationModel.h`

```cpp
#ifndef SEGMENTATION_MODEL_H
#define SEGMENTATION_MODEL_H

#include "BaseModel.h"

class SegmentationModel : public BaseModel {
private:
    float conf_thresh_;
    bool loaded_;

public:
    SegmentationModel();
    ~SegmentationModel() override;
    
    bool load(const std::string& model_path, const std::string& device) override;
    std::shared_ptr<InferResult> infer(const cv::Mat& input) override;
    void unload() override;
    std::string get_model_type() const override;
    void set_conf_thresh(float thresh) override;
    bool is_loaded() const override;
};

#endif
```

**实现文件**: `src/SegmentationModel.cpp`

```cpp
#include "inference/SegmentationModel.h"
#include <iostream>

SegmentationModel::SegmentationModel() : loaded_(false), conf_thresh_(0.5) {}

SegmentationModel::~SegmentationModel() {
    unload();
}

std::string SegmentationModel::get_model_type() const {
    return "segmentation";
}

void SegmentationModel::set_conf_thresh(float thresh) {
    conf_thresh_ = thresh;
}

bool SegmentationModel::is_loaded() const {
    return loaded_;
}

bool SegmentationModel::load(const std::string& model_path, const std::string& device) {
    std::cout << "[SegmentationModel] Loading model from: " << model_path 
              << " on device: " << device << std::endl;
    
    // TODO: 实现实际的模型加载逻辑
    // 1. 根据设备类型初始化推理引擎
    // 2. 加载模型权重
    // 3. 预热推理
    
    loaded_ = true;
    return true;
}

void SegmentationModel::unload() {
    if (loaded_) {
        std::cout << "[SegmentationModel] Unloading model" << std::endl;
        // TODO: 释放模型资源
        loaded_ = false;
    }
}

std::shared_ptr<InferResult> SegmentationModel::infer(const cv::Mat& input) {
    if (!loaded_) {
        return nullptr;
    }
    
    auto result = std::make_shared<SegmentationResult>();
    result->input_img = input.clone();
    result->model_type = "segmentation";
    
    // TODO: 实现实际的推理逻辑
    // 1. 预处理输入图像
    // 2. 执行推理
    // 3. 后处理输出
    // 4. 填充 result
    
    return result;
}
```

---

### 3. 注册到工厂

**文件**: `include/inference/ModelFactory.h`

```cpp
#include "SegmentationModel.h"

static std::unique_ptr<BaseModel> create_model(const std::string& model_type) {
    std::string normalized_type = normalize_model_type(model_type);
    
    static const std::map<std::string, std::string> type_aliases = {
        {"yolov26m_pose", "yolov26m_pose"},
        {"yolov8_det", "yolov8_det"},
        {"segmentation", "segmentation"},      // 添加新模型
        {"yolo_seg", "segmentation"},          // 添加别名（可选）
        // ...
    };
    
    // ... 映射逻辑 ...
    
    if (actual_type == "segmentation") {
        return std::make_unique<SegmentationModel>();
    }
    // ...
}
```

---

### 4. 更新 CMakeLists.txt

```cmake
add_library(inference_lib 
  src/InferenceNode.cpp 
  src/Yolov26mPoseModel.cpp 
  src/YOLOv8DetModel.cpp
  src/SegmentationModel.cpp    # 添加新源文件
)
```

---

### 5. 添加配置文件

**文件**: `config/inference_segmentation.yaml`

```yaml
inference_node:
  ros__parameters:
    task_name: "semantic_segmentation"
    input_topic: "/pipeline/main_perception_group/synced_bundle"
    input_camera_id: "cam_front"
    output_detections_topic: "/perception/segmentation/result"
    output_debug_topic: "/perception/segmentation/debug_image"
    enable_debug_output: true
    
    model:
      type: "segmentation"
      model_path: "/opt/system/models/segmentation.onnx"
      device: "GPU"
      confidence_threshold: 0.5
      input_width: 640
      input_height: 640
```

---

## BaseModel 接口说明

```cpp
class BaseModel {
public:
    virtual ~BaseModel() = default;
    
    // 加载模型
    virtual bool load(const std::string& model_path, const std::string& device) = 0;
    
    // 执行推理
    virtual std::shared_ptr<InferResult> infer(const cv::Mat& input) = 0;
    
    // 卸载模型
    virtual void unload() = 0;
    
    // 获取模型类型标识
    virtual std::string get_model_type() const = 0;
    
    // 设置置信度阈值
    virtual void set_conf_thresh(float thresh) = 0;
    
    // 检查模型是否已加载
    virtual bool is_loaded() const = 0;
};
```

---

## InferResult 结构说明

```cpp
struct InferResult {
    std::string model_type;    // 模型类型标识
    cv::Mat input_img;         // 输入图像副本
    double infer_time;         // 推理耗时(ms)
};

struct BBox {
    int class_id;
    std::string class_name;
    float confidence;
    cv::Rect bbox;
};

struct HumanPose {
    int person_id;
    float confidence;
    std::vector<cv::Point2f> keypoints;
    std::vector<float> scores;
};

struct DetResult : public InferResult {
    std::vector<BBox> bboxes;
};

struct PoseResult : public InferResult {
    std::vector<HumanPose> poses;
};
```

---

## 推理结果发布

InferenceNode 会自动将 `InferResult` 转换为 ROS2 消息发布。如果需要特殊处理，修改 `InferenceNode.cpp` 中的 `publish_inference_result()` 方法：

```cpp
void InferenceNode::publish_inference_result(const std::shared_ptr<InferResult>& result, 
                                              const std_msgs::msg::Header& header) {
    // 添加新模型类型的处理
    if (result->model_type == "segmentation") {
        auto seg_result = std::dynamic_pointer_cast<SegmentationResult>(result);
        // 处理分割结果...
    }
}
```

---

## 测试新模型

创建测试文件 `test/test_segmentation_model.cpp`：

```cpp
#include <gtest/gtest.h>
#include "inference/SegmentationModel.h"

TEST(SegmentationModelTest, LoadAndInfer) {
    SegmentationModel model;
    ASSERT_TRUE(model.load("/path/to/model.onnx", "CPU"));
    EXPECT_TRUE(model.is_loaded());
    
    cv::Mat test_image(480, 640, CV_8UC3, cv::Scalar(128, 128, 128));
    auto result = model.infer(test_image);
    
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->model_type, "segmentation");
}
```

---

## 文件清单

添加新模型需要创建/修改的文件：

| 文件 | 操作 |
|------|------|
| `include/inference/InferResult.h` | 修改（如需新结果类型） |
| `include/inference/NewModel.h` | 新建 |
| `src/NewModel.cpp` | 新建 |
| `include/inference/ModelFactory.h` | 修改 |
| `CMakeLists.txt` | 修改 |
| `config/inference_newmodel.yaml` | 新建 |
| `test/test_newmodel.cpp` | 新建（可选） |

---

## 常见问题

**Q: 如何支持新的推理后端（如 ONNX Runtime、TensorRT）？**

A: 在模型的 `load()` 方法中根据 `device` 参数选择后端：

```cpp
bool load(const std::string& model_path, const std::string& device) {
    if (device == "TensorRT") {
        // TensorRT 初始化
    } else if (device == "ONNX") {
        // ONNX Runtime 初始化
    } else if (device == "GPU") {
        // CUDA 后端
    } else {
        // CPU 后端
    }
}
```

**Q: 如何处理多输入/多输出模型？**

A: 扩展 `InferResult` 结构体或在模型类内部处理：

```cpp
struct MultiOutputResult : public InferResult {
    std::vector<cv::Mat> output_tensors;
};
```

**Q: 如何支持动态输入尺寸？**

A: 在配置文件中移除固定尺寸，在 `infer()` 中动态处理：

```cpp
std::shared_ptr<InferResult> infer(const cv::Mat& input) {
    int orig_w = input.cols;
    int orig_h = input.rows;
    // 动态 resize 或 padding
}
```
