# Building Analysis Situs on macOS (VTK 8.2 / Qt5 / Tcl 8.6)

This guide is for building **Analysis Situs** from source on macOS (Apple Silicon / Intel)
against the **original dependency stack** it was written for: **VTK 8.2**, **Qt5**, and
 **Tcl/Tk 8.6**. The entire process takes about 12 minutes on my environment.

---

## 1. Build Environment

Verified configuration:

- **OS:** macOS Darwin 24.6.0 (Apple Silicon)
- **Compiler:** Apple clang 17 (`arm64-apple-darwin24`)
- **CMake:** 4.1 (≥ 3.5 works). **Note:** CMake ≥ 4.0 removed compatibility with
  `cmake_minimum_required(... < 3.5)`, which VTK 8.2, the OCCT fork, and Mobius all
  still use. Every `cmake` configure below therefore passes
  `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`. On CMake 3.x that flag is harmless, so it is
  safe to leave in.
- **Qt:** 5.15.19 (Homebrew `qt@5`, keg-only)
- **VTK:** 8.2.0 (built from source against Qt5)
- **Tcl/Tk:** 8.6.18 (Homebrew `tcl-tk@8`)
- **OCCT:** Analysis Situs fork v7.6.0 "OpenGeom" (built from source, Draw enabled)
- **Mobius:** built from source against the OCCT fork (required — see §6)

> **Intel Macs:** replace `/opt/homebrew` with `/usr/local` throughout.

Paths used in this guide, adjust root to where you want the sources and builds to go:

```
cd "$HOME"/code # adjust to where you want to install
git clone https://gitlab.com/ssv/AnalysisSitus.git
cd AnalysisSitus
ROOT="$(pwd)"

# The three from-source dependencies (VTK 8.2, the OCCT fork, Mobius) are built
# under $ROOT/deps so they stay out of git (deps/ is in .gitignore).
mkdir -p "$ROOT/deps"
```

## 2. Prerequisites

- Xcode Command Line Tools (`xcode-select --install`)
- [Homebrew](https://brew.sh)

---

## 3. Install Dependencies

```bash
# Qt5 (keg-only) and Tcl/Tk 8.6 (keg-only)
brew install qt@5 tcl-tk@8

# Math, image, threading, font, JSON libraries
brew install eigen freetype freeimage rapidjson tbb

# OpenMP runtime (AppleClang ships none; needed by some asiAlgo sources)
brew install libomp
```

> **Do NOT** `brew install vtk` (that's 9.6/Qt6 — see §4 to build 8.2 instead) or
> `brew install opencascade` (mainline OCCT is API-incompatible — build the fork
> in §5).

Key Homebrew paths to note:

- `qt@5`     → `/opt/homebrew/opt/qt@5`
- `tcl-tk@8` → `/opt/homebrew/opt/tcl-tk@8` (headers under `include/tcl-tk/`,
  libs `libtcl8.6.dylib` / `libtk8.6.dylib`)

Optionally put Qt5's tools on PATH (keg-only, so they're not linked):

```bash
export PATH="/opt/homebrew/opt/qt@5/bin:$PATH"
```

---

## 4. Build VTK 8.2 from Source (with Qt5)

We enable VTK's Qt5 GUI integration (`QVTKOpenGLNativeWidget`, `vtkGUISupportQt`)
that Analysis Situs depends on.

### 4.1 Get the source

```bash
mkdir -p $ROOT/deps/vtk-8.2 && cd $ROOT/deps/vtk-8.2
curl -L -O https://www.vtk.org/files/release/8.2/VTK-8.2.0.tar.gz
tar xzf VTK-8.2.0.tar.gz
```

### 4.2 Apply the macOS source patch

VTK 8.2 predates the current macOS SDK, Apple clang, and Apple Silicon, so several
of its bundled third-party libraries (zlib, libpng, freetype, Eigen) and a couple
of its own sources do not compile as-is. All of the required source fixes are
collected in **`vtk-8.2-macos-build.patch`**, which ships in the Analysis Situs
repository root (`$ROOT/vtk-8.2-macos-build.patch`). It lives at the repo root
(not under `deps/`, which is gitignored), so it is present on a fresh clone.
Apply it to the freshly extracted tree:

```bash
cd $ROOT/deps/vtk-8.2/VTK-8.2.0
patch -p1 < $ROOT/vtk-8.2-macos-build.patch
```

### 4.3 Configure, build, install

```bash
cd $ROOT/deps/vtk-8.2/VTK-8.2.0
mkdir -p build && cd build

cmake .. \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=$ROOT/deps/vtk-8.2/vtk-8.2-install \
  -DBUILD_SHARED_LIBS=ON \
  -DBUILD_TESTING=OFF \
  -DVTK_Group_Qt=ON \
  -DVTK_QT_VERSION=5 \
  -DModule_vtkGUISupportQt=ON \
  -DModule_vtkGUISupportQtOpenGL=ON \
  -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt@5 \
  -DQt5_DIR=/opt/homebrew/opt/qt@5/lib/cmake/Qt5

make -j$(sysctl -n hw.logicalcpu)
make install
```

### 4.4 Add the one header VTK doesn't install

`vtkEventData.h` is used by `asiVisu_DistanceWidget.cpp` but VTK 8.2 marks it as
non-installable (a VR/3D header). Copy it into the install:

```bash
cp $ROOT/deps/vtk-8.2/VTK-8.2.0/Common/Core/vtkEventData.h \
   $ROOT/deps/vtk-8.2/vtk-8.2-install/include/vtk-8.2/
```

### 4.5 Verify

```bash
ls $ROOT/deps/vtk-8.2/vtk-8.2-install/lib | grep -i guisupportqt   # vtkGUISupportQt-8.2
ls $ROOT/deps/vtk-8.2/vtk-8.2-install/include/vtk-8.2/QVTKOpenGLNativeWidget.h
otool -L $ROOT/deps/vtk-8.2/vtk-8.2-install/lib/libvtkGUISupportQt-8.2.dylib | grep -i Qt
# → should reference /opt/homebrew/opt/qt@5/... (Qt5), never Qt6
```

---

## 5. Build the OpenCascade Analysis Situs Fork (Draw enabled)

The fork (v7.6.0 OpenGeom) restores BREP compatibility. We enable the **Draw**
module so that the `cmdTest` plugin (which uses `Draw_Chronometer`) can build.
Draw is linked against the same **Tcl/Tk 8.6** as the rest of the stack — this is
important: a different Tcl would load two Tcl runtimes into one process.

### 5.1 Clone and apply the modern-compiler fix

clang 17 rejects an implicit `unsigned char*` → `const char*` conversion in
`src/StdPrs/StdPrs_BRepFont.cxx`. The one-line fix is collected in
**`occt-fork-macos-build.patch`**, which ships in the Analysis Situs repository
root (`$ROOT/occt-fork-macos-build.patch`, present on a fresh clone). Apply it
to the freshly cloned fork:

```bash
cd $ROOT/deps
git clone https://gitlab.com/ssv/opencascade-analysis-situs.git analysissitus-occt-fork
cd analysissitus-occt-fork

# Fix issue where clang 17 rejects an implicit `unsigned char*` → `const char*` conversion
patch -p1 < $ROOT/occt-fork-macos-build.patch
```

### 5.2 Configure with Draw + Tcl/Tk 8.6

```bash
mkdir -p build && cd build

cmake .. \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_INSTALL_PREFIX=$ROOT/deps/analysissitus-occt-fork/occt-install \
  -DCMAKE_BUILD_TYPE=Release \
  -DUSE_TBB=OFF \
  -DUSE_VTK=OFF \
  -DBUILD_MODULE_Draw=ON \
  -D3RDPARTY_TCL_DIR=/opt/homebrew/opt/tcl-tk@8 \
  -D3RDPARTY_TCL_INCLUDE_DIR=/opt/homebrew/opt/tcl-tk@8/include/tcl-tk \
  -D3RDPARTY_TCL_LIBRARY=/opt/homebrew/opt/tcl-tk@8/lib/libtcl8.6.dylib \
  -D3RDPARTY_TCL_LIBRARY_DIR=/opt/homebrew/opt/tcl-tk@8/lib \
  -D3RDPARTY_TK_DIR=/opt/homebrew/opt/tcl-tk@8 \
  -D3RDPARTY_TK_INCLUDE_DIR=/opt/homebrew/opt/tcl-tk@8/include/tcl-tk \
  -D3RDPARTY_TK_LIBRARY=/opt/homebrew/opt/tcl-tk@8/lib/libtk8.6.dylib \
  -D3RDPARTY_TK_LIBRARY_DIR=/opt/homebrew/opt/tcl-tk@8/lib
```

### 5.3 Build and install

```bash
make -j$(sysctl -n hw.logicalcpu)
make install
```



### 5.4 Verify

```bash
ls $ROOT/deps/analysissitus-occt-fork/occt-install/lib/libTKDraw.dylib
otool -L $ROOT/deps/analysissitus-occt-fork/occt-install/lib/libTKDraw.7.6.0.dylib | grep -i tcl   # libtcl8.6
```

---

## 6. Build Mobius

**Mobius** (`gitlab.com/ssv/Mobius`) is a required dependency: the field-based
`check-thickness` and `check-clearance` commands (the colored wall-thickness /
clearance maps) are built on the Mobius mesh kernel, and Analysis Situs is
configured with `-DUSE_MOBIUS=ON` in §7. Build it before configuring Analysis
Situs.

Mobius needs Eigen and — for the `cascade` module that Analysis Situs uses —
the OCCT fork from §5.

`mobius-macos-build.patch` (in the repo root) fixes an explicit-instantiation
ordering bug in `poly_Mesh.cpp`. The line `template class mobius::poly_Mesh<>;`
sits near the top of the file, *before* the out-of-line definitions of
`poly_Mesh::AreSelfIntersecting(...)`. A C++ explicit instantiation only emits
the member definitions visible at its position, so those methods never land in
`libmobiusPoly` and `cmdMobius` (§7) fails to link. The patch moves the
instantiation to the end of the file, after all member definitions.

This **bug** is present in every upstream Mobius release up to and including
v2026.1 (still unfixed upstream, so the patch is always needed). Applying the
patch is harmless on platforms where `cmdMobius` already linked.

```bash
cd $ROOT/deps
git clone --depth 1 https://gitlab.com/ssv/Mobius.git mobius
cd mobius

patch -p1 < $ROOT/mobius-macos-build.patch

mkdir -p build && cd build

cmake .. \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_BUILD_TYPE=Release \
  -DINSTALL_DIR=$ROOT/deps/mobius/mobius-install \
  -D3RDPARTY_DIR=/opt/homebrew \
  -D3RDPARTY_EIGEN_DIR=/opt/homebrew/include/eigen3 \
  -DUSE_OPENCASCADE=ON \
  -D3RDPARTY_OCCT_DIR=$ROOT/deps/analysissitus-occt-fork/occt-install \
  -D3RDPARTY_OCCT_INCLUDE_DIR=$ROOT/deps/analysissitus-occt-fork/occt-install/include/opencascade \
  -D3RDPARTY_OCCT_LIBRARY_DIR=$ROOT/deps/analysissitus-occt-fork/occt-install/lib \
  -DUSE_TBB=OFF

make -j$(sysctl -n hw.logicalcpu)
make install
```

This produces `mobius/mobius-install/include/mobius/*.h` and
`mobius/mobius-install/lib/libmobius{Core,BSpl,Poly,Geom,Cascade,Nest,TestEngine}.dylib`.

---

## 7. Configure and Build Analysis Situs

All required source/CMake fixes are already applied in the tree (catalogued in §10).

### 7.1 Configure

```bash
cd $ROOT          # the Analysis Situs checkout itself (see §1)
mkdir -p build && cd build

cmake .. \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt@5 \
  -D3RDPARTY_DIR=/opt/homebrew \
  -D3RDPARTY_QT_DIR=/opt/homebrew/opt/qt@5 \
  -D3RDPARTY_OCCT_DIR=$ROOT/deps/analysissitus-occt-fork/occt-install \
  -D3RDPARTY_OCCT_INCLUDE_DIR=$ROOT/deps/analysissitus-occt-fork/occt-install/include/opencascade \
  -D3RDPARTY_OCCT_LIBRARY_DIR=$ROOT/deps/analysissitus-occt-fork/occt-install/lib \
  -D3RDPARTY_OCCT_DLL_DIR=$ROOT/deps/analysissitus-occt-fork/occt-install/lib \
  -D3RDPARTY_vtk_DIR=$ROOT/deps/vtk-8.2/vtk-8.2-install \
  -D3RDPARTY_vtk_INCLUDE_DIR=$ROOT/deps/vtk-8.2/vtk-8.2-install/include/vtk-8.2 \
  -D3RDPARTY_vtk_LIBRARY_DIR=$ROOT/deps/vtk-8.2/vtk-8.2-install/lib \
  -D3RDPARTY_eigen_INCLUDE_DIR=/opt/homebrew/include/eigen3 \
  -D3RDPARTY_tcl_INCLUDE_DIR=/opt/homebrew/opt/tcl-tk@8/include/tcl-tk \
  -D3RDPARTY_tcl_LIBRARY_DIR=/opt/homebrew/opt/tcl-tk@8/lib \
  -D3RDPARTY_freetype_INCLUDE_DIR=/opt/homebrew/include/freetype2 \
  -D3RDPARTY_freetype_LIBRARY_DIR=/opt/homebrew/lib \
  -D3RDPARTY_freeimage_INCLUDE_DIR=/opt/homebrew/include \
  -D3RDPARTY_freeimage_LIBRARY_DIR=/opt/homebrew/lib \
  -DUSE_THREADING=ON \
  -D3RDPARTY_tbb_INCLUDE_DIR=/opt/homebrew/include/tbb \
  -D3RDPARTY_tbb_LIBRARY_DIR=/opt/homebrew/lib \
  -DUSE_MOBIUS=ON \
  -D3RDPARTY_mobius_DIR=$ROOT/deps/mobius/mobius-install \
  -D3RDPARTY_mobius_INCLUDE_DIR=$ROOT/deps/mobius/mobius-install/include \
  -D3RDPARTY_mobius_LIBRARY_DIR=$ROOT/deps/mobius/mobius-install/lib \
  -D3RDPARTY_mobius_DLL_DIR=$ROOT/deps/mobius/mobius-install/lib \
  -DINSTALL_DIR=$ROOT/install
```


### 7.2 Build

```bash
make -j$(sysctl -n hw.logicalcpu)
```

This builds the GUI (`asiExe`), the server (`asiExeServer`), and all eight Tcl
command plugins: `cmdMisc`, `cmdEngine`, `cmdRE`, `cmdDDF`, `cmdAsm`, `cmdSmm`,
`cmdTest`, `cmdMobius`. The `cmd*` plugins are produced as
`libcmd*.dylib` under `build/lin64/UnixMakefiles/lib/` (the executables go in
`bin/`).

### 7.3 Install (optional)

```bash
make install
```

---

## 8. Run Analysis Situs

The executable lands in `build/lin64/UnixMakefiles/bin/` (the directory name is
historical; it's the correct path on macOS too).

Use a launch script that sets the runtime library paths:

```bash
cat > $ROOT/build/launch_analysis_situs.sh << EOF
#!/bin/bash
export DYLD_LIBRARY_PATH=$ROOT/deps/analysissitus-occt-fork/occt-install/lib:$ROOT/deps/vtk-8.2/vtk-8.2-install/lib:$ROOT/deps/mobius/mobius-install/lib:/opt/homebrew/opt/qt@5/lib:/opt/homebrew/opt/tcl-tk@8/lib:/opt/homebrew/lib:\$DYLD_LIBRARY_PATH
# Tcl command/test scripts (without ASI_TCL_SCRIPTS the console logs
# "failed to source 'StandardCommands.tcl' / 'TestCommands.tcl'"):
export ASI_TCL_SCRIPTS=$ROOT/scripts/tcl
export ASI_TEST_SCRIPTS=$ROOT/scripts
export ASI_TEST_DATA=$ROOT/data
export ASI_TEST_CASES=$ROOT/tests
export ASI_TEST_DUMPING=/tmp/asi_test_dump
mkdir -p "\$ASI_TEST_DUMPING"
$ROOT/build/lin64/UnixMakefiles/bin/asiExe
EOF
chmod +x $ROOT/build/launch_analysis_situs.sh
$ROOT/build/launch_analysis_situs.sh
```

A clean startup shows no `cannot load` errors and the in-app Tcl console reports
`[INFO] Loaded cmd<...> commands.` for all command modules. The
`$ROOT/deps/mobius/mobius-install/lib` entry is required, or `asiExe` won't find
`libmobius*` at runtime. `ASI_TCL_SCRIPTS` must point at `$ROOT/scripts/tcl`
(where `StandardCommands.tcl` / `TestCommands.tcl` live), or the console reports
`failed to source` for those scripts.

> **`$ROOT` layout note.** In §1 `$ROOT` is the Analysis Situs checkout itself
> (`.../AnalysisSitus`), and the dependencies (`vtk-8.2/`, `analysissitus-occt-fork/`,
> `mobius/`) are built in sibling subdirectories under it. The build tree is
> therefore `$ROOT/build` (not `$ROOT/AnalysisSitus/build`).

---

## 9. Running the Test Suite

Analysis Situs ships a C++ unit/integration test runner, **`asiTest`** (feature
recognition, AAG, Active Data, assemblies, modeling). Upstream it is gated to
Windows/MSVC; this tree also builds it on macOS (`CMakeLists.txt` adds
`src/asiTest` under `elseif (APPLE)`), so it is produced automatically by the
`make` in §7.2 at `build/lin64/UnixMakefiles/bin/asiTest`.

### 9.1 Run

`asiTest` needs a few environment variables (test data, scripts, a writable dump
directory) plus the usual runtime library paths:

```bash
cd $ROOT/build

export DYLD_LIBRARY_PATH=$ROOT/deps/analysissitus-occt-fork/occt-install/lib:$ROOT/deps/vtk-8.2/vtk-8.2-install/lib:$ROOT/deps/mobius/mobius-install/lib:/opt/homebrew/opt/qt@5/lib:/opt/homebrew/opt/tcl-tk@8/lib:/opt/homebrew/lib:$DYLD_LIBRARY_PATH

export ASI_TEST_SCRIPTS=$ROOT/scripts
export ASI_TCL_SCRIPTS=$ROOT/scripts/tcl
export ASI_TEST_DATA=$ROOT/data
export ASI_TEST_CASES=$ROOT/tests
export ASI_TEST_DUMPING=/tmp/asi_test_dump
mkdir -p "$ASI_TEST_DUMPING"

./lin64/UnixMakefiles/bin/asiTest
```

An HTML report is written to `"$ASI_TEST_DUMPING"/ut_<id>/report.html`.

> The separate **Tcl test grids** under `tests/` (driven through the interpreter
> via the `test-*` commands registered by `cmdTest`) are a different layer and are
> not exercised by `asiTest`.

### 9.2 Note: AAG reference (`testJSON02.json`) and cross-platform tolerance

`asiTest_AAG[11]` (`testJSON02`, on `ANC101.brep`) compares the full AAG JSON dump
against `data/public/reference/aag/testJSON02.json`. It passes on macOS as well
thanks to the tolerant comparator (`CompareJSONApprox`, described below).

Comparing this build's output against the original Windows reference, only 7 of
~600 lines differ, and all are numerically benign:

- **5 flat edges** reported as `"smooth", 180` vs `"smooth", -180` — the same
  flat dihedral angle with opposite sign convention. Handled by `CompareJSONApprox`,
  which compares numbers as degrees modulo 360, so `+180 == -180`.
- **2 edges** differing only in the last digit (e.g. `-90.000000000000043` vs
  `-90.000000000000014`) — ordinary floating-point round-off, absorbed by the
  `1e-6` relative tolerance.

Why these differ at all: the dihedral angle is derived from surface normals via
iterative point inversion (`ShapeAnalysis_Surface::ValueOfUV`) and transcendental
surface evaluation, so results agree only to ~12–15 significant digits across
compilers / C math libraries; near tangency (`acos` close to ±1) that round-off is
amplified, and the convex/concave sign of a perfectly flat edge is arbitrary. The
`RecognizeBlends` and `AAG` JSON checks therefore use `CompareJSONApprox`, which
applies a relative numeric tolerance and compares angles modulo 360.

> If you ever do need to regenerate references on a given platform, flip
> `#undef FILE_DEBUG_GENREF` to `#define` at the top of `asiTest_AAG.cpp` (or
> `asiTest_RecognizeBlends.cpp`), run the suite once (it rewrites the refs under
> `$ASI_TEST_DATA` and reports failure), then revert the macro and rebuild.

---

## 10. Applied Fixes (Reference)

These are already in the source tree. They are macOS/clang portability fixes —
**not** version migrations — so they are safe on Windows/Linux (each is either a
macOS-only branch, a purely additive include, or a strict bug fix).

### 10.1 CMake / platform

- `cmake/asitus_Qt.cmake`, `src/asiVisu/CMakeLists.txt`: Qt `X11Extras` lookup
  guarded `if (NOT WIN32)` → `if (UNIX AND NOT APPLE)` (macOS has no X11Extras).
- `src/asiVisu/CMakeLists.txt`: added `${3RDPARTY_freetype_INCLUDE_DIR}` to the
  include dirs (VTK's `vtk_freetype.h` needs `ft2build.h`).
- `cmake/asitus_Eigen.cmake`: honors `3RDPARTY_eigen_INCLUDE_DIR`, falls back to
  `find_package(Eigen3)`; also fixed a missing `${}` in `include_directories`.
- `CMakeLists.txt`: added an `elseif (APPLE)` compiler branch that enables
  Homebrew `libomp` (`-Xpreprocessor -fopenmp`, include/lib dirs, `link_libraries(omp)`),
  since AppleClang ships no OpenMP. (`cmake_minimum_required` is already ≥ 3.5.)

### 10.2 macOS / clang portability (asiAlgo)

- `auxiliary/asiAlgo_Utils.cpp`: the `fopen_s` fallback macro guard
  `#ifdef __unix` → `#if defined(__unix) || defined(__APPLE__)` (AppleClang does
  not define `__unix`).
- `gcs/asiAlgo_Gcs.cpp`, `gcs/asiAlgo_GcsSubSystem.cpp`: added `#include <cassert>`
  (libc++ doesn't leak `assert` transitively like MSVC's STL / libstdc++).

### 10.3 macOS-specific (asiUI / asiTcl)

- `src/asiUI/salome/Qtx.cxx`: X11/GLX block guard `#ifndef WIN32` →
  `#if !defined(WIN32) && !defined(__APPLE__)`.
- `src/asiTcl/asiTcl_Plugin.cpp`: plugin extension uses `.dylib` on Apple
  (`#ifdef __APPLE__`), `.so` elsewhere, `.dll` on Windows.

### 10.4 clang correctness (asiUI)

- `src/asiUI/datum/asiUI_DatumFormat.cpp`: passing a `QString` through a C varargs
  `printf`/`asprintf` is undefined behavior that clang rejects (MSVC only warned,
  C4840). Now passes `theValue.toUtf8().constData()`; the now-redundant
  `#pragma warning` lines were removed and an adjacent dangling-`c_str()` (use of
  a destroyed `std::string` temporary) was fixed via a held `QByteArray`.

### 10.5 cmdTest / OCCT Draw

- `src/cmdTest/CMakeLists.txt`: links `TKDraw` explicitly (the upstream file links
  no OCCT libs, which doesn't resolve `Draw_Chronometer` on macOS's strict linker).
  Cross-platform: `.lib` on Windows, `.dylib`/`.so` elsewhere.
- Requires the OCCT fork built with `-DBUILD_MODULE_Draw=ON` (§5).

### 10.6 VTK 8.2

Unlike the other VTK changes, VTK is downloaded fresh from the tarball, so these
fixes are **not** already in the tree — they are applied via
`vtk-8.2-macos-build.patch` in §4.2. The patch collects:

- `Rendering/Qt/vtkQtStringToImage.cxx`, `Rendering/Qt/vtkQtLabelRenderStrategy.cxx`:
  added `#include <QPainterPath>` (Qt 5.13+ no longer pulls it in via `<QPainter>`).
- `ThirdParty/zlib/vtkzlib/zutil.h`: don't redefine `fdopen` to `NULL` on Apple.
- `ThirdParty/png/vtkpng/pngpriv.h`: disable ARM NEON on Apple and use `<math.h>`
  instead of the classic-Mac `<fp.h>`.
- `ThirdParty/freetype/vtkfreetype/builds/unix/ftconfig.in`: force
  `DARWIN_NO_CARBON` (the Carbon ATS font APIs in `ftmac.c` were removed).
  This is the **template** file (not `include/freetype/config/ftconfig.h`): on
  Unix/macOS VTK's `vtkfreetype/CMakeLists.txt` runs `CONFIGURE_FILE(builds/unix/ftconfig.in
  → <build>/include/freetype/config/ftconfig.h)` and then *excludes* the source
  `include/.../ftconfig.h` from the include path, so only the generated copy is
  ever compiled or installed. Patching `ftconfig.in` makes the fix take effect at
  configure time and survive a re-configure; without `DARWIN_NO_CARBON` the
  generated header defines `FT_MACINTOSH` on modern macOS, which pulls the removed
  `ATSFontGetFileReference` / `ATSFontFindFromName` Carbon APIs into `ftmac.c`.
- `ThirdParty/eigen/vtkeigen/eigen/src/Core/Transpositions.h`: upstream Eigen fix
  (`trt.derived()` → `trt`).
- `Utilities/octree/octree_node.cxx`: typo fix (`_M_chilren` → `_M_children`).

The one VTK step *not* in the patch (because it isn't a source edit):

- `vtkEventData.h` copied into the VTK install (§4.4).

### 10.7 Mobius

- `src/asiAlgo/re/asiAlgo_InterpolateSurfMesh.h`: `t_gridNode::operator<` made
  `const` (libc++'s `std::sort` compares `const` elements; MSVC was lax).
- `CMakeLists.txt` (Apple branch): link `libtbb` explicitly when `USE_THREADING`
  (clang has no MSVC auto-link pragma, so the TBB parallel code is otherwise unresolved once the Mobius paths pull it in).

---

## 11. References

- [Analysis Situs (GitLab)](https://gitlab.com/ssv/AnalysisSitus)
- [OpenCascade Analysis Situs fork (GitLab)](https://gitlab.com/ssv/opencascade-analysis-situs)
- [Mobius (GitLab)](https://gitlab.com/ssv/Mobius)
- [Analysis Situs documentation](http://analysissitus.org/)
- [VTK 8.2 release](https://www.vtk.org/files/release/8.2/)
- [OpenGeom — the OpenCascade fork (docs)](https://opengeom.org/)
