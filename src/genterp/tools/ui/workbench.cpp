/*******************************************************************************
* genterp [ui]                                                     workbench.cpp
*
*   The workbench: a window over genterp's command line, built of uxoxo's
* elements (workbench.hpp).
*
*
* path:      /src/genterp/tools/ui/workbench.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

// std
#include <algorithm>  // std::max, std::min
#include <cmath>      // std::isfinite, std::lround
#include <cstdio>     // std::snprintf, std::fopen
#include <cstdlib>    // std::strtod, std::strtol
#include <cstring>    // std::strlen
#include <ctime>      // std::time
#include <string>     // std::string
#include <variant>    // std::get_if
#include <vector>     // std::vector
// uxoxo
#include <uxoxo/element_button.hpp>       // button
#include <uxoxo/element_color_field.hpp>  // color_field
#include <uxoxo/element_column.hpp>       // column
#include <uxoxo/element_combo.hpp>        // combo
#include <uxoxo/element_label.hpp>        // label
#include <uxoxo/element_number_field.hpp> // int_field, real_field, slider
#include <uxoxo/element_panel.hpp>        // panel
#include <uxoxo/element_row.hpp>          // row
#include <uxoxo/element_section.hpp>      // section
#include <uxoxo/element_selectable.hpp>   // selectable
#include <uxoxo/element_separator.hpp>    // separator
#include <uxoxo/element_table.hpp>        // table, table_row
#include <uxoxo/element_text_field.hpp>   // text_field
#include <uxoxo/element_toggle.hpp>       // toggle
// genterp
#include "../../../../inc/genterp/c/djin/djin.h"    // gt_djin
#include "../../../../inc/genterp/tools/ui/workbench.hpp" // workbench


namespace gt
{
namespace ui
{

namespace
{

namespace el = ::uxoxo::element;

using ::uxoxo::element_template;
using ::uxoxo::option_set;

// a djin's scope before one is chosen
constexpr int32_t unchosen = -2;

// the log's length, and how much of it the console shows
constexpr std::size_t log_kept  = 200u;
constexpr std::size_t log_shown = 40u;

// attrs
//   an option_set from pairs.
option_set
attrs(std::initializer_list<std::pair<const char*, ::djinterp::option_value>>
          _pairs)
{
    option_set out;

    for (const auto& each : _pairs)
    {
        out.entries[each.first] = each.second;
    }

    return out;
}

::djinterp::option_value
text_value(const std::string& _text)
{
    return ::djinterp::option_value(_text);
}

// real_text
//   a real as genterp writes one: the shortest text that reads back the
// same.
std::string
real_text(double _value)
{
    char out[64];

    gt_format_real(out, sizeof(out), _value);

    return out;
}

// source_name
//   a binding's source as a user says it.
const char*
source_name(int32_t _source)
{
    switch (_source)
    {
        case D_OPTION_ENV_SOURCE_PROGRAM:      return "program";
        case D_OPTION_ENV_SOURCE_FILE:         return "file";
        case D_OPTION_ENV_SOURCE_ENVIRONMENT:  return "environment";
        case D_OPTION_ENV_SOURCE_COMMAND_LINE: return "command line";
        case D_OPTION_ENV_SOURCE_OVERRIDE:     return "console";
        default:                               return "default";
    }
}

// lines
//   a text's lines.
std::vector<std::string>
lines(const std::string& _text)
{
    std::vector<std::string> out;
    std::size_t              at = 0u;

    while (at <= _text.size())
    {
        const std::size_t end = _text.find('\n', at);

        if (end == std::string::npos)
        {
            if (at < _text.size())
            {
                out.push_back(_text.substr(at));
            }

            break;
        }

        out.push_back(_text.substr(at, end - at));
        at = end + 1u;
    }

    return out;
}

// split_spread
//   "LOW..HIGH" into its ends; false for a list, a peak or a color.
bool
split_spread(const std::string& _text,
             std::string&       _low,
             std::string&       _high)
{
    const std::size_t dots = _text.find("..");

    if ( (dots == std::string::npos) ||
         (_text.find('@') != std::string::npos) ||
         (_text.find('|') != std::string::npos) ||
         (_text.find('#') != std::string::npos) )
    {
        return false;
    }

    _low  = _text.substr(0u, dots);
    _high = _text.substr(dots + 2u);

    return ( (!_low.empty()) &&
             (!_high.empty()) );
}

// colour_of
//   "#rrggbb" as three reals in [0, 1]; grey for anything else.
void
colour_of(const std::string& _text,
          double             _rgb[3])
{
    _rgb[0] = _rgb[1] = _rgb[2] = 0.5;

    if ( (_text.size() == 7u) &&
         (_text[0] == '#') )
    {
        for (int i = 0; i < 3; ++i)
        {
            const std::string pair = _text.substr(1u + 2u * (unsigned)i, 2u);

            _rgb[i] = std::strtol(pair.c_str(), nullptr, 16) / 255.0;
        }
    }

    return;
}

// colour_text
//   three reals in [0, 1] as "#rrggbb".
std::string
colour_text(double _r,
            double _g,
            double _b)
{
    char out[8];
    auto byte = [](double _v)
    {
        return static_cast<int>(std::lround(std::min(1.0, std::max(0.0, _v)) *
                                            255.0));
    };

    std::snprintf(out, sizeof(out), "#%02x%02x%02x", byte(_r), byte(_g),
                  byte(_b));

    return out;
}

// payload_text
//   what an event carries under "value", as a setting's text: a real, an
// integer, a bool, or text as it is.
std::string
payload_text(const option_set& _payload)
{
    const ::djinterp::option_value* got = _payload.find("value");

    if (got == nullptr)
    {
        return std::string();
    }

    if (const double* real = std::get_if<double>(got))
    {
        return real_text(*real);
    }

    if (const long* integer = std::get_if<long>(got))
    {
        return std::to_string(*integer);
    }

    if (const bool* flag = std::get_if<bool>(got))
    {
        return *flag ? "true" : "false";
    }

    if (const std::string* text = std::get_if<std::string>(got))
    {
        return *text;
    }

    return std::string();
}

// quoted
//   a value for a console line: as it is, or in double quotes where it
// holds a space, a ';' or a '#'.
std::string
quoted(const std::string& _value)
{
    if (_value.find_first_of(" \t;#\"") == std::string::npos)
    {
        return _value;
    }

    std::string out = "\"";

    for (const char c : _value)
    {
        if ( (c == '"') ||
             (c == '\\') )
        {
            out += '\\';
        }

        out += c;
    }

    return out + "\"";
}

// the console's verbs, and how each is used
const char* const verbs[][2] =
{
    { "set",       "set NAME=VALUE" },
    { "unset",     "unset NAME" },
    { "get",       "get [-v] NAME" },
    { "settings",  "settings [DJIN]" },
    { "bindings",  "bindings [SOURCE]" },
    { "djins",     "djins" },
    { "instances", "instances [TEXT]" },
    { "reset",     "reset [DJIN]" },
    { "generate",  "generate" },
    { "world",     "world" },
    { "preview",   "preview [WIDTH]" }
};

}  // namespace


//==============================================================================
// 1.  THE WORKBENCH
//==============================================================================

workbench::workbench(
    gt_cli_session& _session
)
    : m_session(_session),
      m_word(_session.brand.program),
      m_page(0),
      m_pending(-1),
      m_save_path("settings.txt"),
      m_rolls(0u)
{
    return;
}

const std::string&
workbench::word() const
{
    return m_word;
}

const std::deque<log_entry>&
workbench::log() const
{
    return m_log;
}

int32_t
workbench::page() const
{
    return m_page;
}

int32_t
workbench::scope_of(
    int32_t _djin
) const
{
    const int32_t chosen = ( (_djin >= 0) &&
                             (static_cast<std::size_t>(_djin) <
                              m_scopes.size()) )
                               ? m_scopes[static_cast<std::size_t>(_djin)]
                               : unchosen;

    // a djin of named scopes opens at its first: what its elements read
    // is each scope's, which its program binds; a djin of instances opens
    // at the whole
    if (chosen == unchosen)
    {
        const gt_djin* const djin = (_djin >= 0)
                                        ? gt_djin_at(static_cast<uint32_t>(
                                              _djin))
                                        : nullptr;

        return ( (djin != nullptr) &&
                 (djin->scoping == GT_SCOPING_NAMED) &&
                 (scope_count(djin) > 0) ) ? 0 : -1;
    }

    return chosen;
}

void
workbench::note(
    const std::string& _text
)
{
    m_status = _text;

    return;
}

// 1.1    Scopes
//------------------------------------------------------------------------------

int32_t
workbench::scope_count(
    const gt_djin* _djin
) const
{
    uint32_t count = 0u;

    switch (_djin->scoping)
    {
        case GT_SCOPING_INSTANCES:
            (void)gt_djin_instances(&count);

            return static_cast<int32_t>(count);

        case GT_SCOPING_NAMED:
            return static_cast<int32_t>(_djin->scope_count);

        default:
            return 0;
    }
}

std::string
workbench::scope_name(
    const gt_djin* _djin,
    int32_t        _place
) const
{
    if ( (_place < 0) ||
         (_place >= scope_count(_djin)) )
    {
        return std::string();
    }

    if (_djin->scoping == GT_SCOPING_NAMED)
    {
        return _djin->scope_names[_place];
    }

    uint32_t           count = 0u;
    const char* const* names = gt_djin_instances(&count);

    return names[_place];
}

std::string
workbench::name_of(
    const gt_djin* _djin,
    uint32_t       _row
) const
{
    int32_t place = -1;

    for (uint32_t d = 0u; d < gt_djin_count(); ++d)
    {
        if (gt_djin_at(d) == _djin)
        {
            place = scope_of(static_cast<int32_t>(d));
        }
    }

    const std::string scope = scope_name(_djin, place);

    return std::string(_djin->name) + "." +
           (scope.empty() ? std::string() : scope + ".") +
           _djin->rows[_row].var.name;
}

bool
workbench::find_row(
    const std::string& _name,
    gt_djin**          _djin,
    uint32_t*          _row,
    std::string*       _scope
) const
{
    const std::size_t first = _name.find('.');
    const std::size_t last  = _name.rfind('.');

    if ( (first == std::string::npos) ||
         (first == 0u) )
    {
        return false;
    }

    gt_djin* const djin = gt_djin_find(_name.c_str(), first);

    if (djin == nullptr)
    {
        return false;
    }

    const int32_t row = gt_djin_row_index(djin,
                                          _name.substr(last + 1u).c_str());

    if (row < 0)
    {
        return false;
    }

    *_djin = djin;
    *_row  = static_cast<uint32_t>(row);

    if (_scope != nullptr)
    {
        *_scope = (last > first) ? _name.substr(first + 1u, last - first - 1u)
                                 : std::string();
    }

    return true;
}

std::string
workbench::value_text(
    const gt_djin* _djin,
    uint32_t       _row,
    int32_t        _scope,
    int32_t*       _source
) const
{
    dj_option_env_value value;
    char                out[256];

    (void)gt_djin_get(_djin, _row, &_scope, (_scope >= 0) ? 1u : 0u, &value);
    gt_djin_value_text(&_djin->rows[_row].var, &value, out, sizeof(out));

    if (_source != nullptr)
    {
        *_source = value.bound ? value.source : D_OPTION_ENV_SOURCE_DEFAULT;
    }

    return out;
}

std::string
workbench::spread_text(
    const gt_djin* _djin,
    uint32_t       _row,
    int32_t        _scope
) const
{
    char out[256];

    return (gt_djin_spread(_djin, _row, &_scope, (_scope >= 0) ? 1u : 0u,
                           out, sizeof(out)) > 0u)
               ? std::string(out)
               : std::string();
}

// 1.2    Running lines
//------------------------------------------------------------------------------

::uxoxo::console::reply
workbench::run(
    const std::string& _line
)
{
    gt_strbuf reply;
    log_entry entry;

    gt_strbuf_init(&reply);

    const int32_t status = gt_console_run(&m_session.console, _line.c_str(),
                                          &reply);

    if (status == GT_CONSOLE_UNKNOWN)
    {
        gt_strbuf_append(&reply, "no command is named that: help lists them");
    }

    // what the line's changes need: the world grown again, once a frame
    if ( (status == GT_CONSOLE_OK) &&
         (m_session.console.changed >= GT_STAGE_WORLD) )
    {
        m_pending = std::max(m_pending, m_session.console.changed);
    }

    entry.line   = _line;
    entry.reply  = gt_strbuf_text(&reply);
    entry.status = status;
    gt_strbuf_free(&reply);

    m_log.push_back(entry);

    while (m_log.size() > log_kept)
    {
        m_log.pop_front();
    }

    note((status == GT_CONSOLE_OK) ? std::string() : entry.reply);

    return ::uxoxo::console::reply{ (status == GT_CONSOLE_OK) ? 0 : 1,
                                    entry.reply };
}

bool
workbench::settle()
{
    if ( (m_pending < GT_STAGE_WORLD) ||
         (!m_session.loaded) ||
         (!gt_cli_out_regrow(&m_session)) )
    {
        m_pending = (m_session.loaded && gt_cli_out_regrow(&m_session))
                        ? m_pending
                        : -1;

        return false;
    }

    const int32_t stage = m_pending;

    m_pending = -1;

    if ( ( (stage == GT_STAGE_GRAPH) &&
           (gt_world_rebuild(&m_session.world) != GT_OK) ) ||
         (gt_world_generate(&m_session.world) != GT_OK) )
    {
        m_session.grown = 0;
        note(m_session.world.error);

        return false;
    }

    m_session.grown = 1;

    return true;
}

void
workbench::install(
    ::uxoxo::console::shell& _shell
)
{
    const std::string module = m_word + ".console";

    // a line's words as written, the first `_from` passed over
    auto rest = [](const ::uxoxo::split_result& _words,
                   std::size_t                  _from)
    {
        std::string line;

        for (std::size_t i = _from; i < _words.words.size(); ++i)
        {
            line += (line.empty() ? "" : " ") + _words.words[i].written;
        }

        return line;
    };

    // the program's word: any console line
    (void)_shell.add(::uxoxo::console::command{
        m_word,
        m_word + " LINE",
        "a console line of the world's: " + m_word + " set terrain.sigma=4",
        module,
        [this, rest](::uxoxo::console::shell&,
                     const ::uxoxo::split_result& _words)
        {
            return run(rest(_words, 1u));
        } });

    // each verb that no other module holds
    for (const auto& each : verbs)
    {
        (void)_shell.add(::uxoxo::console::command{
            each[0],
            each[1],
            "the world's console: " + std::string(each[1]),
            module,
            [this, rest](::uxoxo::console::shell&,
                         const ::uxoxo::split_result& _words)
            {
                return run(rest(_words, 0u));
            } });
    }

    _shell.add_lifter(module,
                      [this](const ::uxoxo::event& _event,
                             std::string&          _line)
                      {
                          return lift(_event, _line);
                      });

    return;
}

// 1.3    Lifting the window's events
//------------------------------------------------------------------------------

std::string
workbench::route(
    const std::string& _line
) const
{
    const std::size_t start = _line.find_first_not_of(" \t");
    const std::size_t end   = _line.find_first_of(" \t", start);
    const std::string first = (start == std::string::npos)
                                  ? std::string()
                                  : _line.substr(start, end - start);

    for (const auto& each : verbs)
    {
        if (first == each[0])
        {
            return m_word + " " + _line.substr(start);
        }
    }

    return _line;
}

bool
workbench::lift(
    const ::uxoxo::event& _event,
    std::string&          _line
)
{
    const std::string& kind   = _event.kind;
    const option_set&  p      = _event.payload;
    std::string        target = p.as_string("target", "");
    std::string        extra;
    gt_djin*           djin   = nullptr;
    uint32_t           row    = 0u;
    std::string        scope;

    if (kind.compare(0u, 3u, "gt.") != 0)
    {
        return false;
    }

    // a target may carry a flag's name or a spread's end after '#'
    {
        const std::size_t hash = target.find('#');

        if (hash != std::string::npos)
        {
            extra  = target.substr(hash + 1u);
            target = target.substr(0u, hash);
        }
    }

    const bool has_row = find_row(target, &djin, &row, &scope);
    const std::string say = m_word + " ";

    _line.clear();

    // what the window shows: done here, and no line
    if (kind == "gt.page")
    {
        m_page = static_cast<int32_t>(p.as_long("value", 0L));

        return true;
    }

    if (kind == "gt.scope")
    {
        gt_djin* const named = gt_djin_find(target.c_str(), target.size());

        for (uint32_t d = 0u; d < gt_djin_count(); ++d)
        {
            if ( (named != nullptr) &&
                 (gt_djin_at(d) == named) )
            {
                m_scopes.resize(std::max<std::size_t>(m_scopes.size(), d + 1u),
                                unchosen);
                m_scopes[d] = static_cast<int32_t>(p.as_long("value", 0L)) - 1;
            }
        }

        return true;
    }

    if (kind == "gt.filter")
    {
        m_filter = p.as_string("value", "");

        return true;
    }

    if (kind == "gt.save_path")
    {
        m_save_path = p.as_string("value", m_save_path);

        return true;
    }

    if (kind == "gt.save")
    {
        gt_strbuf script;

        gt_strbuf_init(&script);
        gt_cli_session_script(&m_session, &script);

        FILE* const out = std::fopen(m_save_path.c_str(), "wb");

        if (out == nullptr)
        {
            note("cannot write " + m_save_path);
        }
        else
        {
            std::fputs(gt_strbuf_text(&script), out);
            std::fclose(out);
            note("saved " + m_save_path + ": read it back with --file " +
                 m_save_path);
        }

        gt_strbuf_free(&script);

        return true;
    }

    // what the console runs
    if (kind == "gt.line")
    {
        _line = route(p.as_string("value", ""));

        return true;
    }

    if (kind == "gt.grow")
    {
        _line = say + "generate";

        return true;
    }

    if (kind == "gt.reset")
    {
        _line = say + "reset";

        return true;
    }

    if (kind == "gt.unset")
    {
        _line = say + "unset " + target;

        return true;
    }

    if (!has_row)
    {
        return true;
    }

    const dj_option_env_var& var   = djin->rows[row].var;
    const int32_t            place = [&]()
    {
        for (int32_t s = 0; s < scope_count(djin); ++s)
        {
            if (scope_name(djin, s) == scope)
            {
                return s;
            }
        }

        return -1;
    }();
    const std::string        now   = value_text(djin, row, place, nullptr);
    const std::string        spread = spread_text(djin, row, place);
    std::string              value;

    if (kind == "gt.set")
    {
        if (p.has("r"))
        {
            value = colour_text(p.as_double("r", 0.5), p.as_double("g", 0.5),
                                p.as_double("b", 0.5));
        }
        else if ( (var.kind == D_OPTION_ENV_KIND_CHOICE) &&
                  (p.find("value") != nullptr) &&
                  (std::get_if<long>(p.find("value")) != nullptr) )
        {
            const long at = p.as_long("value", 0L);

            value = ( (at >= 0) &&
                      (static_cast<uint32_t>(at) < var.name_count) )
                        ? var.names[at].name
                        : now;
        }
        else if ( (var.kind == D_OPTION_ENV_KIND_INT) &&
                  (p.find("value") != nullptr) &&
                  (std::get_if<double>(p.find("value")) != nullptr) )
        {
            value = std::to_string(std::lround(p.as_double("value", 0.0)));
        }
        else
        {
            value = payload_text(p);
        }
    }
    else if (kind == "gt.flag")
    {
        // the set in force, with one flag put in or taken out, written as
        // the flags' names joined by '|'
        const bool  on   = p.as_bool("value", false);
        int64_t     bits = 0;
        std::string word;

        for (std::size_t at = 0u; at <= now.size(); ++at)
        {
            if ( (at == now.size()) ||
                 (now[at] == '|') )
            {
                for (uint32_t i = 0u; i < var.name_count; ++i)
                {
                    if (word == var.names[i].name)
                    {
                        bits |= var.names[i].value;
                    }
                }

                word.clear();
            }
            else
            {
                word += now[at];
            }
        }

        for (uint32_t i = 0u; i < var.name_count; ++i)
        {
            if (extra == var.names[i].name)
            {
                bits = on ? (bits | var.names[i].value)
                          : (bits & ~var.names[i].value);
            }
        }

        for (uint32_t i = 0u; i < var.name_count; ++i)
        {
            const int64_t bit = var.names[i].value;

            if ( (bit != 0) &&
                 ( (bit & (bit - 1)) == 0 ) &&
                 ( (bits & bit) != 0 ) )
            {
                value += (value.empty() ? "" : "|") +
                         std::string(var.names[i].name);
            }
        }

        if (value.empty())
        {
            value = "0";
        }
    }
    else if ( (kind == "gt.low") ||
              (kind == "gt.high") )
    {
        std::string low;
        std::string high;
        std::string end = payload_text(p);

        if (var.kind == D_OPTION_ENV_KIND_INT)
        {
            end = std::to_string(std::lround(std::strtod(end.c_str(),
                                                         nullptr)));
        }

        if (!split_spread(spread, low, high))
        {
            low = high = now;
        }

        value = (kind == "gt.low") ? end + ".." + high
                                   : low + ".." + end;
    }
    else if (kind == "gt.spread")
    {
        // one value made a spread of its own: a number a step either side,
        // held to its range; another kind its value twice
        const gt_djin_meta& meta = djin->rows[row].meta;

        if (var.kind == D_OPTION_ENV_KIND_REAL)
        {
            const double v    = std::strtod(now.c_str(), nullptr);
            const double span = ( std::isfinite(meta.minimum) &&
                                  std::isfinite(meta.maximum) &&
                                  (meta.maximum < GT_DJIN_UNBOUNDED) &&
                                  (meta.minimum > -GT_DJIN_UNBOUNDED) )
                                    ? (meta.maximum - meta.minimum) * 0.1
                                    : std::max(1.0, std::fabs(v) * 0.1);
            const double lo   = (meta.minimum > -GT_DJIN_UNBOUNDED)
                                    ? std::max(meta.minimum, v - span)
                                    : v - span;
            const double hi   = (meta.maximum < GT_DJIN_UNBOUNDED)
                                    ? std::min(meta.maximum, v + span)
                                    : v + span;

            value = real_text(lo) + ".." + real_text(hi);
        }
        else if (var.kind == D_OPTION_ENV_KIND_INT)
        {
            const long v = std::strtol(now.c_str(), nullptr, 10);

            value = std::to_string(std::max<long>(static_cast<long>(
                                                      var.minimum), v - 1)) +
                    ".." +
                    std::to_string(std::min<long>(static_cast<long>(
                                                      var.maximum), v + 1));
        }
        else if (var.kind == D_OPTION_ENV_KIND_TEXT)
        {
            value = now + ".." + now;
        }
        else
        {
            value = now + "|" + now;
        }
    }
    else if (kind == "gt.pin")
    {
        // a spread pinned to one value: a range's middle, a list's first
        std::string low;
        std::string high;

        if (split_spread(spread, low, high))
        {
            const double mid = (std::strtod(low.c_str(), nullptr) +
                                std::strtod(high.c_str(), nullptr)) * 0.5;

            value = (var.kind == D_OPTION_ENV_KIND_INT)
                        ? std::to_string(std::lround(mid))
                        : real_text(mid);
        }
        else
        {
            const std::size_t cut = spread.find_first_of("|:.@");

            value = spread.substr(0u, cut);
        }
    }
    else if (kind == "gt.roll")
    {
        // a die: a seed no one chose, different each roll
        unsigned long seed = static_cast<unsigned long>(std::time(nullptr)) ^
                             (++m_rolls * 2654435761ul);

        seed  ^= seed >> 13;
        seed  *= 0x5bd1e995ul;
        seed  ^= seed >> 15;
        value  = std::to_string(seed & 0xfffffffful);
    }
    else
    {
        return true;
    }

    _line = say + "set " + target + "=" + quoted(value);

    return true;
}

// 1.4    The view
//------------------------------------------------------------------------------

element_template
workbench::toolbar()
{
    char said[160];

    std::snprintf(said, sizeof(said), "%s %08x  |  %u cells",
                  m_session.brand.noun, static_cast<unsigned>(
                      m_session.world.hash),
                  static_cast<unsigned>(m_session.world.cells.count));

    std::vector<element_template> items;

    items.push_back(el::label(m_session.brand.title,
                              attrs({ { "tone", text_value("heading") } })));
    items.push_back(el::button(el::label("Grow"), m_session.loaded != 0,
                               attrs({ { "action", text_value("gt.grow") },
                                       { "tooltip", text_value(
                                         "grow it again: " + m_word +
                                         " generate") } })));
    items.push_back(el::button(el::label("Roll seed"), true,
                               attrs({ { "action", text_value("gt.roll") },
                                       { "target", text_value(
                                         "world.seed") },
                                       { "tooltip", text_value(
                                         "a new world.seed") } })));
    items.push_back(el::button(el::label("Reset"), true,
                               attrs({ { "action", text_value("gt.reset") },
                                       { "tooltip", text_value(
                                         "unset everything set here: " +
                                         m_word + " reset") } })));
    items.push_back(el::label(m_session.grown ? said : "nothing grown",
                              attrs({ { "tone", text_value("muted") } })));

    if (!m_status.empty())
    {
        items.push_back(el::label(m_status,
                                  attrs({ { "tone", text_value("error") } })));
    }

    return el::row(std::move(items), 1, attrs({ { "key",
                                                  text_value("toolbar") } }));
}

element_template
workbench::control(
    gt_djin* _djin,
    uint32_t _row
)
{
    const gt_djin_row&       row     = _djin->rows[_row];
    const dj_option_env_var& var     = row.var;
    const gt_djin_meta&      meta    = row.meta;
    int32_t                  place   = -1;

    for (uint32_t d = 0u; d < gt_djin_count(); ++d)
    {
        if (gt_djin_at(d) == _djin)
        {
            place = scope_of(static_cast<int32_t>(d));
        }
    }

    const std::string name    = name_of(_djin, _row);
    int32_t           source  = 0;
    const std::string now     = value_text(_djin, _row, place, &source);
    const std::string spread  = spread_text(_djin, _row, place);
    const bool        spreads = ( (gt_djin_row_spreads(&row) != 0) &&
                                  (!meta.fixed) );
    // a control fills its cell, less room for the button after it
    const option_set  common  = attrs({ { "target", text_value(name) },
                                        { "tooltip", text_value(
                                          var.help ? var.help : "") },
                                        { "width", ::djinterp::option_value(
                                          spreads ? -64.0 : -1.0) } });
    auto              with    = [&common](const char* _key,
                                          ::djinterp::option_value _value)
    {
        option_set out = common;

        out.entries[_key] = std::move(_value);

        return out;
    };
    const bool        bounded = ( (meta.minimum > -GT_DJIN_UNBOUNDED) &&
                                  (meta.maximum <  GT_DJIN_UNBOUNDED) );
    std::vector<element_template> value_cells;
    std::string       low;
    std::string       high;

    // a spread bound: its two ends, or its text
    if ( (!spread.empty()) &&
         ( (var.kind == D_OPTION_ENV_KIND_REAL) ||
           (var.kind == D_OPTION_ENV_KIND_INT) ) &&
         (split_spread(spread, low, high)) )
    {
        const double a = std::strtod(low.c_str(), nullptr);
        const double b = std::strtod(high.c_str(), nullptr);

        for (int end = 0; end < 2; ++end)
        {
            const double      v      = end ? b : a;
            const std::string action = end ? "gt.high" : "gt.low";
            option_set        each   = common;

            each.entries["width"] = ::djinterp::option_value(120.0);

            if ( (var.kind == D_OPTION_ENV_KIND_REAL) &&
                 (bounded) )
            {
                value_cells.push_back(el::slider(v, meta.minimum,
                                                 meta.maximum, action,
                                                 each));
            }
            else if (var.kind == D_OPTION_ENV_KIND_REAL)
            {
                each.entries["drag"] = ::djinterp::option_value(true);
                value_cells.push_back(el::real_field(v, action, each));
            }
            else
            {
                each.entries["min"] = ::djinterp::option_value(
                    static_cast<long>(var.minimum));
                each.entries["max"] = ::djinterp::option_value(
                    static_cast<long>(var.maximum));
                value_cells.push_back(el::int_field(std::lround(v), action,
                                                    each));
            }
        }
    }
    else if (!spread.empty())
    {
        value_cells.push_back(el::text_field(spread, "gt.set",
                                             with("commit",
                                               ::djinterp::option_value(
                                                 true))));
    }
    else
    {
        switch (var.kind)
        {
            case D_OPTION_ENV_KIND_BOOL:
                value_cells.push_back(el::toggle("", now == "true", "gt.set",
                                                 common));
                break;

            case D_OPTION_ENV_KIND_INT:
            {
                option_set each = common;

                each.entries["min"] = ::djinterp::option_value(
                    static_cast<long>(std::max<int64_t>(var.minimum,
                                                        -2147483647LL)));
                each.entries["max"] = ::djinterp::option_value(
                    static_cast<long>(std::min<int64_t>(var.maximum,
                                                        4294967295LL)));

                if (meta.hint == GT_HINT_SEED)
                {
                    each.entries["width"] = ::djinterp::option_value(140.0);
                    value_cells.push_back(el::int_field(
                        std::strtol(now.c_str(), nullptr, 10), "gt.set",
                        each));
                    value_cells.push_back(el::button(
                        el::label("roll"), true,
                        attrs({ { "action", text_value("gt.roll") },
                                { "target", text_value(name) },
                                { "small", ::djinterp::option_value(true) },
                                { "tooltip", text_value("a new seed") } })));
                }
                else
                {
                    value_cells.push_back(el::int_field(
                        std::strtol(now.c_str(), nullptr, 10), "gt.set",
                        each));
                }

                break;
            }

            case D_OPTION_ENV_KIND_REAL:
                if (bounded)
                {
                    value_cells.push_back(el::slider(
                        std::strtod(now.c_str(), nullptr), meta.minimum,
                        meta.maximum, "gt.set",
                        with("format", text_value("%.4g"))));
                }
                else
                {
                    option_set each = with("drag",
                                           ::djinterp::option_value(true));

                    each.entries["speed"] = ::djinterp::option_value(
                        (meta.step > 0.0) ? meta.step : 0.01);
                    value_cells.push_back(el::real_field(
                        std::strtod(now.c_str(), nullptr), "gt.set", each));
                }

                break;

            case D_OPTION_ENV_KIND_CHOICE:
            {
                std::vector<std::string> names;
                long                     at = -1;

                for (uint32_t i = 0u; i < var.name_count; ++i)
                {
                    names.emplace_back(var.names[i].name);

                    if (now == var.names[i].name)
                    {
                        at = static_cast<long>(i);
                    }
                }

                value_cells.push_back(el::combo(names, at, "gt.set",
                                                common));
                break;
            }

            case D_OPTION_ENV_KIND_FLAGS:
            {
                std::vector<element_template> flags;

                for (uint32_t i = 0u; i < var.name_count; ++i)
                {
                    const std::string flag = var.names[i].name;
                    const int64_t     bit  = var.names[i].value;
                    bool              on   = false;

                    // a name standing for several bits is a shorthand, not
                    // a flag of its own
                    if ( (bit == 0) ||
                         ( (bit & (bit - 1)) != 0 ) )
                    {
                        continue;
                    }

                    on = ( (now == "all") ||
                           (("|" + now + "|").find("|" + flag + "|") !=
                            std::string::npos) );
                    flags.push_back(el::toggle(flag, on, "gt.flag",
                        attrs({ { "target", text_value(name + "#" +
                                                       flag) } })));
                }

                value_cells.push_back(el::row(std::move(flags), 1));
                break;
            }

            default:
                if (meta.hint == GT_HINT_COLOR)
                {
                    double rgb[3];

                    colour_of(now, rgb);
                    value_cells.push_back(el::color_field(rgb[0], rgb[1],
                                                          rgb[2], 1.0,
                                                          "gt.set", common));
                }
                else
                {
                    value_cells.push_back(el::text_field(now, "gt.set",
                        with("commit", ::djinterp::option_value(true))));
                }

                break;
        }
    }

    // a spread made, or pinned
    if (spreads)
    {
        value_cells.push_back(el::button(
            el::label(spread.empty() ? "spread" : "pin"), true,
            attrs({ { "action", text_value(spread.empty() ? "gt.spread"
                                                          : "gt.pin") },
                    { "target", text_value(name) },
                    { "small", ::djinterp::option_value(true) },
                    { "tooltip", text_value(spread.empty()
                        ? "let each element draw its own value from a range"
                        : "one value again, for every element") } })));
    }

    std::vector<element_template> cells;

    cells.push_back(el::label(var.name,
                              attrs({ { "tooltip", text_value(name + ": " +
                                        (var.help ? var.help : "")) } })));
    cells.push_back(el::row(std::move(value_cells), 1));
    // where its value came from, and the limit in force over it, if any
    {
        char limit[160];

        limit[0] = '\0';
        (void)gt_djin_limit(_djin, _row, &place, (place >= 0) ? 1u : 0u,
                            limit, sizeof(limit));
        cells.push_back(el::label(
            limit[0] ? std::string(source_name(source)) + " " + limit
                     : std::string(source_name(source)),
            attrs({ { "tone", text_value(
                        (source == D_OPTION_ENV_SOURCE_DEFAULT)
                            ? "muted" : "accent") },
                    { "tooltip", text_value(limit[0]
                        ? std::string("held within ") + limit +
                          ": a limit set here or over this scope (" +
                          m_word + " get -v " + name + ")"
                        : std::string("where its value came from")) } })));
    }
    cells.push_back((source == D_OPTION_ENV_SOURCE_OVERRIDE)
                        ? el::button(el::label("x"), true,
                              attrs({ { "action", text_value("gt.unset") },
                                      { "target", text_value(name) },
                                      { "small", ::djinterp::option_value(
                                                     true) },
                                      { "tooltip", text_value(
                                        "unset what was set here") } }))
                        : el::label(""));

    return el::table_row(std::move(cells),
                         attrs({ { "key", text_value(name) } }));
}

element_template
workbench::page_of(
    gt_djin* _djin,
    int32_t  _place
)
{
    std::vector<element_template> items;
    const int32_t                 scopes = scope_count(_djin);

    items.push_back(el::label(_djin->title,
                              attrs({ { "tone", text_value("heading") } })));
    items.push_back(el::label(_djin->help ? _djin->help : "",
                              attrs({ { "tone", text_value("muted") },
                                      { "wrap", ::djinterp::option_value(
                                                    true) } })));

    // its scopes: the whole, or one element
    if (scopes > 0)
    {
        std::vector<std::string> names;

        names.emplace_back("every element");

        for (int32_t s = 0; s < scopes; ++s)
        {
            names.push_back(scope_name(_djin, s));
        }

        items.push_back(el::row({
            el::label("for"),
            el::combo(names, scope_of(_place) + 1, "gt.scope",
                      attrs({ { "target", text_value(_djin->name) },
                              { "width", ::djinterp::option_value(
                                             240.0) } })) }, 1));
    }

    // its rows, a table a group, the filter's alone
    std::vector<std::string>      groups;
    std::vector<element_template> sections;

    for (uint32_t r = 0u; r < _djin->count; ++r)
    {
        const char* const group = _djin->rows[r].meta.group
                                      ? _djin->rows[r].meta.group
                                      : "";

        if (std::find(groups.begin(), groups.end(), group) == groups.end())
        {
            groups.emplace_back(group);
        }
    }

    for (const std::string& group : groups)
    {
        std::vector<element_template> rows;

        for (uint32_t r = 0u; r < _djin->count; ++r)
        {
            const char* const in = _djin->rows[r].meta.group
                                       ? _djin->rows[r].meta.group
                                       : "";

            if ( (group != in) ||
                 ( (!m_filter.empty()) &&
                   (std::string(_djin->rows[r].var.name).find(m_filter) ==
                    std::string::npos) ) )
            {
                continue;
            }

            rows.push_back(control(_djin, r));
        }

        if (rows.empty())
        {
            continue;
        }

        sections.push_back(el::section(
            group.empty() ? std::string(_djin->title) : group,
            { el::table(std::string(_djin->name) + "." + group,
                        { "setting", "value", "from", "" },
                        std::move(rows),
                        attrs({ { "widths", text_value(
                                    "170\n1*\n130\n24") },
                                { "row_bg", ::djinterp::option_value(
                                    true) } })) },
            true, attrs({ { "key", text_value(group) } })));
    }

    items.push_back(el::panel(std::string(_djin->name) + ".rows",
                              std::move(sections),
                              attrs({ { "key", text_value(_djin->name) } })));

    return el::column(std::move(items), 1,
                      attrs({ { "key", text_value(std::string("page.") +
                                                  _djin->name) } }));
}

element_template
workbench::pages()
{
    std::vector<element_template> list;
    const uint32_t                count = gt_djin_count();

    m_scopes.resize(std::max<std::size_t>(m_scopes.size(), count), unchosen);
    m_page = std::min<int32_t>(std::max<int32_t>(m_page, 0),
                               static_cast<int32_t>(count) - 1);

    list.push_back(el::text_field(m_filter, "gt.filter",
                                  attrs({ { "placeholder", text_value(
                                              "filter settings") },
                                          { "width", ::djinterp::option_value(
                                              -1.0) } })));

    for (uint32_t d = 0u; d < count; ++d)
    {
        const gt_djin* const djin = gt_djin_at(d);

        list.push_back(el::selectable(djin->title,
                                      static_cast<int32_t>(d) == m_page,
                                      "gt.page", static_cast<long>(d),
                                      attrs({ { "tooltip", text_value(
                                                  djin->help ? djin->help
                                                             : "") } })));
    }

    element_template page = (count > 0u)
                                ? page_of(gt_djin_at(static_cast<uint32_t>(
                                              m_page)),
                                          m_page)
                                : el::label("no djins");

    return el::table("workbench.settings", { "", "" },
                     { el::table_row({ el::column(std::move(list), 1),
                                       std::move(page) }) },
                     attrs({ { "widths", text_value("150\n1*") } }));
}

element_template
workbench::world_pane()
{
    std::vector<element_template> items;
    gt_strbuf                     text;

    gt_strbuf_init(&text);
    items.push_back(el::label(std::string("The ") + m_session.brand.noun,
                              attrs({ { "tone", text_value("heading") } })));

    if (m_session.grown)
    {
        gt_world_summary(&m_session.world, &text);

        for (const std::string& each : lines(gt_strbuf_text(&text)))
        {
            items.push_back(el::label(each, attrs({ { "tone",
                                                      text_value("muted") }
                                                  })));
        }

        gt_strbuf_clear(&text);
        gt_console_preview(&m_session.world,
                           gt_cli_out_preview_width(&m_session), &text);

        std::vector<element_template> rows;

        for (const std::string& each : lines(gt_strbuf_text(&text)))
        {
            rows.push_back(el::label(each));
        }

        items.push_back(el::panel("world.preview", std::move(rows),
                                  attrs({ { "height",
                                            ::djinterp::option_value(320.0) },
                                          { "border",
                                            ::djinterp::option_value(true) },
                                          { "scroll_x",
                                            ::djinterp::option_value(true) }
                                        })));
    }
    else
    {
        items.push_back(el::label(m_session.loaded
                                      ? "not grown: " +
                                            std::string(m_session.world.error)
                                      : "no template: name one on the "
                                        "command line",
                                  attrs({ { "tone", text_value("error") } })));
    }

    // the command that grows it, to copy
    gt_strbuf_clear(&text);
    gt_cli_session_invocation(&m_session, &text);
    items.push_back(el::separator("the command that grows it"));
    items.push_back(el::text_field(gt_strbuf_text(&text), "gt.noop",
                                   attrs({ { "read_only",
                                             ::djinterp::option_value(true) },
                                           { "multiline",
                                             ::djinterp::option_value(true) },
                                           { "height",
                                             ::djinterp::option_value(54.0) },
                                           { "width",
                                             ::djinterp::option_value(-1.0) }
                                         })));
    items.push_back(el::row({
        el::text_field(m_save_path, "gt.save_path",
                       attrs({ { "commit", ::djinterp::option_value(true) },
                               { "width", ::djinterp::option_value(200.0) },
                               { "tooltip", text_value(
                                   "where the settings set here are "
                                   "written") } })),
        el::button(el::label("Save settings"), true,
                   attrs({ { "action", text_value("gt.save") },
                           { "tooltip", text_value(
                               "the command line's and this window's "
                               "settings, as a file --file reads") } })) },
        1));
    gt_strbuf_free(&text);

    return el::column(std::move(items), 1,
                      attrs({ { "key", text_value("world") } }));
}

element_template
workbench::console_pane()
{
    std::vector<element_template> said;
    const std::size_t             from = (m_log.size() > log_shown)
                                             ? m_log.size() - log_shown
                                             : 0u;

    for (std::size_t i = from; i < m_log.size(); ++i)
    {
        said.push_back(el::label("> " + m_log[i].line,
                                 attrs({ { "tone", text_value("accent") } })));

        for (const std::string& each : lines(m_log[i].reply))
        {
            said.push_back(el::label(each, attrs({ { "tone", text_value(
                (m_log[i].status == GT_CONSOLE_OK) ? "" : "error") } })));
        }
    }

    return el::column({
        el::separator("console"),
        el::panel("console.log", std::move(said),
                  attrs({ { "height", ::djinterp::option_value(160.0) },
                          { "border", ::djinterp::option_value(true) } })),
        el::text_field("", "gt.line",
                       attrs({ { "commit", ::djinterp::option_value(true) },
                               { "width", ::djinterp::option_value(-1.0) },
                               { "placeholder", text_value(
                                   m_word + " set terrain.sigma=4, help, "
                                   "settings ...") } })) },
        1, attrs({ { "key", text_value("console") } }));
}

element_template
workbench::view()
{
    return el::column({
        toolbar(),
        el::separator(),
        el::table("workbench", { "", "" },
                  { el::table_row({ pages(),
                                    el::column({ world_pane(),
                                                 console_pane() }, 1) }) },
                  attrs({ { "widths", text_value("3*\n2*") },
                          { "resizable", ::djinterp::option_value(true) } }))
        },
        1, attrs({ { "key", text_value("workbench") } }));
}


//==============================================================================
// 2.  A HOST
//==============================================================================

host::host(
    gt_cli_session& _session
)
    : m_bench(_session)
{
    (void)m_doc.mount(m_bench.view());
    m_shell = std::make_unique<::uxoxo::console::shell>(m_doc);
    m_bench.install(*m_shell);

    return;
}

element_template
host::frame()
{
    (void)m_doc.reconcile(m_bench.view());

    return m_doc.to_template(m_doc.root(), true, true);
}

::uxoxo::console::reply
host::offer(
    const ::uxoxo::event& _event
)
{
    return m_shell->lift(_event);
}

void
host::end_frame()
{
    (void)m_bench.settle();

    return;
}

workbench&
host::workbench_of()
{
    return m_bench;
}

::uxoxo::console::shell&
host::shell_of()
{
    return *m_shell;
}

::uxoxo::vdom::document&
host::document_of()
{
    return m_doc;
}


}  // namespace ui
}  // namespace gt
