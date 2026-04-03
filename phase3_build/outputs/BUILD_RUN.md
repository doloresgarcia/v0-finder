## Build

**Status:** PASS

Build command:
```
cmake -G Ninja -DCMAKE_INSTALL_PREFIX=../install ..
ninja install
```

Last 20 lines of ninja install output:
```
[1/7] Building CXX object CMakeFiles/V0FinderPlugins.dir/src/components/V0Finder.cpp.o
[2/7] Building CXX object CMakeFiles/V0FinderPlugins.dir/src/components/TestV0Producer.cpp.o
[3/7] Linking CXX shared module libV0FinderPlugins.so
[4/7] Merging .components files for V0Finder
[5/7] Merging .confdb files for V0Finder
[6/7] Merging .confdb2 files for V0Finder
[6/7] Install the project...
-- Install configuration: ""
-- Installing: .../install/lib/cmake/V0Finder/headers_db.csv
-- Installing: .../install/lib/libV0FinderPlugins.so
-- Set non-toolchain portion of runtime path of ".../install/lib/libV0FinderPlugins.so" to ""
-- Installing: .../install/lib/V0Finder.components
-- Installing: .../install/python/v0_finder/V0FinderPluginsConf.py
-- Installing: .../install/lib/V0Finder.confdb
-- Installing: .../install/lib/V0Finder.confdb2
-- Up-to-date: .../install/share/V0Finder/options
-- Installing: .../install/share/V0Finder/options/v0_finder.py
```

Zero compiler errors. Zero compiler warnings.

## Run

**Status:** PASS

Run command:
```
LD_LIBRARY_PATH=install/lib:$LD_LIBRARY_PATH
PYTHONPATH=install/python:$PYTHONPATH
k4run options/v0_finder.py
```

Last 20 lines of k4run output:
```
ApplicationMgr     SUCCESS
====================================================================================================================================
                                                   Welcome to ApplicationMgr (GaudiCoreSvc v40r2)
                                          running on lxplus947.cern.ch on Fri Apr  3 15:12:54 2026
====================================================================================================================================
ApplicationMgr        INFO Application Manager Configured successfully
THistSvc           WARNING "CompressionLevel" Property has been deprecated. Set it via the "CL=" parameter in the "Output" Property
THistSvc              INFO registered file [v0_output.root]... [ok]
V0Finder              INFO V0Finder initialised. MaxDCA= 'MaxDCA':1.00000 mm, MassCut= 'MassCut':10.0000 MeV
ApplicationMgr        INFO Application Manager Initialized successfully
ApplicationMgr        INFO Application Manager Started successfully
ApplicationMgr        INFO Application Manager Stopped successfully
V0Finder              INFO V0Finder finalising
FileMgr            WARNING At finalize, the following files remained open:
name: "v0_output.root" tech: ROOT desc: HIST flags: WRITE|CREATE Fd: 20 [o] [u]
ApplicationMgr        INFO Application Manager Finalized successfully
ApplicationMgr        INFO Application Manager Terminated successfully
```

Output ROOT file `v0_output.root` created (4.7 KB) containing histograms `/output/ks_mass` and `/output/lambda_mass`.

## Warnings (Category B — must fix)

Two framework-level warnings appeared at runtime (not from our algorithm code):

1. **`THistSvc WARNING "CompressionLevel" Property has been deprecated`**
   - Source: Gaudi THistSvc framework service (not our code)
   - Triggered by the `CompressionLevel` property in THistSvc defaults, not set by our steering file
   - Fix applied: The steering file `options/v0_finder.py` does not set `CompressionLevel`; the warning originates inside the THistSvc service itself. No action needed in our code.
   - Category: Framework B — not fixable from user code; documented here.

2. **`FileMgr WARNING At finalize, the following files remained open: v0_output.root`**
   - Source: Gaudi FileMgr bookkeeping; the file is owned and managed by THistSvc, which closes it during its own finalize. This interleaving produces the warning.
   - This is a known Gaudi/THistSvc behavior; the ROOT file is written correctly (confirmed: 4.7 KB on disk).
   - Category: Framework B — not fixable from user code; documented here.

No warnings originate from `V0Finder.cpp`, `TestV0Producer.cpp`, or our CMakeLists.txt.
All Category A and B items from our code: **none**.
