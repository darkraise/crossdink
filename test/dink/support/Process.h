#pragma once

#include <cstdio>
#include <cstdlib>
#include <string>

#if !defined(_WIN32)
#include <sys/wait.h>
#endif

namespace dink::test {

struct Finished {
  int exitCode = -1;
  // Standard output and standard error together, without carriage returns.
  std::string output;
};

inline std::string quoted(const std::string& text) { return "\"" + text + "\""; }

// Runs a command line through the platform's shell and waits for it.
inline Finished run(const std::string& command) {
  Finished finished;
#if defined(_WIN32)
  // cmd.exe drops the first and the last quote of a line that starts with one.
  const std::string line = "\"" + command + " 2>&1\"";
  FILE* pipe = _popen(line.c_str(), "r");
#else
  const std::string line = command + " 2>&1";
  FILE* pipe = popen(line.c_str(), "r");
#endif
  if (pipe == nullptr) return finished;
  char buffer[4096];
  size_t got = 0;
  while ((got = std::fread(buffer, 1, sizeof(buffer), pipe)) > 0) {
    for (size_t i = 0; i < got; ++i) {
      if (buffer[i] != '\r') finished.output += buffer[i];
    }
  }
#if defined(_WIN32)
  finished.exitCode = _pclose(pipe);
#else
  const int status = pclose(pipe);
  finished.exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
  return finished;
}

inline void setEnvironment(const char* name, const std::string& value) {
#if defined(_WIN32)
  _putenv_s(name, value.c_str());
#else
  if (value.empty()) {
    unsetenv(name);
  } else {
    setenv(name, value.c_str(), 1);
  }
#endif
}

}  // namespace dink::test
