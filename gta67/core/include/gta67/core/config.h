#pragma once

// Configuración portable clave=valor con secciones [ini-lite].
// Formato: líneas `clave = valor`, comentarios `#`/`;`, secciones `[nombre]`
// que prefijan `nombre.clave`. Sin dependencias.

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace gta67 {

class Config {
 public:
  Config() = default;

  // Carga desde texto (devuelve nº de claves cargadas; ignora líneas inválidas).
  int loadFromString(const std::string& text);
  void clear();

  bool has(const std::string& key) const;
  std::vector<std::string> keys() const;

  std::string getString(const std::string& key, const std::string& def = "") const;
  std::int64_t getInt(const std::string& key, std::int64_t def = 0) const;
  double getDouble(const std::string& key, double def = 0.0) const;
  bool getBool(const std::string& key, bool def = false) const;

  void set(const std::string& key, const std::string& value);

 private:
  std::unordered_map<std::string, std::string> values_;
};

}  // namespace gta67
