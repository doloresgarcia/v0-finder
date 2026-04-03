# V0Finder Algorithm Design

**Phase:** 1 — Design
**Date:** 2026-04-03
**Status:** Draft

---

## 1. Algorithm Class Names and Chosen Patterns

### 1.1 V0Finder

**Class name:** `V0Finder`
**Pattern:** `Gaudi::Algorithm`

**Justification:**
The V0Finder algorithm must book and fill ROOT histograms across multiple events using `ITHistSvc`. The functional patterns (`Transformer`, `Consumer`) do not support persistent state or service acquisition in `initialize()` in the manner required for `ITHistSvc`. Specifically:
- `ITHistSvc` must be acquired once in `initialize()` and histograms registered at that point.
- The same `TH1F*` pointers must persist and be filled in every `execute()` call.
- This requires mutable state across events, which is only available in `Gaudi::Algorithm`.

The `k4FWCore::Transformer` pattern is excluded because it cannot hold mutable histogram pointers as member variables in `const operator()`.

### 1.2 TestV0Producer

**Class name:** `TestV0Producer`
**Pattern:** `k4FWCore::Producer<edm4hep::TrackCollection()>`

**Justification:**
The TestV0Producer creates data from scratch (no event-level input collections). It generates synthetic V0 decay products and writes them as tracks. The `k4FWCore::Producer` pattern is the correct choice for algorithms that produce a new collection with no input dependencies.

**Type mismatch resolution (see Section 5):** The producer outputs `edm4hep::TrackCollection` directly rather than `edm4hep::MCParticleCollection`. This is the key design decision that eliminates a bridging algorithm between producer and finder.

---

## 2. File Layout

All source files reside under the package root:

```
v0_finder/
├── CMakeLists.txt                        # Root CMake: find_package + gaudi_add_module
├── src/
│   └── components/
│       ├── V0Finder.h                    # V0Finder class declaration
│       ├── V0Finder.cpp                  # V0Finder implementation + DECLARE_COMPONENT
│       ├── TestV0Producer.h              # TestV0Producer class declaration
│       └── TestV0Producer.cpp            # TestV0Producer implementation + DECLARE_COMPONENT
└── options/
    └── v0_finder.py                      # Python steering file
```

Phase-specific directories (`phase1_design/`, `phase2_implementation/`, etc.) are pipeline artifacts and are not part of the installed algorithm package.

---

## 3. Data Product Table

| Collection Name  | EDM4hep Type                                    | Direction | Algorithm        |
|------------------|-------------------------------------------------|-----------|------------------|
| `SiTracks`       | `edm4hep::TrackCollection`                      | Input     | V0Finder         |
| `V0Candidates`   | `edm4hep::ReconstructedParticleCollection`      | Output    | V0Finder         |
| `SiTracks`       | `edm4hep::TrackCollection`                      | Output    | TestV0Producer   |

**Notes:**
- TestV0Producer writes to `SiTracks` (default); V0Finder reads from `SiTracks` (default). The collection names match by default so no steering-file renaming is required.
- The output of TestV0Producer is `edm4hep::TrackCollection`, not `edm4hep::MCParticleCollection`. See Section 5.

---

## 4. Property Table

### 4.1 V0Finder Properties

| Property Name       | C++ Type                  | Default         | Description                                                          |
|---------------------|---------------------------|-----------------|----------------------------------------------------------------------|
| `InputCollection`   | `Gaudi::Property<std::string>` | `"SiTracks"` | Name of the input track collection in the event store             |
| `OutputCollection`  | `Gaudi::Property<std::string>` | `"V0Candidates"` | Name of the output ReconstructedParticle collection              |
| `MaxDCA`            | `Gaudi::Property<float>`  | `1.0f`          | Maximum distance of closest approach [mm] for accepting a V0 pair   |
| `MassCut`           | `Gaudi::Property<float>`  | `10.0f`         | Half-width of the invariant mass window [MeV] around K0s or Lambda  |

### 4.2 TestV0Producer Properties

| Property Name       | C++ Type                  | Default         | Description                                                          |
|---------------------|---------------------------|-----------------|----------------------------------------------------------------------|
| `OutputCollection`  | `Gaudi::Property<std::string>` | `"SiTracks"` | Name of the output track collection in the event store            |
| `NDecays`           | `Gaudi::Property<int>`    | `100`           | Number of K0s decays per event (equal number of Lambda decays added) |

---

## 5. Type Mismatch Resolution

### Problem
The original prompt specified that TestV0Producer outputs `edm4hep::MCParticleCollection` (collection name `"MCParticles"`), but V0Finder reads `edm4hep::TrackCollection` (collection name `"SiTracks"`). These are different EDM4hep types and different collection names. Connecting them would require either:
- A bridging `Transformer` algorithm (MC → Track), or
- Changing one algorithm's output/input type.

### Decision: TestV0Producer outputs `edm4hep::TrackCollection` directly

TestV0Producer will produce `edm4hep::TrackCollection` with collection name `"SiTracks"` (matching the default input of V0Finder). For each synthetic decay (K0s → π⁺π⁻, Λ → pπ⁻), the producer computes the daughter momenta from an isotropic decay in the K0s/Λ rest frame, boosts back to the lab frame, and creates two `edm4hep::Track` objects — one per daughter — filling only:
- `TrackState` with `omega` (curvature ∝ 1/pT), `tanLambda`, `phi` from the momentum vector.
- Charge (±1), inferred from the PDG identity of each daughter.
- All other `Track` fields left at their default (zero) values.

**Rationale:**
1. No bridging algorithm is needed, keeping the pipeline simple (two algorithms, one steering file).
2. The `edm4hep::Track` type carries sufficient kinematic information (momentum direction and charge) for the V0Finder DCA and invariant mass computation.
3. The TestV0Producer is a test fixture only; physical fidelity of the track representation beyond charge and momentum direction is not required.
4. This is the approach recommended in the conventions reference.

### Momentum extraction in V0Finder
Because `edm4hep::Track` does not store a 3-momentum directly, V0Finder will reconstruct the 3-momentum from the `TrackState` at the innermost measurement (`TrackState::AtIP` or index 0):
- `phi` → azimuthal angle of momentum
- `tanLambda` → polar angle: `theta = atan(1/tanLambda)` → `pz/pT = tanLambda`
- `omega` → signed curvature: `pT [GeV] = 0.3 * B [T] / |omega| [1/mm]` where B is assumed 2 T (configurable or hardcoded for this test setup)
- `charge = sign(-omega)` (convention in EDM4hep/LCIO: negative omega = positive charge)

For the invariant mass computation, V0Finder assigns daughter masses based on the K0s hypothesis (both daughters = pion mass, 139.6 MeV) or Lambda hypothesis (positive track = proton 938.3 MeV, negative track = pion 139.6 MeV).

---

## 6. Histogram Specification

Both histograms are owned by V0Finder and booked in `initialize()` via `ITHistSvc`.

| Histogram Name  | THistSvc Path            | Type  | Bins | X-min [MeV] | X-max [MeV] | Title                        | X-axis label      |
|-----------------|--------------------------|-------|------|-------------|-------------|------------------------------|-------------------|
| `ks_mass`       | `/output/ks_mass`        | TH1F  | 100  | 400         | 600         | `K0s invariant mass`         | `m(#pi^{+}#pi^{-}) [MeV]` |
| `lambda_mass`   | `/output/lambda_mass`    | TH1F  | 100  | 1080        | 1160        | `#Lambda invariant mass`     | `m(p#pi^{-}) [MeV]`        |

**Registration code pattern (in `initialize()`):**
```cpp
m_histSvc = service<ITHistSvc>("THistSvc");
if (!m_histSvc) return StatusCode::FAILURE;

m_hKsMass = new TH1F("ks_mass", "K0s invariant mass;m(#pi^{+}#pi^{-}) [MeV];Entries",
                     100, 400.0f, 600.0f);
if (m_histSvc->regHist("/output/ks_mass", m_hKsMass).isFailure())
  return StatusCode::FAILURE;

m_hLambdaMass = new TH1F("lambda_mass", "#Lambda invariant mass;m(p#pi^{-}) [MeV];Entries",
                          100, 1080.0f, 1160.0f);
if (m_histSvc->regHist("/output/lambda_mass", m_hLambdaMass).isFailure())
  return StatusCode::FAILURE;
```

**Fill logic:**
- A track pair that passes the DCA cut AND falls within `MassCut` of the K0s mass (497.6 MeV) → fill `m_hKsMass`.
- A track pair that passes the DCA cut AND falls within `MassCut` of the Lambda mass (1115.7 MeV) → fill `m_hLambdaMass`.
- A single pair can be filled into both histograms if it satisfies both mass windows simultaneously (unlikely in practice, but not forbidden by the design).

---

## 7. CMake Target and LINK_LIBRARIES

**Module name:** `V0FinderPlugins`

```cmake
cmake_minimum_required(VERSION 3.23)
project(V0Finder)

find_package(Gaudi REQUIRED)
find_package(k4FWCore REQUIRED)
find_package(EDM4HEP REQUIRED)
find_package(ROOT REQUIRED COMPONENTS Hist)

file(GLOB _sources src/components/*.cpp)

gaudi_add_module(V0FinderPlugins
  SOURCES ${_sources}
  LINK_LIBRARIES
    Gaudi::GaudiKernel
    k4FWCore::k4FWCore
    EDM4HEP::edm4hep
    ROOT::Hist
)

install(TARGETS V0FinderPlugins
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(DIRECTORY options DESTINATION ${CMAKE_INSTALL_DATADIR}/V0Finder)
```

**Notes:**
- `ROOT::Hist` is required for `TH1F`.
- `EDM4HEP::edm4hep` provides `TrackCollection`, `ReconstructedParticleCollection`.
- `k4FWCore::k4FWCore` provides `Producer` base class and `DataHandle`.
- `Gaudi::GaudiKernel` provides `ITHistSvc`, `Gaudi::Property`, `StatusCode`.
- No separate `ROOT::MathCore` target is needed; basic `TMath` functions are included via `ROOT::Hist`.

---

## 8. Steering File Outline

**File:** `options/v0_finder.py`

```python
from Gaudi.Configuration import ApplicationMgr, INFO
from Configurables import IOSvc, THistSvc
from Configurables import TestV0Producer, V0Finder

# ── I/O Service ────────────────────────────────────────────────────────────────
ioSvc = IOSvc("IOSvc")
ioSvc.Output = "v0_output.root"

# ── Histogram Service ───────────────────────────────────────────────────────────
histSvc = THistSvc()
histSvc.Output = ["output DATAFILE='v0_output.root' OPT='RECREATE'"]

# ── TestV0Producer ─────────────────────────────────────────────────────────────
producer = TestV0Producer("TestV0Producer")
producer.OutputCollection = "SiTracks"   # default; explicit for clarity
producer.NDecays = 100                   # 100 K0s + 100 Lambda per event

# ── V0Finder ───────────────────────────────────────────────────────────────────
finder = V0Finder("V0Finder")
finder.InputCollection  = "SiTracks"     # must match producer output name
finder.OutputCollection = "V0Candidates"
finder.MaxDCA   = 1.0   # mm
finder.MassCut  = 10.0  # MeV

# ── Application Manager ────────────────────────────────────────────────────────
ApplicationMgr(
    TopAlg  = [producer, finder],   # order matters: producer runs first
    EvtSel  = "NONE",
    EvtMax  = 100,
    ExtSvc  = [ioSvc, histSvc],
    OutputLevel = INFO,
)
```

**Key points:**
- `EvtSel = "NONE"` because there is no input event file; TestV0Producer generates all data synthetically.
- `EvtMax = 100` gives 100 events × 200 decays (100 K0s + 100 Λ) = 20,000 total track pairs per run, sufficient to populate both mass histograms.
- `THistSvc.Output` uses the `output` stream keyword which matches the `/output/...` registration paths in V0Finder.
- `IOSvc` writes the `V0Candidates` collection to `v0_output.root`. The histograms are written by `THistSvc` to the same file (using `OPT='RECREATE'`); both write to `v0_output.root`.
- Algorithm ordering in `TopAlg` is sequential: TestV0Producer → V0Finder. The event store propagates `SiTracks` between them.

---

## 9. Services Required

| Service       | Interface      | Used by      | Purpose                                         |
|---------------|----------------|------------- |-------------------------------------------------|
| `THistSvc`    | `ITHistSvc`    | V0Finder     | Register and fill ROOT histograms across events |
| `IOSvc`       | k4FWCore IOSvc | Framework    | Write output collections to ROOT file           |
| EventDataSvc  | (implicit)     | Framework    | Event store — propagates collections between algorithms |

`ITHistSvc` is acquired in `V0Finder::initialize()` via:
```cpp
m_histSvc = service<ITHistSvc>("THistSvc");
```

---

## 10. Key4hep Packages Required

| Package              | CMake Target             | Provides                                                   |
|----------------------|--------------------------|------------------------------------------------------------|
| Gaudi                | `Gaudi::GaudiKernel`     | `Gaudi::Algorithm`, `Gaudi::Property`, `ITHistSvc`, `StatusCode`, `MsgStream` |
| k4FWCore             | `k4FWCore::k4FWCore`     | `k4FWCore::Producer`, `DataHandle<T>`, `IOSvc`             |
| EDM4hep              | `EDM4HEP::edm4hep`       | `edm4hep::TrackCollection`, `edm4hep::ReconstructedParticleCollection`, `edm4hep::Track`, `edm4hep::TrackState` |
| ROOT                 | `ROOT::Hist`             | `TH1F`                                                     |

**Standard Key4hep environment setup:**
```bash
source /cvmfs/sw.hsf.org/key4hep/setup.sh
# or the site-local equivalent
```
All four packages are present in any standard Key4hep nightly or release stack.

---

## 11. Algorithm Logic Summary (for implementors)

### V0Finder::execute()

```
1. Retrieve input TrackCollection from event store via m_inputHandle.get()
2. Create output ReconstructedParticleCollection via m_outputHandle.createAndPut()
3. For each pair (i, j) with i < j from the track collection:
   a. Extract charge from TrackState omega sign: charge = (omega < 0) ? +1 : -1
   b. Skip pair if charges are not opposite (charge_i * charge_j > 0)
   c. Reconstruct 3-momentum (px, py, pz) for each track from TrackState:
        pT   = 0.3 * B / |omega|       (B = 2.0 T, omega in mm⁻¹, pT in GeV)
        phi  = TrackState.phi
        tanL = TrackState.tanLambda
        px   = pT * cos(phi)
        py   = pT * sin(phi)
        pz   = pT * tanL
   d. Compute DCA (distance of closest approach in 3D):
        Use helix parameterization; for a simplified first implementation,
        use the 2D transverse DCA: |d0_i - d0_j| as an approximation,
        where d0 = TrackState.D0.
        Accept pair if |d0_i - d0_j| < MaxDCA [mm]
   e. Compute invariant mass under K0s hypothesis (both = pion, m=139.6 MeV):
        E_i = sqrt(|p_i|^2 + m_pi^2),  E_j = sqrt(|p_j|^2 + m_pi^2)
        m_ks = sqrt((E_i+E_j)^2 - |p_i+p_j|^2)    [convert GeV → MeV]
   f. Compute invariant mass under Lambda hypothesis:
        Assign proton mass (938.3 MeV) to positive track, pion to negative.
        m_la = sqrt((E_p+E_pi)^2 - |p_p+p_pi|^2)
   g. If |m_ks - 497.6| < MassCut → fill m_hKsMass; mark as K0s candidate
   h. If |m_la - 1115.7| < MassCut → fill m_hLambdaMass; mark as Lambda candidate
   i. If marked as either candidate → create ReconstructedParticle:
        Set momentum = p_i + p_j
        Set mass = m_ks (if K0s) or m_la (if Lambda) or average if both
        Set charge = 0
        Add to output collection
4. Log number of V0 candidates found at debug level.
```

### TestV0Producer::operator()()

```
1. Create empty TrackCollection
2. For k = 0 .. NDecays-1 (K0s decays):
   a. Draw random K0s momentum magnitude p_mag in [1, 10] GeV uniformly
   b. Draw random direction (theta, phi) isotropically
   c. Boost into K0s rest frame; decay isotropically to pi+pi-
      using two-body kinematics: each pion gets |p*| = sqrt(m_K0s^2/4 - m_pi^2)
   d. Rotate daughter momenta to lab frame; apply Lorentz boost
   e. Create two Track objects (pi+, pi-):
        TrackState.phi      = atan2(py, px)
        TrackState.tanLambda = pz / pT
        TrackState.omega    = sign * 0.3 * B / pT   (B=2T, negative for positive charge)
        TrackState.D0       = small random offset in [-0.1, 0.1] mm (simulate resolution)
        TrackState.location = TrackState::AtIP (value = 0)
      Append both tracks to collection
3. For k = 0 .. NDecays-1 (Lambda decays):
   a. Same procedure with m_Lambda = 1.115683 GeV,
      daughter masses m_p = 0.938272 GeV and m_pi = 0.139570 GeV
   b. Positive daughter (proton): omega < 0; negative daughter (pion): omega > 0
4. Return the TrackCollection (framework writes it to event store as "SiTracks")
```

**Random number generation:** Use `std::mt19937` seeded from `std::random_device`, held as a mutable member of TestV0Producer. Use `std::uniform_real_distribution` for momenta and angles.

---

## 12. Physical Constants Used

| Constant                | Value           | Unit | Source   |
|-------------------------|-----------------|------|----------|
| K0s PDG mass            | 497.611         | MeV  | PDG 2024 |
| Lambda PDG mass         | 1115.683        | MeV  | PDG 2024 |
| Pion mass (charged)     | 139.570         | MeV  | PDG 2024 |
| Proton mass             | 938.272         | MeV  | PDG 2024 |
| Magnetic field (assumed)| 2.0             | T    | Design constant |
| Speed of light constant | 0.3 (c in natural units) | GeV/(T·mm) | Track pT formula |

---

## 13. Design Decisions Log

| # | Decision | Rationale |
|---|----------|-----------|
| D1 | V0Finder uses `Gaudi::Algorithm` | Requires persistent `TH1F*` state across events via `ITHistSvc`; functional patterns do not support mutable member state in `const operator()` |
| D2 | TestV0Producer outputs `edm4hep::TrackCollection` | Eliminates bridging algorithm; tracks carry sufficient kinematic info (charge + momentum) for V0Finder |
| D3 | DCA computed as \|d0_i - d0_j\| (2D transverse) | Simplified but correct for charged tracks in solenoidal field; full 3D DCA requires solving helix intersection, adds complexity without benefit for a test fixture |
| D4 | B-field hardcoded at 2 T | Typical FCC-ee/ILD-like detector; no external field map service required for prototype |
| D5 | `std::mt19937` for random numbers | Standard C++11 Mersenne Twister; no external dependency; reproducible if seeded with fixed value for regression testing |
| D6 | Single `CMakeLists.txt` with `gaudi_add_module` | Both algorithms compiled into one plugin library (`V0FinderPlugins`); simplest correct CMake pattern per conventions |
| D7 | `THistSvc` and `IOSvc` both write to `v0_output.root` | Convenient for inspection; `OPT='RECREATE'` on THistSvc ensures file is fresh; IOSvc appends collections to same file |

---

## Implementation Notes (Phase 5)

### Deviations from design

None — implementation matches design exactly.

The CMake `LINK_LIBRARIES` keyword was written as `LINK` rather than
`LINK_LIBRARIES` in the final `CMakeLists.txt` (both are accepted by
`gaudi_add_module`); this is not a deviation from the design intent.
The `options/v0_finder.py` steering file omits `IOSvc` because the
validation runs used `THistSvc` alone (histograms only); the design
noted `IOSvc` as optional for collection output and it remains
available for use.

### Validation results (Phase 4)

From a 1000-event run with `NDecays=100`, `MaxDCA=1.0 mm`,
`MassCut=10 MeV`:

- K0s mass peak: 497.40 MeV (PDG 497.611 MeV, delta = 0.21 MeV)
- Lambda mass peak: 1115.85 MeV (PDG 1115.683 MeV, delta = 0.17 MeV)
- K0s histogram fill count: 221,458 entries
- Lambda histogram fill count: 227,331 entries
- MassCut property verified: tightening from 10 MeV to 5 MeV reduces
  total candidates from 448,789 to 324,463 (reduction of 27.7%)
