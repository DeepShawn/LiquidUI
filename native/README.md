# Native LiquidUI showcase

Android uses a native `Activity` and `View`. The Apple targets use UIKit and AppKit, Linux uses GTK 3 and Cairo, and Windows uses a Win32 window. Each host supplies its input events, text editor, clipboard and display scale. The C++ renderer draws glass, text and backdrops directly to native pixel surfaces and uses the same spring equation on all five platforms.

The route and preview catalogue follows the Web React showcase. The Code tab displays the C++ for its preview. The shared catalogue has 28 routes and 49 example sources. Web React and Vue run as their own web applications. [React showcase](../site/) · [Vue showcase](../vue/)

## Build

Install CMake 3.22+, a C++20 compiler and Python 3.12. Install the asset tooling from the root of the checkout.

```sh
python -m pip install -r native/tools/requirements.txt
```

On Linux install GTK 3 development headers. On Windows use Visual Studio 2022 or later with the Desktop development with C++ workload. On macOS install Xcode or its command-line tools.

```sh
cmake -S native -B native/build -DCMAKE_BUILD_TYPE=Release -DLIQUIDUI_BUILD_TESTS=ON
cmake --build native/build --config Release
ctest --test-dir native/build -C Release --output-on-failure
```

For iOS, configure a separate Xcode build directory. Open its Xcode project to run on a device using your development team.

```sh
cmake -S native -B native/build/ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_DEPLOYMENT_TARGET=16.4
open native/build/ios/LiquidUI.xcodeproj
```

For Android, install SDK 36, NDK 29.0.14206865, CMake 3.22.1, Gradle 8.13 and JDK 21. Then build the APK.

```sh
cd native/android
gradle :app:assembleDebug
```

[Native CI builds](https://github.com/DeepShawn/LiquidUI/actions/workflows/native.yml) produce the installable packages. The unsigned iOS artifact requires signing for use on a device.

## Compare with Web React

The native test iterates through every route at desktop and phone sizes, checks the closed-form switch spring and drives the native switch and sidebar search. For a recorded comparison frame, pass a route and an output filename to the test runner.

```sh
native/build/liquidui_tests / intro.ppm 1280 850
```

Use the same viewport, theme, backdrop and control state when comparing with a web screenshot. The native renderer follows the React page in these areas:

- **Layout:** line heights are rounded to Chromium's 1/64 px layout unit, and paragraphs follow `text-wrap: pretty`. Table headers follow the collapsed-border box.
- **Glass:** corners follow `corner-shape`, the rim shine is weaker in dark mode, and the backdrop is read only inside the pane's clip. Wallpapers are pixel-snapped and downscaled through mipmaps.
- **Sidebar examples:** the Music, Finder, Messages and Notes windows open and close on the sidebar's own `linear()` curves, 450 ms to open and 330 ms to close. This covers the offcanvas slide and the icon rail. Below 480 px the sidebar lies over the content with a scrim. A row choice, the scrim or Escape closes it.
- **Motion:** press, switch, slider, segmented control, sheet and pop-up motion share the spring and CSS transition timings of the web components.

Refraction inside the lens and blur still differ in detail, as does text rasterization.

Geist font files are distributed under the SIL Open Font License. [Font license](./assets/fonts/OFL.txt) · [Bitmap and font decoders](./third_party/)
