#include "render/renderer_manager.hpp"

namespace render
{

RendererManager::RendererManager()
    : initialized_(false)
{
}

bool RendererManager::initialize(const RenderConfig& config)
{
    config_ = config;
    initialized_ = true;
    return true;
}

void RendererManager::register_renderer(BaseRenderer::Ptr renderer)
{
    if (!renderer) {
        return;
    }
    
    std::string name = renderer->get_name();
    
    auto it = renderer_map_.find(name);
    if (it != renderer_map_.end()) {
        return;
    }
    
    renderer->initialize(config_);
    
    renderer_map_[name] = renderer;
    renderers_.push_back(renderer);
    
    sort_renderers();
}

void RendererManager::unregister_renderer(const std::string& name)
{
    auto it = renderer_map_.find(name);
    if (it == renderer_map_.end()) {
        return;
    }
    
    auto renderer_ptr = it->second;
    renderer_map_.erase(it);
    
    renderers_.erase(
        std::remove(renderers_.begin(), renderers_.end(), renderer_ptr),
        renderers_.end());
}

BaseRenderer::Ptr RendererManager::get_renderer(const std::string& name)
{
    auto it = renderer_map_.find(name);
    if (it != renderer_map_.end()) {
        return it->second;
    }
    return nullptr;
}

void RendererManager::render_all(RenderContext& context)
{
    for (auto& renderer : renderers_) {
        if (renderer && renderer->is_enabled()) {
            renderer->render(context);
        }
    }
}

void RendererManager::set_renderer_enabled(const std::string& name, bool enabled)
{
    auto renderer = get_renderer(name);
    if (renderer) {
        renderer->set_enabled(enabled);
    }
}

bool RendererManager::is_renderer_enabled(const std::string& name) const
{
    auto it = renderer_map_.find(name);
    if (it != renderer_map_.end()) {
        return it->second->is_enabled();
    }
    return false;
}

void RendererManager::update_config(const RenderConfig& config)
{
    config_ = config;
    
    for (auto& renderer : renderers_) {
        if (renderer) {
            renderer->update_config(config);
        }
    }
}

std::vector<std::string> RendererManager::get_renderer_names() const
{
    std::vector<std::string> names;
    names.reserve(renderers_.size());
    
    for (const auto& renderer : renderers_) {
        if (renderer) {
            names.push_back(renderer->get_name());
        }
    }
    
    return names;
}

std::map<std::string, RendererStats> RendererManager::get_all_stats() const
{
    std::map<std::string, RendererStats> all_stats;
    
    for (const auto& renderer : renderers_) {
        if (renderer) {
            all_stats[renderer->get_name()] = renderer->get_stats();
        }
    }
    
    return all_stats;
}

void RendererManager::reset_all_stats()
{
    for (auto& renderer : renderers_) {
        if (renderer) {
            renderer->reset_stats();
        }
    }
}

void RendererManager::sort_renderers()
{
    std::sort(renderers_.begin(), renderers_.end(),
              [](const BaseRenderer::Ptr& a, const BaseRenderer::Ptr& b) {
                  return a->get_priority() < b->get_priority();
              });
}

}
