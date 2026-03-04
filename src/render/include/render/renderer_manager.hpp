#ifndef RENDER__RENDERER_MANAGER_HPP_
#define RENDER__RENDERER_MANAGER_HPP_

#include "render/base_renderer.hpp"
#include "render/render_types.hpp"
#include <vector>
#include <map>
#include <memory>
#include <algorithm>

namespace render
{

class RendererManager
{
public:
    using Ptr = std::shared_ptr<RendererManager>;
    
    RendererManager();
    ~RendererManager() = default;
    
    bool initialize(const RenderConfig& config);
    
    void register_renderer(BaseRenderer::Ptr renderer);
    void unregister_renderer(const std::string& name);
    
    BaseRenderer::Ptr get_renderer(const std::string& name);
    template<typename T>
    std::shared_ptr<T> get_renderer_as(const std::string& name)
    {
        auto renderer = get_renderer(name);
        return std::dynamic_pointer_cast<T>(renderer);
    }
    
    void render_all(RenderContext& context);
    
    void set_renderer_enabled(const std::string& name, bool enabled);
    bool is_renderer_enabled(const std::string& name) const;
    
    void update_config(const RenderConfig& config);
    RenderConfig get_config() const { return config_; }
    
    std::vector<std::string> get_renderer_names() const;
    std::map<std::string, RendererStats> get_all_stats() const;
    
    void reset_all_stats();
    
    size_t renderer_count() const { return renderers_.size(); }

private:
    void sort_renderers();
    
    std::vector<BaseRenderer::Ptr> renderers_;
    std::map<std::string, BaseRenderer::Ptr> renderer_map_;
    RenderConfig config_;
    bool initialized_;
};

}

#endif
