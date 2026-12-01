#include "stdafx.h"
#include "podcast_model.h"
#include "podcast_ui.h"

DECLARE_COMPONENT_VERSION(
    "Podcasts",
    "1.0.0",
    "Podcasts player, search, follow list, and downloader for foobar2000 v2.x.\n"
    "Built against foobar2000 SDK 2026-10-01."
);

VALIDATE_COMPONENT_FILENAME("foo_podcasts.dll");

namespace {

class PodcastsInitQuit : public initquit {
public:
    void on_init() override {
        foo_podcasts::PodcastStore::instance().load();
        if (foo_podcasts::PodcastStore::instance().get_settings().auto_refresh) {
            foo_podcasts::PodcastStore::instance().refresh_all();
        }
    }

    void on_quit() override {
        foo_podcasts::PodcastStore::instance().shutdown();
    }
};

static initquit_factory_t<PodcastsInitQuit> g_podcasts_initquit;

// {C4A2E710-8B5D-4C12-9F33-2A77D1E4C003}
constexpr GUID guid_mainmenu_podcasts =
    { 0xc4a2e710, 0x8b5d, 0x4c12, { 0x9f, 0x33, 0x2a, 0x77, 0xd1, 0xe4, 0xc0, 0x03 } };

class PodcastsMainMenu : public mainmenu_commands {
public:
    t_uint32 get_command_count() override { return 1; }
    GUID get_command(t_uint32 p_index) override {
        (void)p_index;
        return guid_mainmenu_podcasts;
    }
    void get_name(t_uint32 p_index, pfc::string_base& p_out) override {
        (void)p_index;
        p_out = "Podcasts";
    }
    bool get_description(t_uint32 p_index, pfc::string_base& p_out) override {
        (void)p_index;
        p_out = "Open the Podcasts window (search, follow, download, and play podcasts).";
        return true;
    }
    GUID get_parent() override { return mainmenu_groups::view; }
    void execute(t_uint32 p_index, service_ptr_t<service_base>) override {
        (void)p_index;
        foo_podcasts::open_podcasts_popup_window();
    }
};

static mainmenu_commands_factory_t<PodcastsMainMenu> g_podcasts_mainmenu;

} // namespace
