/*******************************************************************************
* genterp [tests][ui]                                        workbench_tests.cpp
*
*   The workbench, headless: a session over a template, a host over it, and
* Dear ImGui's null backend. Each check offers the events a control posts
* -- as the window's frames would -- and reads the settings, the world and
* the console back; and every djin's page is drawn as frames, so a page
* that ImGui refuses, or whose ids clash, fails.
*
*     workbench_tests TEMPLATE
*
*
* path:      /tests/genterp/tools/ui/workbench_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

// std
#include <algorithm>  // std::count
#include <cstdio>   // std::printf
#include <cstring>  // std::strstr
#include <string>   // std::string
#include <vector>   // std::vector
// Dear ImGui
#include <imgui.h>           // ImGui
#include <imgui_impl_null.h> // the null backend
#include <imgui_internal.h>  // GImGui: errors a frame met
// uxoxo
#include <uxoxo/platform/imgui_platform.hpp>  // imgui_platform
#include <uxoxo/realize.hpp>                  // realize
// genterp
#include "../../../../inc/genterp/c/djin/djin.h"            // gt_djin_*
#include "../../../../inc/genterp/tools/cli/session.h"      // gt_cli_session
#include "../../../../inc/genterp/tools/ui/workbench.hpp"         // host


namespace
{

int g_passed = 0;
int g_failed = 0;

void
check(const char* _name,
      bool        _ok)
{
    std::printf("  %-44s %s\n", _name, _ok ? "PASS" : "FAIL");
    (_ok ? g_passed : g_failed) += 1;

    return;
}

// event
//   what a control posts: its action, its target, and a value.
template<typename Value>
::uxoxo::event
event(const std::string& _kind,
      const std::string& _target,
      Value              _value)
{
    ::uxoxo::event made;

    made.kind = _kind;
    made.payload.set("target", _target);
    made.payload.set("value", _value);

    return made;
}

::uxoxo::event
event(const std::string& _kind,
      const std::string& _target)
{
    ::uxoxo::event made;

    made.kind = _kind;
    made.payload.set("target", _target);

    return made;
}

// get
//   a setting's value as `get` says it: "NAME = VALUE".
std::string
get(gt_cli_session& _session,
    const char*     _name)
{
    gt_strbuf out;

    gt_strbuf_init(&out);
    (void)gt_settings_get(&_session.registry, _name, &out);

    std::string said = gt_strbuf_text(&out);

    gt_strbuf_free(&out);

    return said;
}

// frame
//   one ImGui frame of the host's template; the events it posted. Counts
// the errors ImGui met.
std::vector<::uxoxo::event>
frame(gt::ui::host& _host,
      int&          _errors)
{
    ImGui_ImplNull_NewFrame();
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("workbench", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoSavedSettings);

    ::uxoxo::platform::imgui_frame posted;
    const ::uxoxo::platform::imgui_blueprint drawn =
        ::uxoxo::realize<::uxoxo::platform::imgui_platform>(_host.frame());

    if (drawn.draw)
    {
        drawn.draw(posted);
    }

    ImGui::End();
    ImGui::Render();
    ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

    _errors += (GImGui->ErrorCountCurrentFrame > 0) ? 1 : 0;

    for (const ::uxoxo::event& each : posted.events)
    {
        (void)_host.offer(each);
    }

    _host.end_frame();

    return posted.events;
}

int32_t
place_of(const char* _djin)
{
    for (uint32_t d = 0u; d < gt_djin_count(); ++d)
    {
        if (std::strcmp(gt_djin_at(d)->name, _djin) == 0)
        {
            return static_cast<int32_t>(d);
        }
    }

    return -1;
}

}  // namespace


int
main(int    _argc,
     char** _argv)
{
    if (_argc < 2)
    {
        std::fprintf(stderr, "usage: workbench_tests TEMPLATE\n");

        return 2;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().DisplaySize = ImVec2(1440.0f, 900.0f);
    ImGui_ImplNull_Init();

    gt_cli_session session;
    char           message[384];

    if ( (gt_cli_session_init(&session, nullptr, message, sizeof(message)) !=
          GT_OK) ||
         (gt_cli_session_load(&session, _argv[1], message,
                              sizeof(message)) != GT_OK) ||
         (gt_cli_session_bind(&session, nullptr, 0u) != 0) ||
         (gt_cli_session_grow(&session) != GT_OK) )
    {
        std::fprintf(stderr, "workbench_tests: %s\n", message);

        return 2;
    }

    std::printf("workbench\n");

    int  errors = 0;
    {
        gt::ui::host     host(session);
        gt::ui::workbench& bench = host.workbench_of();
        const uint32_t   first = session.world.hash;

        // 1. a slider moved: set, and the world grown once, at the frame's
        //    end
        (void)host.offer(event("gt.set", "terrain.sigma", 4.5));
        check("a slider's value is set from here",
              get(session, "terrain.sigma") == "terrain.sigma = 4.5");
        check("the world waits for the frame's end",
              session.world.hash == first);
        host.end_frame();
        check("and is grown again then", session.world.hash != first);
        check("the line is logged as the console's",
              (!bench.log().empty()) &&
              (bench.log().back().line == "set terrain.sigma=4.5"));

        // 2. a value out of range is refused, and said
        (void)host.offer(event("gt.set", "terrain.sigma", 99.0));
        check("a value out of range is refused",
              (bench.log().back().status != GT_CONSOLE_OK) &&
              (get(session, "terrain.sigma") == "terrain.sigma = 4.5"));

        // 3. a spread: made, its ends moved, pinned
        (void)host.offer(event("gt.spread", "terrain.sigma"));
        const std::string spread = get(session, "terrain.sigma");
        check("a value made a spread", spread.find("..") != std::string::npos);
        (void)host.offer(event("gt.low", "terrain.sigma", 2.0));
        (void)host.offer(event("gt.high", "terrain.sigma", 9.0));
        check("its ends moved one at a time",
              get(session, "terrain.sigma") == "terrain.sigma = 2.0..9.0");
        (void)host.offer(event("gt.pin", "terrain.sigma"));
        check("and pinned to its middle",
              get(session, "terrain.sigma") == "terrain.sigma = 5.5");

        // 4. an int's field, a choice, a bool, a flag
        (void)host.offer(event("gt.set", "feature.hills", 3L));
        check("an int's field", get(session, "feature.hills") ==
                                "feature.hills = 3");
        (void)host.offer(event("gt.set", "water.kind", 0L));
        check("a choice's place is its name",
              get(session, "water.kind").find("water.kind = ") == 0u &&
              get(session, "water.kind") != "water.kind = 0");
        (void)host.offer(event("gt.flag", "world.stages#road", false));
        check("a flag taken out of a set",
              get(session, "world.stages").find("road") == std::string::npos);
        (void)host.offer(event("gt.flag", "world.stages#road", true));
        check("and put back",
              get(session, "world.stages").find("road") != std::string::npos ||
              get(session, "world.stages") == "world.stages = all");

        // 5. a scope: the page shows one instance, and binds in it alone
        const int32_t terrain = place_of("terrain");
        ::uxoxo::event scope;
        scope.kind = "gt.scope";
        scope.payload.set("target", std::string("terrain"));
        scope.payload.set("value", 1L);
        (void)host.offer(scope);
        check("a scope chosen", bench.scope_of(terrain) == 0);
        const std::string scoped = bench.name_of(gt_djin_at(
                                       static_cast<uint32_t>(terrain)),
                                       static_cast<uint32_t>(
                                           gt_djin_row_index(
                                               gt_djin_at(static_cast<uint32_t>(
                                                   terrain)), "relief")));
        check("a row's name carries it",
              std::count(scoped.begin(), scoped.end(), '.') == 2);
        (void)host.offer(event("gt.set", scoped, 2.0));
        check("and a change binds in it alone",
              get(session, scoped.c_str()) == scoped + " = 2.0" &&
              get(session, "terrain.relief") != "terrain.relief = 2.0");

        // 6. a seed rolled, a line typed, unset
        (void)host.offer(event("gt.roll", "world.seed"));
        check("a seed rolled", get(session, "world.seed") !=
                               "world.seed = 1729");
        ::uxoxo::event typed;
        typed.kind = "gt.line";
        typed.payload.set("value", std::string("genterp get feature.hills"));
        const ::uxoxo::console::reply said = host.offer(typed);
        check("a typed line runs the console",
              said.text == "feature.hills = 3");
        (void)host.offer(event("gt.unset", "feature.hills"));
        check("unset",
              get(session, "feature.hills") == "feature.hills = 2" ||
              get(session, "feature.hills").find("(") == std::string::npos);

        // 7. the shell: the program's word, and a verb of its own where
        //    uxoxo holds none
        check("the shell runs the program's word",
              host.shell_of().run("genterp get terrain.sigma").text ==
              "terrain.sigma = 5.5");
        check("and a verb no module holds",
              host.shell_of().run("generate").status == 0);

        // 8. the command that grows it carries what was set here
        gt_strbuf command;
        gt_strbuf_init(&command);
        gt_cli_session_invocation(&session, &command);
        check("the command carries the console's lines",
              std::strstr(gt_strbuf_text(&command),
                          "-e 'set terrain.sigma=5.5'") != nullptr);
        gt_strbuf_free(&command);

        // 8b. a limit typed in the window's console: what the world reads
        //     is held within it, and the row says so
        ::uxoxo::event limit;
        limit.kind = "gt.line";
        limit.payload.set("value", std::string("set terrain.sigma=[2..3]"));
        (void)host.offer(limit);
        check("a limit set from the window's console",
              get(session, "terrain.sigma") ==
              "terrain.sigma = 5.5, limited to [2.0..3.0]");
        {
            const struct gt_djin* terrain_djin =
                gt_djin_at(static_cast<uint32_t>(place_of("terrain")));
            const uint32_t sigma = static_cast<uint32_t>(
                gt_djin_row_index(terrain_djin, "sigma"));
            char limit_text[64];
            check("and what the world reads is held within it",
                  (gt_djin_limit(terrain_djin, sigma, nullptr, 0u, limit_text,
                                 sizeof(limit_text)) > 0u) &&
                  (gt_djin_real(terrain_djin, sigma, nullptr, 0u) == 3.0));
        }

        // 9. every page drawn, and a page whose spread shows two ends
        (void)host.offer(event("gt.set", "terrain.sigma",
                               std::string("3..7")));
        host.end_frame();
        errors = 0;

        for (uint32_t d = 0u; d < gt_djin_count(); ++d)
        {
            ::uxoxo::event page;
            page.kind = "gt.page";
            page.payload.set("value", static_cast<long>(d));
            (void)host.offer(page);

            for (int f = 0; f < 3; ++f)
            {
                (void)frame(host, errors);
            }
        }

        check("every page drawn, three frames each, clean", errors == 0);
        check("the pages were turned",
              bench.page() == static_cast<int32_t>(gt_djin_count()) - 1);

        // 10. a frame posts nothing of its own
        int quiet = 0;
        const std::vector<::uxoxo::event> posted = frame(host, quiet);
        check("a frame no one touched posts no line",
              [&posted]()
              {
                  for (const ::uxoxo::event& each : posted)
                  {
                      if (each.kind.compare(0u, 3u, "gt.") == 0)
                      {
                          return false;
                      }
                  }

                  return true;
              }());
    }

    gt_cli_session_free(&session);
    ImGui_ImplNull_Shutdown();
    ImGui::DestroyContext();

    std::printf("\npassed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
