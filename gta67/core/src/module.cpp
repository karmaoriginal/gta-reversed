#include "gta67/core/module.h"

#include <unordered_map>

#include "gta67/core/log.h"

namespace gta67 {

void ModuleRegistry::add(std::unique_ptr<IModule> m) { modules_.push_back(std::move(m)); }

IModule* ModuleRegistry::get(const std::string& name) const {
  for (const auto& m : modules_)
    if (name == m->name()) return m.get();
  return nullptr;
}

bool ModuleRegistry::initAll(const ModuleContext& ctx) {
  if (initialized_) return true;
  // Kahn sobre dependencias (módulo -> sus deps).
  std::unordered_map<std::string, IModule*> byName;
  for (const auto& m : modules_) byName[m->name()] = m.get();

  std::unordered_map<std::string, int> indeg;  // nº deps pendientes por módulo
  std::unordered_map<std::string, std::vector<std::string>> dependents;
  for (const auto& m : modules_) indeg[m->name()] = 0;
  for (const auto& m : modules_) {
    for (const auto& d : m->dependencies()) {
      if (!byName.count(d)) {
        GTA67_LOG_ERROR("module '%s' needs missing '%s'", m->name(), d.c_str());
        setLastError(kErrCore + 1, std::string("missing module dep: ") + d);
        return false;
      }
      dependents[d].push_back(m->name());
      indeg[m->name()]++;
    }
  }
  std::vector<std::string> ready;
  for (const auto& kv : indeg)
    if (kv.second == 0) ready.push_back(kv.first);
  order_.clear();
  while (!ready.empty()) {
    const std::string n = ready.back();
    ready.pop_back();
    order_.push_back(byName[n]);
    for (const auto& dep : dependents[n]) {
      if (--indeg[dep] == 0) ready.push_back(dep);
    }
  }
  if (order_.size() != modules_.size()) {
    GTA67_LOG_ERROR("module dependency cycle detected");
    setLastError(kErrCore + 2, "module dependency cycle");
    order_.clear();
    return false;
  }
  for (IModule* m : order_) {
    GTA67_LOG_INFO("init module '%s'", m->name());
    if (!m->init(ctx)) {
      GTA67_LOG_ERROR("init failed for module '%s'", m->name());
      setLastError(kErrCore + 3, std::string("init failed: ") + m->name());
      // Apaga en inverso los ya iniciados (anteriores a m; los posteriores
      // nunca llegaron a iniciarse).
      auto pos = order_.begin();
      while (pos != order_.end() && *pos != m) ++pos;
      while (pos != order_.begin()) {
        --pos;
        (*pos)->shutdown();
      }
      order_.clear();
      return false;
    }
  }
  initialized_ = true;
  return true;
}

void ModuleRegistry::updateAll(double dtSec) {
  if (!initialized_) return;
  for (IModule* m : order_) m->update(dtSec);
}

void ModuleRegistry::shutdownAll() {
  if (!initialized_) return;
  for (auto it = order_.rbegin(); it != order_.rend(); ++it) (*it)->shutdown();
  order_.clear();
  initialized_ = false;
}

}  // namespace gta67
