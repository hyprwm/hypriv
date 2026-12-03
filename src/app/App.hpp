#pragma once

#include "../helpers/Memory.hpp"

#include <string>

namespace Hyprtoolkit {
    class IBackend;
}

class CViewer;

class CApp {
  public:
    CApp(std::string&& path);
    ~CApp();

    // returns the exit code
    int run();

  private:
    void                      quit(int exitCode);

    SP<Hyprtoolkit::IBackend> m_backend;
    UP<CViewer>               m_viewer;

    std::string               m_path;
    int                       m_exitCode = 0;
};
