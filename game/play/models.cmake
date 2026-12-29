# Put the models in the program so it can start anywhere, even by itself.
file(WRITE "${out}" "#include <cstdint>\n#include <string>\n#include <vector>\n")
file(APPEND "${out}" "bool read_model(const std::string& path, std::vector<uint8_t>& to) {\n")
foreach(model IN LISTS models)
  file(READ "${model}" bytes HEX)
  string(REGEX REPLACE "(..)" "\\\\x\\1" bytes "${bytes}")
  file(APPEND "${out}" "if (path == \"${model}\") {\nstatic const char data[] = \"${bytes}\";\nto.assign(data, data + sizeof(data) - 1); return true;\n}\n")
endforeach()
file(APPEND "${out}" "return false;\n}\n")
