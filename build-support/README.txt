Cross-build reference for this preview

The root source directory is prepared for the normal upstream CMake flow.
These additional scripts record the separate Linux cross-compilation setup.
Run them from a fresh build-support working directory on a Debian toolchain.
No toolchain binaries are included here.

1. Install CMake, Ninja, Python, pefile and MinGW-w64 x86_64 GCC 14
   (POSIX threads, UCRT support). Place the compiler and windres on PATH.
2. Provide host Qt 6.8.2 tools in dep/usr/lib/qt6/{libexec,bin} with their
   libraries in dep/usr/lib/x86_64-linux-gnu. The moc wrapper uses a Qt 6.11.2
   host moc in a parallel host/dep/usr tree with a compatible Qt 6.12 output
   revision. Check the paths in env, moc and the supplied cross CMake file
   if using a different installation. Use a moc compatible with target Qt.
3. Extract the MSYS2 packages listed in Build-packages.txt into win/ so
   win/ucrt64 contains bin, lib, include and share. Verify package digests.
4. From this directory, prepare a disposable copy for the wrapper.

    mkdir native
    cp -R ../src ../cmake native/
    cp CMakeLists.txt native/
    cp native/src/base/version.h.in native/src/base/version.h
    sed -i '1{/^find_package(Qt6 /d;}' native/src/gui/CMakeLists.txt
    chmod +x moc
    bash cross
    bash rebuildw
    mkdir -p portable/profile

The wrapper defines the Qt targets directly, so it removes the redundant
find_package line only in the disposable copy. Its libtorrent version
selector picks the 2.x code path. The target headers and DLL are 2.1.3.
The output in portable/ is assembled by petest.py and checked by verify.py.
Recheck the Qt plugin paths and supply documentation, source and dependency
licenses when distributing a build. To recheck the Windows archive by itself,
rename its extracted top-level directory portable and run python verify.py
in its parent directory. probe.cpp belongs only to the offscreen Linux test
build and is excluded from the Windows target.

Offscreen integration test

The Linux-only branch of the wrapper links probe.cpp and exits on its own.
Use that dedicated executable in a test environment with no external network.
Do not link the probe into production or point it at an existing profile.
Once Qt plugins, library paths and the test executable are available, run

    bash smoke-preview.sh /absolute/path/to/the/linux/probe/qbittorrent

The script creates temporary local fixture files and isolated profiles.
It exercises a local recheck and profile restart for each appearance and
prints the directory containing offscreen captures. No fixtures or saved
profiles are present in the Windows preview.
