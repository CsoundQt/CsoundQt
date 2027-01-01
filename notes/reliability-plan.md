# Reliability plan: separating widgets from the Csound instance

Status: **Phase 0 implemented**; **Phase 1 implemented for Check Syntax and
the module list query**; Phase 2 planned.

## Background

`libcsound` is linked into the GUI process. Every document owns a
`CsoundEngine` (`src/csoundengine.{h,cpp}`) that calls `csoundCreate` /
`csoundCompile` / `csoundStart` and owns a `CsoundPerformanceThread`. A crash
on the Csound side (opcode, plugin, host callback) takes the whole application
down because there is no process boundary.

The removal of the deprecated Graph widget already deleted the one genuinely
non-realtime-safe path (`makeGraphCallback()` → `WidgetLayout::appendCurve()`
allocated `Curve` objects on the Csound performance thread).

What remains is the *pointer coupling*: widgets held `CsoundUserData *`, a raw
pointer to engine internals containing `CSOUND *csound`,
`CsoundPerformanceThread *perfThread`, `QMutex *playMutex`, and the
`RingBuffer` output. Widgets dereferenced these on the GUI thread, racing with
start/stop and coupling every display widget to Csound C API details.

The path to a separated Csound has three phases:

| Phase | Scope | Status |
|---|---|---|
| **0** | Narrow runtime interface: widgets see snapshots and monitor handles, never `CSOUND*`, the performance thread, or engine locks | **implemented** |
| **1** | Run Check Syntax compilation and module-list queries in a short-lived helper subprocess (other compile/query paths deferred) | **implemented** |
| **2** | Run realtime performance in a worker process, talk over a local socket + shared-memory rings, watchdog for crashes | planned |

Phase 0 alone is valuable: it removes the remaining GUI-thread dereferences into
Csound-owned memory and is the precondition for Phase 2 (a process boundary
is impossible while widgets hold `CSOUND*`).

---

## Phase 0 — `CsoundRuntime` interface

### Goal

Replace `QuteWidget::setCsoundUserData(CsoundUserData *)` and
`QuteScope::setUd(CsoundUserData *)` with a single
`setCsoundRuntime(CsoundRuntime *)`. `CsoundRuntime` is an abstract QObject
implemented by `CsoundEngine`. Widgets receive:

- cached run metadata (`isRunning`, `sampleRate`, `ksmps`, `tuningA4`,
  `outputChannelCount`),
- audio monitor handles (`acquireAudioMonitor` / `releaseAudioMonitor`) and the
  output ring buffer (`outputAudioBuffer`),
- value snapshots: `getTableSnapshot()`, `getPvsSnapshot()`,
- write / eval operations: `setControlChannelValue()`, `evalCode()`,
- lifecycle: inherited `stopSignal()` and before-cleanup callbacks receiving a
  restricted `StoppedCsoundView` (only table snapshots).

No header included by widget code needs `csoundengine.h`, `CSOUND`,
`CsoundPerformanceThread` or `CsoundUserData`.

### New header: `src/csoundruntime.h`

```cpp
struct AudioChannelMonitor {
    QByteArray nameUtf8;
    RingBuffer buffer;
    int refCount = 0;
};

struct PvsSnapshot {
    int format = -1;         // PVS_AMP_FREQ, PVS_AMP_PHASE, ...
    int fftSize = 0;
    quint32 frameCount = 0;
    QVector<float> data;     // fftSize + 2 interleaved amp/freq or amp/phase
};

// View of a Csound instance whose performance thread has stopped but which is
// still alive. Passed to before-cleanup callbacks.
class StoppedCsoundView {
public:
    virtual ~StoppedCsoundView() = default;
    virtual bool getTableSnapshot(int tableNum, QVector<cs_float> &out) const = 0;
};

class CsoundRuntime : public QObject {
    Q_OBJECT
public:
    virtual bool isRunning() = 0;
    virtual int sampleRate() const = 0;
    virtual int ksmps() const = 0;
    virtual double tuningA4() const = 0;
    virtual int outputChannelCount() const = 0;

    virtual AudioChannelMonitor *acquireAudioMonitor(const QString &name) = 0;
    virtual void releaseAudioMonitor(AudioChannelMonitor *monitor) = 0;
    virtual RingBuffer *outputAudioBuffer() = 0;

    virtual bool getTableSnapshot(int tableNum, QVector<cs_float> &out,
                                  quintptr *identity = nullptr) = 0;
    virtual bool getPvsSnapshot(const QString &channel, PvsSnapshot &out) = 0;
    virtual bool setControlChannelValue(const QString &channel, double value) = 0;

    using EvalCallback = void (*)(cs_float result, void *userdata);
    virtual bool evalCode(const QByteArray &code, EvalCallback callback,
                          void *userdata) = 0;

    virtual void addBeforeCleanupCallback(
        void *key, std::function<void(const StoppedCsoundView &)> callback) = 0;
    virtual void removeBeforeCleanupCallback(void *key) = 0;

signals:
    void stopSignal();
};
```

### Engine implementation (`src/csoundengine.{h,cpp}`)

- `class CsoundEngine : public CsoundRuntime`; `AudioChannelMonitor` moves to
  `csoundruntime.h`; `CsoundUserData` stays private to the engine header.
- `stopSignal()` moves to `CsoundRuntime` (inherited by `CsoundEngine`).
- `CsoundUserData` gains `double a4`, cached in `runCsound()` right after
  `csoundStart()` (`csoundGetA4(ud->csound)`), alongside `sampleRate` etc.
- `requestCsoundUserData(QuteWidget*)` / `registerScope(QuteScope*)` collapse to
  one slot `assignCsoundRuntime(QuteWidget*)` → `widget->setCsoundRuntime(this)`.
  `WidgetLayout` emits one signal `requestCsoundRuntime(QuteWidget*)` for scopes,
  spectrograms, spectrographs, table plots and waveforms.
- `getTableSnapshot()`: under `csoundMutex`, `csoundTableLength()` +
  `csoundGetTable()`, copies into the caller's `QVector<cs_float>`. `identity`
  receives the raw table pointer as an opaque change token (not dereferenced by
  widgets), preserving the waveform's "table storage replaced" detection.
- `getPvsSnapshot()`: under `csoundMutex`, resolves the PVS channel and does the
  same two-step lock as the old widget code (read metadata under
  `csoundLockChannel`, resize the buffer outside the lock, copy the frame under
  the lock; no allocation while Csound's channel spinlock is held). Always
  copies the frame; widgets still dedupe rendering by comparing
  `frameCount`/`fftSize`/`format`.
- `setControlChannelValue()`: under `csoundMutex`, resolves an input control
  channel and writes the value.
- `evalCode()`: `m_playMutex.tryLock(1)`, checks `perfThread->GetStatus() == 0`,
  calls `CsoundPerformanceThread::EvalCode()`. Returns `false` when busy or not
  running so callers keep their retry timers.
- Before-cleanup callbacks: signature changes to
  `std::function<void(const StoppedCsoundView &)>`. A small adapter
  (`EngineStoppedView`) wraps `ud->csound` and implements `getTableSnapshot()`
  without taking `csoundMutex` again — `runBeforeCleanupCallbacks()` is called
  with `csoundMutex` held in the fallback stop path, so callbacks must not
  re-lock it. This keeps `CSOUND*` inside the engine.

### Widget changes

- `QuteWidget`: `m_csoundUserData` → `QPointer<CsoundRuntime> m_runtime`;
  `virtual void setCsoundRuntime(CsoundRuntime *)`; drop unused `getSr()`.
- `QuteScope`: `ScopeParams::ud` → `QPointer<CsoundRuntime> runtime`;
  `setCsoundRuntime()` override; monitor acquire/release, `outputAudioBuffer()`,
  `outputChannelCount()`, `sampleRate()`, `isRunning()` via the runtime.
- `QuteSpectrogram`: monitor acquire/release, `sampleRate()`, `tuningA4()`,
  `isRunning()` via runtime.
- `QuteSpectrograph`: same plus `getPvsSnapshot()` and
  `setControlChannelValue()`; drop all PVS `CSOUND*` code from the widget.
- `QuteTableWidget` / `QuteTable`: `getTableSnapshot()` into a reusable
  `QVector<cs_float>`; `evalCode()` for `ftsr` query; `persistTable()` takes
  `const StoppedCsoundView &`; `m_registeredEngine` becomes
  `QPointer<CsoundRuntime> m_registeredRuntime`.
- `QuteWaveform` / `WaveformView`: same pattern: snapshots for table data and
  identity, `evalCode()` for `ftchnls`/`ftsr`, runtime `sampleRate()`/`ksmps()`
  for selection events.
- `src/csoundqt.cpp`: two `engine->getUserData()->sampleRate` reads replaced by
  `engine->currentSampleRate()`.

### Threading / lock notes

- `getTableSnapshot`, `getPvsSnapshot`, `setControlChannelValue` take
  `csoundMutex` only; `evalCode` / `isRunning` take `m_playMutex`
  (`tryLock`, never blocking the GUI). Lock order everywhere is
  `m_playMutex` → `csoundMutex`, so no inversion is possible.
- `QPointer<CsoundRuntime>` in widgets means a destroyed engine nulls the
  pointer automatically (previously raw `CsoundUserData*` dangled after
  document teardown, guarded only by convention).
- `isRunning()` still uses `tryLock(1)` exactly as before; no new blocking.

### Performance notes

- Audio-thread path unchanged (ring buffers, no allocation).
- Streaming audio views unchanged (they already copied from `RingBuffer`).
- Table snapshots: one `memcpy` of the table per refresh tick where the widget
  already scanned the table; PVS: one frame copy per refresh (≤ ~16 KB at
  20–60 Hz). Waveform's no-change fast path is kept through the opaque
  `identity` token.
- If a very large table (e.g. 1M samples) updated every tick turns out to be
  measurable, a later change can add a change counter / only snapshot on
  explicit update.

### Verification

1. `qmake6` + `make` clean.
2. `grep` check: no widget/source outside `csoundengine.*` and
   `csoundhtmlwrapper.*`/`CsoundHtmlOnlyWrapper.*` dereferences a `CSOUND *`
   or includes `<csound.hpp>` / `csPerfThread.hpp`.
3. `--debug-render-widgets-as-png` on examples with Scope, Spectrogram,
   Spectrograph (audio + PVS), TablePlot, Waveform, and running an example with
   those widgets to confirm live updates and stop persistence.
4. Run existing `util/test` unit tests.

### Follow-ups (out of scope for Phase 0)

- `src/csoundqt.cpp:2382` uses `csoundParseOrc()` on the GUI thread for live
  code detection, and `CsoundHtmlWrapper` / `CsoundHtmlOnlyWrapper` (optional
  `html_support` build) use the C API directly.
- `CsoundEngine::getCsound()` / `getUserData()` remain for engine consumers
  (`basedocument`, `csoundqt.cpp`, HTML views).

---

## Phase 1 — compile check and module query subprocesses (partly implemented)

Status: **implemented** — Check Syntax and the Csound module list query,
delivered as hidden modes of the `csoundqt` binary.

- `src/csoundhelper.{h,cpp}`:
  - `runCsoundHelperIfRequested()` handles `--csound-helper compile --result
    <json> -- <csound args…>` and `--csound-helper modules --result <json> --`;
    called from `main()` before `QApplication` is constructed.
    - compile: creates a `CSOUND` instance, calls
      `csoundCreateMessageBuffer()`, `csoundCompile()`, drains the messages and
      writes `{schema, mode, compileResult, success, messages}`. Plugins/library
      stdout/stderr cannot corrupt the protocol.
    - modules: creates a `CSOUND` instance, enumerates `csoundGetModule()`
      and writes `{schema, mode, modules: [{name, type}, …]}`. Enumerating
      modules loads the available modules and opcode plugins, which can crash
      on a misbehaving plugin.
  - `runCsoundCompileCheck()` / `runCsoundModulesQuery()` launch the helper
    through `QProcess` with the current executable path, block with a timeout
    (30 s) and report crash, exit code, timeout or invalid output as
    `helperOk == false` plus a reason.
  - `buildCsoundHelperEnvironment()` overlays the effective Csound global
    environment values (`SADIR`, `SSDIR`, `INCDIR`, `OPCODE7DIR64`) that
    CsoundQt sets via `csoundSetGlobalEnv()` but which are not OS environment
    variables for a fresh child process.
- `CsoundEngine::checkSyntax()` builds the same arguments
  `generateCmdLine()` would pass (simplified flags + `fileName1`/`fileName2`
  including `--syntax-check-only`), runs the helper, replays the returned
  messages through the existing `passMessages`/console path, and returns
  `-3` on compile failure or helper failure. The helper inherits the GUI
  working directory so relative paths and `.csound7rc` resolution match the
  old in-process check.
- `ConfigLists::refreshModules()` queries the module list through the helper.
  When the helper fails (for example because a plugin crashes during module
  loading), the lists fall back to `null` / `none`, a warning is logged and
  `ensureAudioMidiDiscovery()` shows a transient notification. This removes
  the crash-at-startup path through a bad plugin in `OPCODE7DIR64`.
- On Windows the helper process is started with `CREATE_NO_WINDOW`.

Still in-process (deferred): device / samplerate queries in `ConfigLists`,
`evaluateString()`'s `csoundParseOrc()` (needs the live instance symbol
table), `ConfigDialog`'s `AudioInputTest`, `RenderFilePlayer`, the
opcode-signature dialog, and the realtime compile in `runCsound()` (Phase 2).

## Phase 2 — out-of-process realtime worker (planned)

One worker process per document, matching the existing engine-per-document
design:

- shared-memory SPSC ring buffers for audio output and monitored channels
  (the same shape as today's `RingBuffer` / `AudioChannelMonitor`); no syscalls
  or allocations in the audio callback,
- `QLocalSocket` control channel for start/stop/pause/events/evaluate/record/
  mouse/PVS and table snapshots/messages,
- GUI-only reserved channels (`_Browse`, `_Locate`, `_Preset*`, `_Play`, ...)
  and MIDI forwarded over the socket,
- watchdog on `QProcess::crashExit` / missed heartbeat: mark stopped, show a
  non-fatal banner with the worker log, offer one-click restart.
