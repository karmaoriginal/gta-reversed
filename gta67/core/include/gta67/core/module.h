#pragma once

// Sistema de módulos: registro con dependencias, init ordenado topológicamente,
// update por frame y shutdown inverso.

#include <memory>
#include <string>
#include <vector>

namespace gta67 {

class EventBus;
class Config;

struct ModuleContext {
  EventBus* events = nullptr;
  Config* config = nullptr;
};

class IModule {
 public:
  virtual ~IModule() = default;
  virtual const char* name() const = 0;
  // Nombres de módulos que deben inicializarse antes.
  virtual std::vector<std::string> dependencies() const { return {}; }
  virtual bool init(const ModuleContext& ctx) = 0;
  virtual void update(double dtSec) = 0;
  virtual void shutdown() = 0;
};

class ModuleRegistry {
 public:
  ModuleRegistry() = default;

  void add(std::unique_ptr<IModule> m);
  IModule* get(const std::string& name) const;

  // false si falta dependencia, hay ciclo o un init falla (apaga lo iniciado).
  bool initAll(const ModuleContext& ctx);
  void updateAll(double dtSec);
  void shutdownAll();
  bool initialized() const { return initialized_; }

 private:
  std::vector<std::unique_ptr<IModule>> modules_;
  std::vector<IModule*> order_;  // orden de init
  bool initialized_ = false;
};

}  // namespace gta67
