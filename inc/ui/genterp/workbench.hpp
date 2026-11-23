/*******************************************************************************
* genterp [ui]                                                     workbench.hpp
*
*   The workbench: a window over genterp's command line, built of uxoxo's
* elements. It draws what a session (tools/cli/session.h) holds -- every
* djin a page, every row a control of its kind, a world's preview, a
* console -- and every control it draws posts an event its lifter turns
* into a console line: moving a slider is `set terrain.sigma=4.5`, as it
* would be typed in `genterp console`. So the window does nothing the
* command line cannot, and says, for every world it shows, the command that
* grows it again.
*
*   CONTROLS. A row's control is chosen by its kind and its meta: a bool a
* toggle; an int a field, a seed's with a die; a real a slider over its
* range, or a field where it has none; a choice a list; a flag set a
* toggle a flag; a color a color field; other text a field. A row that
* takes a spread has a button that makes its value one (4 is 4..4), and a
* spread bound shows as its two ends, each a control, or as its text where
* it is a list or has a peak; a button pins it to one value again. Every
* row says where its value came from, and one bound here can be unset.
*
*   SCOPES. A djin scoped by the world's instances, or by names of its own,
* has a list of its scopes over its page: choosing one shows each row as
* that instance reads it, and a change binds it in that scope alone
* (terrain.algebra.relief=2). So every aspect of a world can be set for
* the whole, and every element of it on its own.
*
*   THE SHELL. install() puts the session's console in a uxoxo shell: a
* command named for the brand's program (`genterp set ...`, or `hexcourse
* set ...` under another brand) runs any console line, and each of the
* console's verbs that no other module of the shell holds is a command of
* its own too. A line typed in the window's console that begins with one
* of the world's verbs is the world's, whoever holds the verb in the shell
* (route()); any other is the shell's. So the window's console takes
* uxoxo's lines and the session's alike, and `set terrain.sigma=4` there
* is what it is in `genterp console`.
*
*   A HOST. host holds what a window needs beside the workbench -- a
* document, a shell -- and gives, each frame, the template to draw and a
* place to offer what the frame posted. A program puts it in a window of
* any platform uxoxo realizes on; the gui module (gui_module.cpp) puts it
* in a GLFW window, and the tests in none.
*
*
* path:      /inc/ui/genterp/workbench.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

#ifndef GENTERP_INC_UI_GENTERP_WORKBENCH_HPP
#define GENTERP_INC_UI_GENTERP_WORKBENCH_HPP 1

/*
TABLE OF CONTENTS
=================
1.  THE WORKBENCH
    -------------
    1.  log_entry
    2.  workbench
2.  A HOST
    ------
    1.  host
*/

// std
#include <cstdint>  // int32_t
#include <deque>    // std::deque
#include <memory>   // std::unique_ptr
#include <string>   // std::string
#include <vector>   // std::vector
// uxoxo
#include <uxoxo/console/shell.hpp>  // shell, reply
#include <uxoxo/element.hpp>        // element_template
#include <uxoxo/event.hpp>          // event
#include <uxoxo/vdom/document.hpp>  // document
// genterp
#include "../../genterp/tools/cli/session.h"  // gt_cli_session

struct gt_djin;


namespace gt
{
namespace ui
{

//==============================================================================
// 1.  THE WORKBENCH
//==============================================================================


// 1.1    log_entry
//------------------------------------------------------------------------------
// 1.1.1
// log_entry
//   struct: one line the console ran, what it said, and how it went.
struct log_entry
{
    std::string line;
    std::string reply;
    int32_t     status = 0;
};

// 1.2    workbench
//------------------------------------------------------------------------------
// 1.2.1
// workbench
//   class: the window's model over a session, which it borrows.
class workbench
{
public:
    explicit
    workbench(
        gt_cli_session& _session
    );

    // the whole window, as a template to draw
    ::uxoxo::element_template view();

    // the session's console put in a shell (see the header): the command
    // named for the program, each verb no other module holds, and the
    // lifter that turns the window's events into lines
    void install(::uxoxo::console::shell& _shell);

    /**
     * @brief Runs one console line of the session's, and logs it. A line
     *        whose changes need the world grown again marks it; settle()
     *        grows it, once however many lines asked.
     */
    ::uxoxo::console::reply run(const std::string& _line);

    /**
     * @brief Whether an event is the window's, and the line it stands for:
     *        empty for one that changes only what the window shows -- a
     *        page, a scope, a filter -- which it has done.
     */
    bool lift(const ::uxoxo::event& _event,
              std::string&          _line);

    /**
     * @brief The line the shell runs for one typed in the window's console:
     *        a line that begins with a verb of the world's console (set,
     *        get, generate ...) is the world's, run under the program's
     *        word; any other is the shell's as it is (help, types ...).
     */
    std::string route(const std::string& _line) const;

    // grows the world again, once, if a line since the last asked; whether
    // it did
    bool settle();

    // the word the shell's command is: the brand's program
    const std::string& word() const;

    // what has been run, oldest first
    const std::deque<log_entry>& log() const;

    // the page shown: a djin's place among those registered
    int32_t page() const;

    // the scope a djin's page shows: -1 for the whole, else the place of
    // an instance, or of one of the djin's own scopes
    int32_t scope_of(int32_t _djin) const;

    // a row's full name as the page shows it now: djin[.scope].row
    std::string name_of(const gt_djin* _djin,
                        uint32_t       _row) const;

private:
    ::uxoxo::element_template toolbar();
    ::uxoxo::element_template pages();
    ::uxoxo::element_template page_of(gt_djin* _djin,
                                      int32_t  _place);
    ::uxoxo::element_template control(gt_djin* _djin,
                                      uint32_t _row);
    ::uxoxo::element_template world_pane();
    ::uxoxo::element_template console_pane();

    void        note(const std::string& _text);
    std::string scope_name(const gt_djin* _djin,
                           int32_t        _place) const;
    int32_t     scope_count(const gt_djin* _djin) const;
    bool        find_row(const std::string& _name,
                         gt_djin**          _djin,
                         uint32_t*          _row,
                         std::string*       _scope) const;
    std::string value_text(const gt_djin* _djin,
                           uint32_t       _row,
                           int32_t        _scope,
                           int32_t*       _source) const;
    std::string spread_text(const gt_djin* _djin,
                            uint32_t       _row,
                            int32_t        _scope) const;

    gt_cli_session&       m_session;
    std::string           m_word;
    std::deque<log_entry> m_log;
    std::vector<int32_t>  m_scopes;     // a djin's place: its scope shown
    int32_t               m_page;
    int32_t               m_pending;    // -1, or the gt_stage lines need
    std::string           m_filter;     // rows shown: names holding it
    std::string           m_save_path;  // where "save" writes the script
    std::string           m_status;     // the last thing said
    unsigned long         m_rolls;      // dice rolled
};


//==============================================================================
// 2.  A HOST
//==============================================================================


// 2.1    host
//------------------------------------------------------------------------------
// 2.1.1
// host
//   class: a workbench with the document and shell a window draws it
// through. Each frame: frame() is the template to draw; each event the
// frame posted goes to offer(); then end_frame().
class host
{
public:
    explicit
    host(
        gt_cli_session& _session
    );

    // the template to draw this frame: the workbench's view, reconciled
    // into the document, with each node's id and state laid over it
    ::uxoxo::element_template frame();

    // one event the frame posted, lifted to the line it stands for and run
    ::uxoxo::console::reply offer(const ::uxoxo::event& _event);

    // what the frame's lines asked: the world grown again, once
    void end_frame();

    workbench&                workbench_of();
    ::uxoxo::console::shell&  shell_of();
    ::uxoxo::vdom::document&  document_of();

private:
    workbench                                m_bench;
    ::uxoxo::vdom::document                  m_doc;
    std::unique_ptr<::uxoxo::console::shell> m_shell;
};


}  // namespace ui
}  // namespace gt


#endif  // GENTERP_INC_UI_GENTERP_WORKBENCH_HPP
