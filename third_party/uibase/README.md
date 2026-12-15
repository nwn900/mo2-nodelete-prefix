# Vendored Mod Organizer uibase headers

These directories contain unmodified `.h` files from
[ModOrganizer2/modorganizer-uibase](https://github.com/ModOrganizer2/modorganizer-uibase),
used only to compile this plugin against the matching MO2 plugin ABI. They are
not linked into the plugin.

| Directory | Source | Purpose |
| --- | --- | --- |
| `2.4.4/src/` | uibase headers shipped with Mod Organizer 2.4.4 (legacy `src/` layout, 61 headers) | Qt 5 build for MO2 2.4.4 |
| `2.5.2/src/` | uibase tag `v2.5.2` (78 headers) | Qt 6 build for MO2 2.5.0+ |

`IPlugin`, `VersionInfo`, and `PluginSetting` are byte-for-byte identical
between uibase `v2.5.0` (commit `e1b3012`), `v2.5.2`, and the later `2.5.x` /
`2.6` development headers (`IPlugin`, `VersionInfo`, and `PluginSetting` moved
from `src/` to `include/uibase/` with unchanged content). The plugin only uses
those three interfaces, so one Qt 6 build covers MO2 2.5.0 and newer.

These headers are licensed under the GNU Lesser General Public License,
version 3.0 or later (see the header comments and `LICENSE.LGPL-3.0.txt` in
this directory). Mod Organizer is Copyright (C) Sebastian Herbord and the
Mod Organizer contributors.
