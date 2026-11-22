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
