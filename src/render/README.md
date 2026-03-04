# Render Module

## 开发新的 Renderer

### 1. 创建 Renderer 类

继承 `BaseRenderer` 并实现必要的方法：

```cpp
// include/render/my_renderer.hpp
#ifndef RENDER__MY_RENDERER_HPP_
#define RENDER__MY_RENDERER_HPP_

#include "render/base_renderer.hpp"

namespace render
{

class MyRenderer : public BaseRenderer
{
public:
    MyRenderer();
    ~MyRenderer() override = default;
    
    bool initialize(const RenderConfig& config) override;
    void render(RenderContext& context) override;
    int get_priority() const override { return 50; }
    
private:
};

}

#endif
```

### 2. 实现源文件

```cpp
// src/my_renderer.cpp
#include "render/my_renderer.hpp"

namespace render
{

MyRenderer::MyRenderer()
    : BaseRenderer("my_renderer")
{
}

bool MyRenderer::initialize(const RenderConfig& config)
{
    config_ = config;
    enabled_ = true;
    return true;
}

void MyRenderer::render(RenderContext& context)
{
    if (!enabled_) {
        return;
    }
    
    start_timing();
    
    // 使用 BaseRenderer 提供的绘图方法
    draw_rectangle(context.image, cv::Rect(0, 0, 100, 100), cv::Scalar(0, 255, 0));
    draw_text(context.image, "Hello", cv::Point(10, 30), cv::Scalar(255, 255, 255));
    
    stop_timing();
}

}
```

### 3. 更新 CMakeLists.txt

```cmake
add_library(my_renderer STATIC
  src/my_renderer.cpp
)
target_link_libraries(my_renderer base_renderer)
ament_target_dependencies(my_renderer OpenCV)
target_include_directories(my_renderer PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
```

### 4. 注册到 RendererManager

```cpp
auto my_renderer = std::make_shared<render::MyRenderer>();
my_renderer->initialize(config);
manager_->register_renderer(my_renderer);
```

## Renderer 配置

### RenderConfig 结构

```yaml
bounding_box:
  enabled: true
  line_width: 2
  fill: false
  fill_alpha: 0.3

label:
  enabled: true
  font_scale: 0.6
  font_thickness: 2
  show_confidence: true
  show_track_id: false
  background_padding: 5

skeleton:
  enabled: true
  line_width: 2
  show_keypoints: true
  keypoint_radius: 4
  show_keypoint_ids: false

timestamp:
  enabled: true
  format: "%Y-%m-%d %H:%M:%S"
  position_x: 10
  position_y: 30

fps:
  enabled: true
  position_x: 10
  position_y: 60

class_colors:
  person: {r: 0, g: 255, b: 0}
  car: {r: 255, g: 0, b: 0}
  truck: {r: 0, g: 0, b: 255}
```

### 优先级说明

Renderer 按 `get_priority()` 返回值升序执行：

| Renderer | Priority |
|----------|----------|
| RoiRenderer | 5 |
| DetectionRenderer | 10 |
| PoseRenderer | 20 |
| OverlayRenderer | 100 |

### BaseRenderer 可用方法

| 方法 | 说明 |
|------|------|
| `draw_text()` | 绘制文本 |
| `draw_rectangle()` | 绘制矩形边框 |
| `draw_filled_rectangle()` | 绘制填充矩形 |
| `draw_circle()` | 绘制圆形 |
| `draw_line()` | 绘制线条 |
| `get_class_color()` | 获取类别颜色 |
| `format_confidence()` | 格式化置信度 |
| `start_timing()` / `stop_timing()` | 性能计时 |
