/*******************************************************************************
* genterp [ui]                                                    gui_module.cpp
*
*   The workbench's module: what `genterp gui` loads (PROGRAM-gui, found as
* djinterp's CLI kit finds a plugin's) and runs, in a GLFW window over
* OpenGL 3, drawn by uxoxo's ImGui platform.
*
*     genterp gui course.uxo
*     genterp gui course.uxo --terrain.sigma=4 --size=1600x1000
*     genterp gui course.uxo -e "set feature.hills=3..5" --frames=3 \
*         --shot=bench.ppm
*
*   It is a program of its own, on the same kit and the same session as
* the command line's (tools/cli/session.h), in its own copy of each: it
* reads the user's settings file, the environment and the settings the
* host passed on, as `genterp grow` would, then opens the window. --frames
* draws so many frames and closes, and --shot writes the last as an image
* (a binary PPM): what a check without a person in front of it needs.
*
*   ITS NAME. The program and version it belongs to are GT_GUI_PROGRAM and
* GT_GUI_VERSION, "genterp" and genterp's version unless the build says
* otherwise: a host that carries the command line under its own name builds
* the module under it too.
*
*
* path:      /src/genterp/tools/ui/gui_module.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

// std
#include <cstdio>     // std::fopen, std::fprintf
#include <cstdlib>    // std::strtol
#include <exception>  // std::exception
#include <new>        // std::bad_alloc
#include <string>     // std::string
#include <vector>     // std::vector
// Dear ImGui, GLFW
#include <imgui.h>               // ImGui
#include <imgui_impl_glfw.h>     // the GLFW backend
#include <imgui_impl_opengl3.h>  // the OpenGL 3 backend
#include <GLFW/glfw3.h>          // GLFW, and the system's OpenGL
// djinterp
#include <djinterp/tools/cli/c/cli.h>  // the kit, D_CLI_PLUGIN
// uxoxo
#include <uxoxo/platform/imgui_platform.hpp>  // imgui_platform
#include <uxoxo/realize.hpp>                  // realize
// genterp
#include "../../../../inc/genterp/c/djin/djin.h"        // gt_djin_at
#include "../../../../inc/genterp/tools/cli/cli.h"      // gt_cli_ready
#include "../../../../inc/genterp/tools/cli/session.h"  // gt_cli_session
#include "../../../../inc/genterp/tools/ui/scene.hpp"         // draw_world
#include "../../../../inc/genterp/tools/ui/workbench.hpp"     // host


#ifndef GT_GUI_PROGRAM
    #define GT_GUI_PROGRAM "genterp"
#endif

#ifndef GT_GUI_VERSION
    #define GT_GUI_VERSION GT_VERSION_TEXT
#endif


namespace
{

// window_options
//   struct: what the module's options asked of the window.
struct window_options
{
    int                      width  = 1440;
    int                      height = 900;
    long                     frames = 0;      // 0: until it is closed
    std::string              shot;            // where the last frame goes
    std::string              page;            // the djin shown first
    std::string              draw;            // a scene's SVG, no window
    std::string              view;            // map or orbit
    double                   yaw   = 0.6;
    double                   pitch = 0.75;
    std::vector<std::string> lines;           // run before the first frame
};

// one_text
//   an option's last value, or empty.
std::string
one_text(const dj_arg_command* _command,
         const char*           _name)
{
    std::size_t             n      = 0u;
    const dj_pack_text*     values =
        d_arg_option_values(d_arg_command_option(_command, _name), &n);

    return ( (values == nullptr) ||
             (n == 0u) ) ? std::string()
                         : std::string(values[n - 1u].data,
                                       values[n - 1u].length);
}

// all_text
//   every value of an option, in order.
std::vector<std::string>
all_text(const dj_arg_command* _command,
         const char*           _name)
{
    std::size_t              n      = 0u;
    const dj_pack_text*      values =
        d_arg_option_values(d_arg_command_option(_command, _name), &n);
    std::vector<std::string> out;

    for (std::size_t i = 0u; (values != nullptr) && (i < n); ++i)
    {
        out.emplace_back(values[i].data, values[i].length);
    }

    return out;
}

// write_shot
//   the back buffer, bottom row last, as a binary PPM.
bool
write_shot(const std::string& _path,
           int                _width,
           int                _height)
{
    std::vector<unsigned char> pixels(static_cast<std::size_t>(_width) *
                                      static_cast<std::size_t>(_height) * 3u);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, _width, _height, GL_RGB, GL_UNSIGNED_BYTE,
                 pixels.data());

    FILE* const out = std::fopen(_path.c_str(), "wb");

    if (out == nullptr)
    {
        return false;
    }

    std::fprintf(out, "P6\n%d %d\n255\n", _width, _height);

    for (int y = _height - 1; y >= 0; --y)
    {
        (void)std::fwrite(pixels.data() + static_cast<std::size_t>(y) *
                              static_cast<std::size_t>(_width) * 3u,
                          1u, static_cast<std::size_t>(_width) * 3u, out);
    }

    return (std::fclose(out) == 0);
}

// run_window
//   the window: the workbench drawn each frame, what it posted run, until
// it is closed or has drawn --frames frames.
int
run_window(const dj_cli_program* _program,
           gt_cli_session&       _session,
           const window_options& _options)
{
    if (!glfwInit())
    {
        d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR,
                     "no window system: GLFW could not start");

        return D_CLI_EXIT_TROUBLE;
    }

#if defined(__APPLE__)
    const char* const glsl = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#else
    const char* const glsl = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif

    std::string title = _session.brand.title;

    if (_session.path != nullptr)
    {
        title += std::string(" - ") + _session.path;
    }

    GLFWwindow* const window = glfwCreateWindow(_options.width,
                                                _options.height,
                                                title.c_str(), nullptr,
                                                nullptr);

    if (window == nullptr)
    {
        glfwTerminate();
        d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR,
                     "no window: OpenGL 3 could not be had");

        return D_CLI_EXIT_TROUBLE;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename  = nullptr;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl);

    int status = D_CLI_EXIT_OK;

    {
        gt::ui::host bench(_session);

        // the lines asked for, as the console runs them
        for (const std::string& each : _options.lines)
        {
            const ::uxoxo::console::reply said =
                bench.shell_of().run(bench.workbench_of().route(each));

            if (said.status != 0)
            {
                d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR,
                             "-e '%s': %s", each.c_str(), said.text.c_str());
                status = D_CLI_EXIT_TROUBLE;
            }
        }

        bench.end_frame();

        // the page asked for
        for (uint32_t d = 0u; d < gt_djin_count(); ++d)
        {
            if (_options.page == gt_djin_at(d)->name)
            {
                ::uxoxo::event page;

                page.kind = "gt.page";
                page.payload.set("value", static_cast<long>(d));
                (void)bench.offer(page);
            }
        }

        for (long drawn = 0;
             (status == D_CLI_EXIT_OK) && (!glfwWindowShouldClose(window));
             ++drawn)
        {
            glfwPollEvents();
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            const ImGuiViewport* const screen = ImGui::GetMainViewport();

            ImGui::SetNextWindowPos(screen->WorkPos);
            ImGui::SetNextWindowSize(screen->WorkSize);
            ImGui::Begin("workbench", nullptr,
                         ImGuiWindowFlags_NoDecoration |
                         ImGuiWindowFlags_NoMove       |
                         ImGuiWindowFlags_NoSavedSettings);

            ::uxoxo::platform::imgui_frame        posted;
            const ::uxoxo::platform::imgui_blueprint drawn_now =
                ::uxoxo::realize<::uxoxo::platform::imgui_platform>(
                    bench.frame());

            if (drawn_now.draw)
            {
                drawn_now.draw(posted);
            }

            ImGui::End();
            ImGui::Render();

            int width  = 0;
            int height = 0;

            glfwGetFramebufferSize(window, &width, &height);
            glViewport(0, 0, width, height);
            glClearColor(0.10f, 0.10f, 0.12f, 1.00f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            const bool last = ( (_options.frames > 0) &&
                                (drawn + 1 >= _options.frames) );

            if ( (last) &&
                 (!_options.shot.empty()) &&
                 (!write_shot(_options.shot, width, height)) )
            {
                d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR,
                             "cannot write '%s'", _options.shot.c_str());
                status = D_CLI_EXIT_TROUBLE;
            }

            glfwSwapBuffers(window);

            // every event the console line it stands for
            for (const ::uxoxo::event& each : posted.events)
            {
                (void)bench.offer(each);
            }

            bench.end_frame();

            if (last)
            {
                break;
            }
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return status;
}

// the_session
//   what the module's main is given: the session and the options.
struct module_run
{
    gt_cli_session* session;
};

int
open_window(dj_cli_program* _program,
            dj_arg_command* _command,
            void*           _context)
{
    module_run&       run      = *static_cast<module_run*>(_context);
    window_options    options;
    const std::string template_path = one_text(_command, "TEMPLATE");
    const std::string size          = one_text(_command, "--size");
    const std::string frames        = one_text(_command, "--frames");

    options.shot  = one_text(_command, "--shot");
    options.page  = one_text(_command, "--page");
    options.draw  = one_text(_command, "--draw");
    options.view  = one_text(_command, "--view");

    if ( (!options.view.empty()) &&
         (options.view != "map") &&
         (options.view != "orbit") )
    {
        return d_cli_usage_error(_program, nullptr,
                                 "--view takes map or orbit: '%s'",
                                 options.view.c_str());
    }

    if (!one_text(_command, "--yaw").empty())
    {
        options.yaw = std::strtod(one_text(_command, "--yaw").c_str(),
                                  nullptr);
    }

    if (!one_text(_command, "--pitch").empty())
    {
        options.pitch = std::strtod(one_text(_command, "--pitch").c_str(),
                                    nullptr);
    }
    options.lines = all_text(_command, "--exec");

    if (!size.empty())
    {
        char*      after = nullptr;
        const long w     = std::strtol(size.c_str(), &after, 10);
        const long h     = ( (after != nullptr) &&
                             ( (*after == 'x') || (*after == 'X') ) )
                               ? std::strtol(after + 1, nullptr, 10)
                               : 0L;

        if ( (w < 200L) ||
             (h < 150L) )
        {
            return d_cli_usage_error(_program, nullptr,
                                     "--size takes WIDTHxHEIGHT, at least "
                                     "200x150: '%s'", size.c_str());
        }

        options.width  = static_cast<int>(w);
        options.height = static_cast<int>(h);
    }

    if (!frames.empty())
    {
        options.frames = std::strtol(frames.c_str(), nullptr, 10);

        if (options.frames < 1L)
        {
            return d_cli_usage_error(_program, nullptr,
                                     "--frames takes a count of 1 or more");
        }
    }

    const int ready = gt_cli_ready(_program, _command, run.session,
                                   template_path.empty()
                                       ? nullptr
                                       : template_path.c_str(), 1);

    // a template refused still opens: the window says why
    if (ready == D_CLI_EXIT_TROUBLE)
    {
        return ready;
    }

    // the scene, drawn through djinterp's geometry and camera, to a file
    if (!options.draw.empty())
    {
        gt::ui::view view;

        view.how    = (options.view == "orbit") ? gt::ui::view::mode::orbit
                                                : gt::ui::view::mode::map;
        view.width  = options.width;
        view.height = options.height;
        view.yaw    = options.yaw;
        view.pitch  = options.pitch;

        if (!run.session->grown)
        {
            d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR,
                         "nothing grown to draw");

            return D_CLI_EXIT_NO;
        }

        const std::string svg = gt::ui::svg_of(
            gt::ui::draw_world(run.session->world, view),
            run.session->brand.title);
        const int err = d_cli_write_file(options.draw.c_str(), svg.data(),
                                         svg.size());

        return (err != 0) ? d_cli_file_error(_program, "write",
                                             options.draw.c_str(), err)
                          : D_CLI_EXIT_OK;
    }

    return run_window(_program, *run.session, options);
}

// add_options
//   the module's operand and options; whether they were made.
bool
add_options(dj_arg_command* _root)
{
    dj_arg_option* const template_operand =
        d_arg_command_add_option(_root, "TEMPLATE",
                                 "the template to grow; none opens empty");
    dj_arg_option* const files =
        d_arg_command_add_option(_root, "-f,--file",
                                 "read settings from FILE");
    dj_arg_option* const lines =
        d_arg_command_add_option(_root, "-e,--exec",
                                 "run LINE in the window's console before "
                                 "the first frame");
    dj_arg_option* const size =
        d_arg_command_add_option(_root, "--size",
                                 "the window's size: 1440x900 unless said");
    dj_arg_option* const frames =
        d_arg_command_add_option(_root, "--frames",
                                 "draw N frames, then close");
    dj_arg_option* const shot =
        d_arg_command_add_option(_root, "--shot",
                                 "write the last frame to FILE, a binary "
                                 "PPM image");
    dj_arg_option* const page =
        d_arg_command_add_option(_root, "--page",
                                 "open at a djin's page: terrain, feature");
    dj_arg_option* const draw =
        d_arg_command_add_option(_root, "--draw",
                                 "draw the world to FILE as SVG, through "
                                 "djinterp's geometry and camera, and open "
                                 "no window");
    dj_arg_option* const view =
        d_arg_command_add_option(_root, "--view",
                                 "what --draw draws: map (from above) or "
                                 "orbit (columns, from a camera)");
    dj_arg_option* const yaw =
        d_arg_command_add_option(_root, "--yaw",
                                 "the orbit's turn about the vertical, in "
                                 "radians (0.6)");
    dj_arg_option* const pitch =
        d_arg_command_add_option(_root, "--pitch",
                                 "the orbit's height above the horizon, in "
                                 "radians (0.75)");

    if ( (template_operand == nullptr) || (files == nullptr) ||
         (lines == nullptr) || (size == nullptr) || (frames == nullptr) ||
         (shot == nullptr) || (page == nullptr) || (draw == nullptr) ||
         (view == nullptr) || (yaw == nullptr) || (pitch == nullptr) )
    {
        return false;
    }

    for (dj_arg_option* each : { files, lines })
    {
        d_arg_option_set_expected_range(each, 1, -1);
        d_arg_option_set_multi_option_policy(each, (int)D_ARG_MULTI_TAKE_ALL);
    }

    (void)d_arg_option_set_type_name(files, "FILE");
    (void)d_arg_option_set_type_name(lines, "LINE");
    (void)d_arg_option_set_type_name(size, "WxH");
    (void)d_arg_option_set_type_name(frames, "N");
    (void)d_arg_option_set_type_name(shot, "FILE");
    (void)d_arg_option_set_type_name(page, "DJIN");
    (void)d_arg_option_set_type_name(draw, "FILE");
    (void)d_arg_option_set_type_name(view, "VIEW");
    (void)d_arg_option_set_type_name(yaw, "R");
    (void)d_arg_option_set_type_name(pitch, "R");

    return true;
}

/*
run_gui
  The module's run: its session under the host's name, the settings the
host passed on taken off its arguments, its program made from the host,
and the window. What throws is said, and the run is trouble: nothing
crosses into the program that loaded it.
*/
int
run_gui(const dj_cli_plugin_host* _host,
        int                       _argc,
        const char* const*        _argv)
{
    gt_cli_session      session;
    gt_cli_brand        brand   = { _host->program, _host->version, nullptr,
                                    nullptr, nullptr };
    char                message[384];
    int                 status  = D_CLI_EXIT_TROUBLE;

    if (gt_cli_session_init(&session, &brand, message, sizeof(message)) !=
        GT_OK)
    {
        std::fprintf(stderr, "%s: error: %s\n", _host->program, message);
        gt_cli_session_free(&session);

        return D_CLI_EXIT_TROUBLE;
    }

    try
    {
        std::vector<const char*> kept(static_cast<std::size_t>(_argc) + 1u);
        const int                count = gt_cli_take_settings(&session, _argc,
                                                              _argv,
                                                              kept.data());
        dj_arg_parser            parser;
        dj_cli_program           program;
        module_run               run   = { &session };

        if (count < 0)
        {
            throw std::bad_alloc();
        }

        (void)d_arg_parser_init(&parser,
                                "a window over the same commands: every "
                                "control a console line",
                                _host->command);

        if ( (d_cli_program_init_plugin(&program, &parser, _host, 0u) ==
              D_ARG_OK) &&
             (add_options(&parser.command)) &&
             (d_cli_program_set_main(&program, open_window, &run, nullptr) ==
              D_ARG_OK) )
        {
            status = d_cli_program_run(&program, count, kept.data());
        }

        d_cli_program_release(&program);
        d_arg_parser_release(&parser);
    }
    catch (const std::bad_alloc&)
    {
        std::fprintf(stderr, "%s: error: out of memory\n", _host->program);
    }
    catch (const std::exception& _exception)
    {
        std::fprintf(stderr, "%s: error: %s\n", _host->program,
                     _exception.what());
    }
    catch (...)
    {
        std::fprintf(stderr, "%s: error: the window failed\n",
                     _host->program);
    }

    gt_cli_session_free(&session);

    return status;
}

}  // namespace


D_CLI_PLUGIN(GT_GUI_PROGRAM,
             GT_GUI_VERSION,
             "gui",
             "open the workbench: a window over the same commands",
             run_gui)
