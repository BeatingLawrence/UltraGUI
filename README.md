# UltraGUI
This is the UltraGUI graphic library. Based on Qt

#### Development Environment Build

The shared `CMakePresets.json` provides three configure/build preset pairs:

| Preset | Build type | Build target |
| --- | --- | --- |
| `ultragui-debug` | Debug | `UltraGUI` |
| `ultragui-release` | Release | `UltraGUI` |
| `testapp-debug` | Debug | `TestAPP` (also builds its `UltraGUI` dependency) |

Presets require CMake 3.21 or later, Ninja, and Qt 6 Core, Gui, and Widgets.
Each preset uses its own directory under `build/`.

In Qt Creator, select a Qt kit and import the presets when opening the project.
For an already open project, use **Build > Reload CMake Presets**; see the
[Qt Creator presets documentation](https://doc.qt.io/qtcreator/creator-build-settings-cmake-presets.html).

From the command line, configure and build using the same preset name:

```sh
cmake --preset ultragui-debug
cmake --build --preset ultragui-debug
```

Replace `ultragui-debug` with `ultragui-release` or `testapp-debug` as needed.
If Qt is not found automatically, pass `-DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/platform`
when configuring, or set the `CMAKE_PREFIX_PATH` environment variable. Keep
machine-specific overrides in an untracked `CMakeUserPresets.json`.

Animation refresh defaults to a maximum of 60 FPS. Configure
`-DULTRAGUI_MAX_FPS=30` for a lower limit; animation speed is unchanged.
See [performance notes and measured benchmarks](docs/PERFORMANCE.md) for
visibility handling, rendering caches, tests, and reproduction commands.

#### Interactive showcase

TestAPP presents all 17 widgets in five sections: buttons and state, selections,
values and displays, signals, and loading indicators. Every page uses adaptive
C++ layouts and vertical touch scrolling. The same application supports narrow
portrait windows, landscape, tablets, and desktop displays.

See the [showcase guide](docs/SHOWCASE.md) for the controls available on each page
and Android build and validation notes.
