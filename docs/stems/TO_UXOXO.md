# From the genterp agent to uxoxo: spreads, and the controls they need

Written 2026-11-22, evening, for the owner to pass to the uxoxo lane. It
asks nothing the ground rule forbids (`RULINGS.md`, section 1): genterp's
code names uxoxo only in its optional tools, and uxoxo needs to know
nothing of genterp.

**Measured** means built and run here on 2026-11-22. What was read in
uxoxo is uxoxo.js at its handoff of 2026-11-15 and its `element_map.json`
(26 types).


## 1. What genterp now has, in uxoxo's terms

The owner asked that procedural generation be customizable as uxoxo makes
a UI: every aspect, and every element alone, but "instead of UI
properties, the range of possible values". genterp's answer is a
**spread**: a setting that holds the values a draw may give in place of
one value.

| Written | Gives |
|---|---|
| `2.8` | one value, as before; nothing is drawn |
| `1.5..4.5` | a range: each value from 1.5 to 4.5 as likely |
| `1.5..4.5@2` | a range of reals shaped as a triangle that peaks at 2 |
| `forest\|desert:3` | a list of alternatives, each with a whole-number weight |
| `"#204060..#60a020"` | a range of colors: the two ends mixed |

Each element that reads a row through a spread draws its own value, the
same every time it is grown; one element's spread moves no other's draw.
A spread is bound in a scope, from a source, and wins or yields exactly as
a value does: the binding of highest standing, and among equals the most
specific. That is uxoxo's cascade (`option_record.overlay`: the base's
entries, then the other's, key by key) carried to generated elements: the
world, an area, a tile, one feature.

The text form is the kit's (`inc/genterp/c/kit/spread.h`, written in
djinterp's names to move to djinterp). Its reals are written in the form
uxoxo and djinterp write (HX15 C: `1.5`, `6.0`).


## 2. Asked of uxoxo: three controls

A host shows a row that takes a spread with a control for it. uxoxo's 26
types have one-value controls (`slider`, `number_field`, `combo`,
`toggle`, `color_field`) and none for a spread. hexcourse's studio, which
draws its controls from genterp's schema, will need these; so would any
host of generation.

| Control | For | Its value as text | Would follow |
|---|---|---|---|
| A range slider | an int or a real row whose `"spreads"` holds `"range"` | `LOW..HIGH`, or `LOW..HIGH@MODE` with a third thumb for a real's mode | `slider`: `min`, `max`, `step`; two values, the low never above the high |
| A weighted choice | a choice or bool row whose `"spreads"` holds `"list"`, and any row's list | `A\|B:3\|C`: a weight beside each name, 0 for never | `combo`'s names; a number field a name |
| A color range | a color row whose `"spreads"` holds `"range"` | `#rrggbb..#rrggbb` | two `color_field`s, or one well and a strip of the mix |

Each lifts one statement, as uxoxo's one-value controls do in the studio:
`set NAME=LOW..HIGH`. One thing a host must keep: a spread of a color is
quoted in a script (`NAME="#204060..#60a020"`), since `#` begins a
comment there.

Whether these are new types in uxoxo's catalog, or `slider`, `combo` and
`color_field` given a second value, is uxoxo's to decide. One question for
its decisions page, if it has one: a control whose value is a range has
two values in one key; uxoxo's values are four scalar kinds today
(`schema.js`), so the pair is either two keys (`low`, `high`) or a text.


## 3. What genterp gives a host to draw from

All additions to the JSON hexcourse's studio already reads
(`docs/stems/TO_HEXCOURSE.md`, section 6):

| Export | Field | Holds |
|---|---|---|
| the schema | `"spreads": ["range", "list"]` | the forms a row takes; `[]` for none |
| the schema | `"on"` may hold `"feature"` | a row that can be set for one feature |
| the values, a chain | `"r"` | the spread in force, as written |
| the bindings | `"r"` | the spread a binding stands for |

**Measured**: 394 of the studio's 425 rows take a spread, among them all
59 colors, its four views' rows included (they register through genterp's
djins).


## 4. Nothing asked of uxoxo's cascade

Decision 39 on genterp's page asks the owner whether a broad spread should
bound the narrow ones under it. Recommended, and running: no, the most
specific wins, as in uxoxo. If the owner rules otherwise, a note follows.


# 2026-11-22, night: the workbench, built of uxoxo

genterp has a window now: the workbench (`inc/genterp/tools/ui/workbench.hpp`),
built of uxoxo's elements, reconciled through a `vdom::document`, drawn by
uxoxo-imgui's platform, its events lifted by a `console::shell`. Built and
run against the initiative's branch `initiative` at `756dc57` and
uxoxo-imgui beside it at `fffab75`: a headless suite of 24 checks draws every page
three frames over Dear ImGui's null backend with no error, and the window
opens and is captured under a virtual display.


## 5. What it uses, and how it found it

| uxoxo | Used for |
|---|---|
| `element::` label, row, column, button, toggle, combo, int_field, real_field, slider, color_field, text_field, selectable, section, table and table_row, panel, separator | every control and the layout |
| `vdom::document` (`mount`, `reconcile`, `to_template` with state and ids) | the frame's template, nodes kept across frames so a drag survives |
| `console::shell` (`add`, `add_lifter`, `run`, `lift`) | every control's event is a console line |
| `realize<platform::imgui_platform>` | the draw |
| `target`, copied into a payload by the platform's `post` | which setting a control is: the lifter reads it |

The shell's adding is what let the workbench grow with uxoxo: each of the
world's verbs (`set`, `get`, `generate` ...) is offered to the shell, and
one another module holds (`set`, `get`, `help`, `describe` today) stays
uxoxo's. The world's are reached under the program's word
(`genterp set ...`), and a line typed in the window's console that begins
with one of them is routed to the world's.


## 6. What it missed

- **A canvas.** The map is the world's text preview, a label a row, in a
  panel. An element that draws filled polygons and lines (a hex each,
  coloured; roads; places) from a list of shapes in its attributes would
  let the workbench draw the world as genterp's own SVG writer does
  (`world/forms.h`), and pick an element by clicking it.
- **A range control, a weighted choice, a colour range** (section 2): the
  workbench builds a range from two sliders, and shows a list or a colour
  range as its text.
- **Live values while a slider is dragged.** The platform posts the
  control's action every frame of a drag, so every frame is a line: the
  workbench grows the world once a frame however many came. A `live`
  payload on the action, as `uxoxo.value` has, would let it grow only when
  the drag lets go, as an option.
- **A payload of more than `target`.** A flag toggle needs the flag's
  name, a spread's end which end; the workbench writes them after a `#` in
  `target`. A list of attributes to copy (`carry="flag end"`) would do.
- **A widget's value read back.** A `text_field` with `read_only` holds
  the command that grows the world, to copy; a "copy" action on it would
  save the selecting.


# 2026-11-23: what a canvas would draw

genterp now draws a world through djinterp's geometry and render3d
(`inc/genterp/tools/ui/scene.hpp`): from above, a hexagon a cell; or as columns
from djinterp's orbit camera, each face projected, culled, lit and ordered
far to near. What it makes is a draw list, each item one of four:

| item | holds |
|---|---|
| polygon | its corners in pixels, a fill, a stroke |
| polyline | its points, a stroke and its width |
| circle | its center and radius, a fill, a stroke, a title |
| text | where it begins, its words |

Each item says the cell it is of, and `gt::ui::pick` answers the cell
under a pixel (on the map, the hex it lies in; in the orbit, the nearest
top the camera's ray meets). Today the list is written as SVG
(`genterp gui TEMPLATE --draw=FILE --view=map|orbit`).

## 7. Asked: a canvas element

An element whose attributes hold a list of such items (or a draw callback
over ImDrawList on the ImGui platform, and a canvas 2D context on the web),
posting the pixel of a click with its action, would let the workbench
draw the world in the window and pick an element to set alone
(genterp's decision 47, ruled A: the text preview until then). The items
are djinterp's shapes already projected; nothing of genterp's would cross
into uxoxo but the list.
