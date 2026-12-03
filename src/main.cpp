#include "app/App.hpp"
#include "helpers/Logger.hpp"

#include <hyprutils/cli/ArgumentParser.hpp>

#include <format>
#include <print>
#include <string>

using namespace Hyprutils::CLI;

static bool registerOptions(CArgumentParser& parser) {
    return parser.registerBoolOption("verbose", "", "Enable more logging") && parser.registerBoolOption("help", "h", "Show the help menu") &&
        parser.registerPositionalArgs("image", "The image to show");
}

int main(int argc, const char** argv) {
    CArgumentParser parser({argv, sc<size_t>(argc)});

    g_logger->setLogLevel(LOG_WARN);

    if (!registerOptions(parser)) {
        g_logger->log(LOG_CRIT, "Failed registering arguments");
        return 1;
    }

    if (const auto RET = parser.parse(); !RET) {
        g_logger->log(LOG_ERR, "Failed parsing arguments: {}", RET.error());
        return 1;
    }

    if (parser.getBool("help").value_or(false)) {
        std::println("{}", parser.getDescription(std::format("hypriv v{}", HYPRIV_VERSION)));
        return 0;
    }

    if (parser.getBool("verbose").value_or(false))
        g_logger->setLogLevel(LOG_TRACE);

    if (parser.getPositionalArgs().size() != 1) {
        g_logger->log(LOG_ERR, "Expected one image, got {}", parser.getPositionalArgs().size());
        return 1;
    }

    return CApp{std::string{parser.getPositionalArgs().front()}}.run();
}
