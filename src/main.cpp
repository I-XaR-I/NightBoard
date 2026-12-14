#include "ui/main_window.hpp"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <vector>

namespace {

void print_usage(const char* prog) {
    std::cout
        << "Usage: " << prog << " [options]\n"
        << "Options:\n"
        << "  --software-render   Force GTK 4 Cairo software renderer (GSK_RENDERER=cairo)\n"
        << "                      Recommended for VMware without 3D accel or older GPUs.\n"
        << "  -h, --help          Show this help message and exit.\n";
}

struct AppContext {
    std::unique_ptr<nb::MainWindow> window;
};

void on_activate(GtkApplication* app, gpointer user_data) {
    auto* ctx = static_cast<AppContext*>(user_data);
    if (!ctx->window) {
        ctx->window = std::make_unique<nb::MainWindow>(app);
    }
    ctx->window->present();
}

} // namespace

int main(int argc, char* argv[]) {
    std::vector<char*> gtk_args;
    gtk_args.reserve(static_cast<std::size_t>(argc));
    gtk_args.push_back(argv[0]);

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--software-render") == 0) {
            g_setenv("GSK_RENDERER", "cairo", TRUE);
        } else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            gtk_args.push_back(argv[i]);
        }
    }

#if GLIB_CHECK_VERSION(2, 74, 0)
    constexpr GApplicationFlags app_flags = G_APPLICATION_DEFAULT_FLAGS;
#else
    constexpr GApplicationFlags app_flags = G_APPLICATION_FLAGS_NONE;
#endif

    GtkApplication* app = gtk_application_new("org.nightboard.NightBoard", app_flags);
    AppContext ctx;
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &ctx);

    const int status = g_application_run(
        G_APPLICATION(app),
        static_cast<int>(gtk_args.size()),
        gtk_args.data());

    ctx.window.reset();
    g_object_unref(app);
    return status;
}
