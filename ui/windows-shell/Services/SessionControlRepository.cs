using System;
using System.Collections.Generic;
using System.Linq;
using Sdr.WindowsShell.Interop;
using Sdr.WindowsShell.ViewModels;

namespace Sdr.WindowsShell.Services;

public sealed class SessionControlRepository : IDisposable
{
    private ulong _handle;

    public bool IsAttached => _handle != 0;

    public bool TryCreateFakeSession(string deviceId, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, int readBatchSize)
        => TryCreateSession(() => NativeSessionBridge.sdr_session_create_fake(deviceId, centerFrequencyHz, sampleRateSps, bandwidthHz, (UIntPtr)readBatchSize, out _handle));

    public bool TryCreateRtlSession(string deviceId, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, int readBatchSize)
        => TryCreateSession(() => NativeSessionBridge.sdr_session_create_rtl(deviceId, centerFrequencyHz, sampleRateSps, bandwidthHz, (UIntPtr)readBatchSize, out _handle));

    public bool TryCreateSoapySession(string deviceId, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, int readBatchSize)
        => TryCreateSession(() => NativeSessionBridge.sdr_session_create_soapy(deviceId, centerFrequencyHz, sampleRateSps, bandwidthHz, (UIntPtr)readBatchSize, out _handle));

    public bool TryCreateHackrfSession(string deviceId, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, int readBatchSize)
        => TryCreateSession(() => NativeSessionBridge.sdr_session_create_hackrf(deviceId, centerFrequencyHz, sampleRateSps, bandwidthHz, (UIntPtr)readBatchSize, out _handle));

    public bool ProbeRtl() => Probe(() => NativeSessionBridge.sdr_session_probe_rtl());
    public bool ProbeSoapy() => Probe(() => NativeSessionBridge.sdr_session_probe_soapy());
    public bool ProbeHackrf() => Probe(() => NativeSessionBridge.sdr_session_probe_hackrf());

    public bool HasRtlRuntime() => RuntimeLibraryProbe.HasRtlRuntime();
    public bool HasHackrfRuntime() => RuntimeLibraryProbe.HasHackrfRuntime();
    public bool HasSoapyRuntime() => RuntimeLibraryProbe.HasSoapyRuntime();

    private static bool TrySmokeCreate(Func<ulong> create, Func<ulong, int>? destroy = null)
    {
        try
        {
            var handle = create();
            if (handle == 0)
            {
                return false;
            }

            if (destroy is not null)
            {
                try
                {
                    destroy(handle);
                }
                catch
                {
                }
            }

            return true;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
        catch (BadImageFormatException)
        {
            return false;
        }
        catch (EntryPointNotFoundException)
        {
            return false;
        }
    }

    private bool CanOpenRtlSession()
    {
        ulong tempHandle = 0;
        return TrySmokeCreate(() =>
        {
            var rc = NativeSessionBridge.sdr_session_create_rtl("rtl-0", 100_000_000.0, 2_048_000.0, 2_400_000.0, (UIntPtr)16384, out tempHandle);
            return rc == 0 ? tempHandle : 0UL;
        }, h => NativeSessionBridge.sdr_session_destroy(h));
    }

    private bool CanOpenHackrfSession()
    {
        ulong tempHandle = 0;
        return TrySmokeCreate(() =>
        {
            var rc = NativeSessionBridge.sdr_session_create_hackrf("hackrf-0", 100_000_000.0, 10_000_000.0, 10_000_000.0, (UIntPtr)16384, out tempHandle);
            return rc == 0 ? tempHandle : 0UL;
        }, h => NativeSessionBridge.sdr_session_destroy(h));
    }

    private bool CanOpenSoapySession()
    {
        ulong tempHandle = 0;
        return TrySmokeCreate(() =>
        {
            var rc = NativeSessionBridge.sdr_session_create_soapy("soapy-auto", 100_000_000.0, 2_000_000.0, 2_000_000.0, (UIntPtr)16384, out tempHandle);
            return rc == 0 ? tempHandle : 0UL;
        }, h => NativeSessionBridge.sdr_session_destroy(h));
    }



    public bool ConfigureAudioOutput(string? deviceId, string? demodProfileName)
    {
        if (_handle == 0)
        {
            return false;
        }

        uint mode = 0;
        var profile = demodProfileName ?? string.Empty;
        if (profile.Contains("WFM", StringComparison.OrdinalIgnoreCase) || profile.Contains("broadcast", StringComparison.OrdinalIgnoreCase))
        {
            mode = 3;
        }
        else if (profile.Contains("AM", StringComparison.OrdinalIgnoreCase))
        {
            mode = 1;
        }
        else if (profile.Contains("NFM", StringComparison.OrdinalIgnoreCase) || profile.Contains("voice", StringComparison.OrdinalIgnoreCase))
        {
            mode = 2;
        }

        try
        {
            return NativeSessionBridge.sdr_session_configure_audio(_handle, deviceId, mode, mode != 0 ? 1u : 0u) == 0;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
    }

    public string[] GetDiagnostics()
    {
        var diagnostics = new List<string>
        {
            $"Process architecture: {(Environment.Is64BitProcess ? "x64" : "x86")}",
            $"Base directory: {AppContext.BaseDirectory}",
            $"Current directory: {Environment.CurrentDirectory}",
            $"Native session bridge: {RuntimeLibraryProbe.GetNativeSessionBridgeStatus()}",
            $"RTL runtime DLL visible: {(HasRtlRuntime() ? "yes" : "no")}",
            $"HackRF runtime DLL visible: {(HasHackrfRuntime() ? "yes" : "no")}",
            $"SoapySDR runtime DLL visible: {(HasSoapyRuntime() ? "yes" : "no")}"
        };

        if (RuntimeLibraryProbe.HasNativeSessionBridgeRuntime())
        {
            diagnostics.Add($"RTL native probe: {(ProbeRtl() ? "success" : "failed")}");
            diagnostics.Add($"HackRF native probe: {(ProbeHackrf() ? "success" : "failed")}");
            diagnostics.Add($"Soapy native probe: {(ProbeSoapy() ? "success" : "failed")}");
        }

        return diagnostics.ToArray();
    }

    public RadioDeviceOptionViewModel[] DiscoverPreferredDevices()
    {
        var devices = new List<RadioDeviceOptionViewModel>();
        var bridgeReady = RuntimeLibraryProbe.HasNativeSessionBridgeRuntime();

        var rtlRuntime = HasRtlRuntime();
        var rtlDetected = bridgeReady && ProbeRtl();
        var rtlOpenVerified = !rtlDetected && bridgeReady && rtlRuntime && CanOpenRtlSession();
        rtlDetected = rtlDetected || rtlOpenVerified;
        var rtlDetail = !rtlRuntime
            ? "Vendor runtime not found."
            : !bridgeReady
                ? "Vendor runtime found, but the native session bridge DLL is missing or unloadable."
                : rtlDetected
                    ? (rtlOpenVerified ? "Vendor runtime, native bridge, and temporary open path verified." : "Native probe succeeded.")
                    : "Vendor runtime and native bridge loaded, but probe/open did not succeed. Rebuild the native bridge as x64 and place it next to the EXE.";
        devices.Add(new RadioDeviceOptionViewModel
        {
            DeviceId = rtlDetected ? "rtl-0" : "rtl-unavailable",
            Backend = "rtl",
            DisplayName = rtlDetected
                ? (rtlOpenVerified ? "RTL-SDR (runtime and open path verified)" : "RTL-SDR (auto-detected)")
                : rtlRuntime
                    ? (!bridgeReady ? "RTL-SDR (native bridge missing/unloadable)" : "RTL-SDR (runtime found, but native probe/open failed)")
                    : "RTL-SDR (driver/runtime not available)",
            AvailabilityDetail = rtlDetail,
            IsAvailable = rtlDetected,
            IsDetected = rtlDetected,
        });

        var hackrfRuntime = HasHackrfRuntime();
        var hackrfDetected = bridgeReady && ProbeHackrf();
        var hackrfOpenVerified = !hackrfDetected && bridgeReady && hackrfRuntime && CanOpenHackrfSession();
        hackrfDetected = hackrfDetected || hackrfOpenVerified;
        var hackrfDetail = !hackrfRuntime
            ? "Vendor runtime not found."
            : !bridgeReady
                ? "Vendor runtime found, but the native session bridge DLL is missing or unloadable."
                : hackrfDetected
                    ? (hackrfOpenVerified ? "Vendor runtime, native bridge, and temporary open path verified." : "Native probe succeeded.")
                    : "Vendor runtime and native bridge loaded, but probe/open did not succeed. Rebuild the native bridge as x64 and place it next to the EXE.";
        devices.Add(new RadioDeviceOptionViewModel
        {
            DeviceId = hackrfDetected ? "hackrf-0" : "hackrf-unavailable",
            Backend = "hackrf",
            DisplayName = hackrfDetected
                ? (hackrfOpenVerified ? "HackRF One (runtime and open path verified)" : "HackRF One (auto-detected)")
                : hackrfRuntime
                    ? (!bridgeReady ? "HackRF One (native bridge missing/unloadable)" : "HackRF One (runtime found, but native probe/open failed)")
                    : "HackRF One (driver/runtime not available)",
            AvailabilityDetail = hackrfDetail,
            IsAvailable = hackrfDetected,
            IsDetected = hackrfDetected,
        });

        var soapyRuntime = HasSoapyRuntime();
        var soapyDetected = bridgeReady && ProbeSoapy();
        var soapyOpenVerified = !soapyDetected && bridgeReady && soapyRuntime && CanOpenSoapySession();
        soapyDetected = soapyDetected || soapyOpenVerified;
        var soapyDetail = !soapyRuntime
            ? "Runtime not found."
            : !bridgeReady
                ? "Runtime found, but the native session bridge DLL is missing or unloadable."
                : soapyDetected
                    ? (soapyOpenVerified ? "Runtime, native bridge, and temporary open path verified." : "Native probe succeeded.")
                    : "Runtime and native bridge loaded, but provider probe/open did not succeed.";
        devices.Add(new RadioDeviceOptionViewModel
        {
            DeviceId = soapyDetected ? "soapy-auto" : "soapy-unavailable",
            Backend = "soapy",
            DisplayName = soapyDetected
                ? (soapyOpenVerified ? "SoapySDR device (runtime and open path verified)" : "SoapySDR device (runtime available)")
                : soapyRuntime
                    ? (!bridgeReady ? "SoapySDR (native bridge missing/unloadable)" : "SoapySDR (runtime found, but provider probe/open failed)")
                    : "SoapySDR device (runtime not available)",
            AvailabilityDetail = soapyDetail,
            IsAvailable = soapyDetected,
            IsDetected = soapyDetected,
        });

        devices.Add(new RadioDeviceOptionViewModel
        {
            DeviceId = "fake-ui-session",
            Backend = "fake",
            DisplayName = "Simulation / fake device",
            AvailabilityDetail = "Always available fallback for UI testing.",
            IsAvailable = true,
            IsFallback = true,
        });

        return devices.ToArray();
    }

    public RadioDeviceOptionViewModel ChooseBestDevice()
        => DiscoverPreferredDevices().FirstOrDefault(device => device.IsAvailable && !device.IsFallback)
            ?? DiscoverPreferredDevices().First(device => device.IsFallback);

    public bool TryCreatePreferredSession(RadioDeviceOptionViewModel device, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, int readBatchSize)
    {
        return device.Backend switch
        {
            "rtl" => TryCreateRtlSession(device.DeviceId, centerFrequencyHz, sampleRateSps, bandwidthHz, readBatchSize),
            "hackrf" => TryCreateHackrfSession(device.DeviceId, centerFrequencyHz, sampleRateSps, bandwidthHz, readBatchSize),
            "soapy" => TryCreateSoapySession(device.DeviceId, centerFrequencyHz, sampleRateSps, bandwidthHz, readBatchSize),
            _ => TryCreateFakeSession(device.DeviceId, centerFrequencyHz, sampleRateSps, bandwidthHz, readBatchSize),
        };
    }

    public bool Start() => Call(() => NativeSessionBridge.sdr_session_start(_handle));
    public bool Stop() => Call(() => NativeSessionBridge.sdr_session_stop(_handle));
    public bool Retune(double centerFrequencyHz) => Call(() => NativeSessionBridge.sdr_session_retune(_handle, centerFrequencyHz));
    public bool ClearScanPlan() => Call(() => NativeSessionBridge.sdr_session_clear_scan_plan(_handle));
    public bool AddScanRange(double startHz, double stopHz, double stepHz, ulong dwellFrames) => Call(() => NativeSessionBridge.sdr_session_add_scan_range(_handle, startHz, stopHz, stepHz, (UIntPtr)dwellFrames));

    public ScanTargetViewModel? StepScan()
    {
        if (_handle == 0) return null;
        try
        {
            if (NativeSessionBridge.sdr_session_step_scan(_handle, out var target) != 0) return null;
            return new ScanTargetViewModel { CenterFrequencyHz = target.CenterFrequencyHz, DwellFrames = (ulong)target.DwellFrames };
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }

    public SessionSnapshotViewModel? GetSnapshot()
    {
        if (_handle == 0) return null;

        try
        {
            if (NativeSessionBridge.sdr_session_get_snapshot(_handle, out var snapshot) != 0)
            {
                return null;
            }

            return new SessionSnapshotViewModel
            {
                DeviceId = snapshot.DeviceId,
                State = (int)snapshot.State,
                TotalSamplesRead = (ulong)snapshot.TotalSamplesRead,
                PacketCount = (ulong)snapshot.PacketCount,
                DroppedSamplesTotal = (ulong)snapshot.DroppedSamplesTotal,
                OverflowCount = (ulong)snapshot.OverflowCount,
                LastHardwareTimestamp = snapshot.LastHardwareTimestamp,
                RestartCount = (ulong)snapshot.RestartCount,
            };
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }

    public SessionPacketViewModel? ReadPacket()
    {
        if (_handle == 0) return null;

        try
        {
            if (NativeSessionBridge.sdr_session_read_packet(_handle, out var packet) != 0)
            {
                return null;
            }

            return new SessionPacketViewModel
            {
                PacketSequence = packet.PacketSequence,
                FirstSampleTimestamp = packet.FirstSampleTimestamp,
                LastSampleTimestamp = packet.LastSampleTimestamp,
                SampleCount = (ulong)packet.SampleCount,
                DroppedSamples = (ulong)packet.DroppedSamples,
                Overflowed = packet.Overflowed != 0,
            };
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }

    public SpectrumFrameViewModel? GetLatestSpectrum(int maxBins = 1024)
    {
        if (_handle == 0) return null;
        try
        {
            var bins = new float[maxBins];
            if (NativeSessionBridge.sdr_session_get_latest_spectrum(_handle, bins, (UIntPtr)bins.Length, out var snapshot) != 0)
            {
                return null;
            }

            var vm = new SpectrumFrameViewModel
            {
                CenterFrequencyHz = snapshot.CenterFrequencyHz,
                SampleRateSps = snapshot.SampleRateSps,
                BinWidthHz = snapshot.BinWidthHz,
                FftSize = (ulong)snapshot.FftSize,
                PeakBin = (ulong)snapshot.PeakBin,
                MeanNoiseFloorDb = snapshot.MeanNoiseFloorDb,
                MedianNoiseFloorDb = snapshot.MedianNoiseFloorDb,
            };
            for (var i = 0; i < (int)snapshot.BinCount; ++i)
            {
                vm.PowerDb.Add(bins[i]);
            }
            return vm;
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }

    public WaterfallRowViewModel[] GetWaterfall(int maxRows = 64, int maxColumns = 1024)
    {
        if (_handle == 0) return Array.Empty<WaterfallRowViewModel>();
        try
        {
            var matrix = new float[maxRows * maxColumns];
            if (NativeSessionBridge.sdr_session_get_waterfall(_handle, matrix, (UIntPtr)maxRows, (UIntPtr)maxColumns, out var snapshot) != 0)
            {
                return Array.Empty<WaterfallRowViewModel>();
            }

            var rows = new WaterfallRowViewModel[(int)snapshot.RowCount];
            for (var r = 0; r < rows.Length; ++r)
            {
                var rowVm = new WaterfallRowViewModel();
                for (var c = 0; c < (int)snapshot.ColumnCount; ++c)
                {
                    rowVm.PowerDb.Add(matrix[(r * maxColumns) + c]);
                }
                rows[r] = rowVm;
            }
            return rows;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<WaterfallRowViewModel>();
        }
    }

    public bool ApplyDetectorPresetFile(string path) => Call(() => NativeSessionBridge.sdr_session_apply_detector_preset_file(_handle, path));
    public bool ApplyDetectorGraphFile(string path) => Call(() => NativeSessionBridge.sdr_session_apply_detector_graph_file(_handle, path));

    public ActiveDetectorPresetViewModel? GetActiveDetectorPreset()
    {
        if (_handle == 0) return null;
        try
        {
            if (NativeSessionBridge.sdr_session_get_active_detector_preset(_handle, out var preset) != 0)
            {
                return null;
            }

            return new ActiveDetectorPresetViewModel
            {
                Name = preset.Name,
                DetectorId = preset.DetectorId,
                Enabled = preset.Enabled != 0,
                ParameterCount = (ulong)preset.ParameterCount,
            };
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }



    public DetectorGraphViewModel? GetActiveDetectorGraph()
    {
        if (_handle == 0) return null;
        try
        {
            if (NativeSessionBridge.sdr_session_get_active_detector_graph(_handle, out var graph) != 0)
            {
                return null;
            }

            return new DetectorGraphViewModel
            {
                Name = graph.Name,
            };
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }

    public LiveDetectionSummaryViewModel? GetLatestDetectionSummary()
    {
        if (_handle == 0) return null;
        try
        {
            if (NativeSessionBridge.sdr_session_get_latest_detection_summary(_handle, out var summary) != 0)
            {
                return null;
            }

            return new LiveDetectionSummaryViewModel
            {
                EventCount = (ulong)summary.EventCount,
                TraceCount = (ulong)summary.TraceCount,
                StrongestFrequencyHz = summary.StrongestFrequencyHz,
                StrongestPowerDb = summary.StrongestPowerDb,
                StrongestConfidence = summary.StrongestConfidence,
            };
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }

    public ThresholdTraceViewModel? GetLatestThresholdTrace(string detectorId, int maxBins = 1024)
    {
        if (_handle == 0) return null;
        try
        {
            var bins = new float[maxBins];
            if (NativeSessionBridge.sdr_session_get_latest_threshold_trace(_handle, detectorId, bins, (UIntPtr)bins.Length, out var binCount) != 0)
            {
                return null;
            }

            var vm = new ThresholdTraceViewModel { DetectorId = detectorId };
            for (var i = 0; i < (int)binCount; ++i)
            {
                vm.ThresholdDb.Add(bins[i]);
            }
            return vm;
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }


    public LiveDetectionEventRowViewModel[] GetLatestDetectionEvents(int maxEvents = 64)
    {
        if (_handle == 0) return Array.Empty<LiveDetectionEventRowViewModel>();
        try
        {
            var events = new NativeSessionBridge.LiveDetectionEventNative[maxEvents];
            if (NativeSessionBridge.sdr_session_get_latest_detection_events(_handle, events, (UIntPtr)events.Length, out var eventCount) != 0)
            {
                return Array.Empty<LiveDetectionEventRowViewModel>();
            }

            var rows = new LiveDetectionEventRowViewModel[Math.Min((int)eventCount, events.Length)];
            for (var i = 0; i < rows.Length; ++i)
            {
                rows[i] = new LiveDetectionEventRowViewModel
                {
                    DetectorId = events[i].DetectorId,
                    BinIndex = (ulong)events[i].BinIndex,
                    AbsoluteFrequencyHz = events[i].AbsoluteFrequencyHz,
                    PowerDb = events[i].PowerDb,
                    ThresholdDb = events[i].ThresholdDb,
                    SnrDb = events[i].SnrDb,
                    Confidence = events[i].Confidence,
                };
            }
            return rows;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<LiveDetectionEventRowViewModel>();
        }
    }

    public MarkerOverlayViewModel[] GetLatestMarkerOverlays(int maxMarkers = 64)
    {
        if (_handle == 0) return Array.Empty<MarkerOverlayViewModel>();
        try
        {
            var markers = new NativeSessionBridge.MarkerOverlayNative[maxMarkers];
            if (NativeSessionBridge.sdr_session_get_latest_marker_overlays(_handle, markers, (UIntPtr)markers.Length, out var markerCount) != 0)
            {
                return Array.Empty<MarkerOverlayViewModel>();
            }

            var rows = new MarkerOverlayViewModel[Math.Min((int)markerCount, markers.Length)];
            for (var i = 0; i < rows.Length; ++i)
            {
                rows[i] = new MarkerOverlayViewModel
                {
                    Label = markers[i].Label,
                    MarkerType = markers[i].MarkerType,
                    BinIndex = markers[i].BinIndex,
                    FrequencyHz = markers[i].FrequencyHz,
                    PowerDb = markers[i].PowerDb,
                };
            }
            return rows;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<MarkerOverlayViewModel>();
        }
    }


    public HistoricalDetectionEventRowViewModel[] GetEventHistory(int maxEvents = 256)
    {
        if (_handle == 0) return Array.Empty<HistoricalDetectionEventRowViewModel>();
        try
        {
            var events = new NativeSessionBridge.HistoricalDetectionEventNative[maxEvents];
            if (NativeSessionBridge.sdr_session_get_event_history(_handle, events, (UIntPtr)events.Length, out var eventCount) != 0)
            {
                return Array.Empty<HistoricalDetectionEventRowViewModel>();
            }

            var rows = new HistoricalDetectionEventRowViewModel[Math.Min((int)eventCount, events.Length)];
            for (var i = 0; i < rows.Length; ++i)
            {
                rows[i] = new HistoricalDetectionEventRowViewModel
                {
                    FrameIndex = events[i].FrameIndex,
                    DetectorId = events[i].Event.DetectorId,
                    AbsoluteFrequencyHz = events[i].Event.AbsoluteFrequencyHz,
                    PowerDb = events[i].Event.PowerDb,
                    Confidence = events[i].Event.Confidence,
                };
            }
            return rows;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<HistoricalDetectionEventRowViewModel>();
        }
    }

    public bool AddAnnotation(AnnotationViewModel annotation)
        => Call(() => NativeSessionBridge.sdr_session_add_annotation(_handle, annotation.Label, annotation.Note, annotation.FrequencyHz, (int)annotation.BinIndex, annotation.PowerDb, annotation.FrameIndex));

    public AnnotationViewModel[] GetAnnotations(int maxAnnotations = 256)
    {
        if (_handle == 0) return Array.Empty<AnnotationViewModel>();
        try
        {
            var annotations = new NativeSessionBridge.AnnotationNative[maxAnnotations];
            if (NativeSessionBridge.sdr_session_get_annotations(_handle, annotations, (UIntPtr)annotations.Length, out var annotationCount) != 0)
            {
                return Array.Empty<AnnotationViewModel>();
            }

            var rows = new AnnotationViewModel[Math.Min((int)annotationCount, annotations.Length)];
            for (var i = 0; i < rows.Length; ++i)
            {
                rows[i] = new AnnotationViewModel
                {
                    AnnotationId = annotations[i].AnnotationId,
                    FrameIndex = annotations[i].FrameIndex,
                    Label = annotations[i].Label,
                    Note = annotations[i].Note,
                    FrequencyHz = annotations[i].FrequencyHz,
                    BinIndex = (ulong)annotations[i].BinIndex,
                    PowerDb = annotations[i].PowerDb,
                };
            }
            return rows;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<AnnotationViewModel>();
        }
    }

    public bool SaveAnnotations(string path) => Call(() => NativeSessionBridge.sdr_session_save_annotations(_handle, path));
    public bool LoadAnnotations(string path) => Call(() => NativeSessionBridge.sdr_session_load_annotations(_handle, path));



    public TrunkingSystemSummaryViewModel? GetLatestTrunkingSystem()
    {
        if (_handle == 0) return null;
        try
        {
            if (NativeSessionBridge.sdr_session_get_latest_trunking_system(_handle, out var summary) != 0)
            {
                return null;
            }

            return new TrunkingSystemSummaryViewModel
            {
                ProtocolKind = (int)summary.ProtocolKind,
                SystemId = summary.SystemId,
                SiteId = summary.SiteId,
                GrantCount = (ulong)summary.GrantCount,
                TalkgroupCount = (ulong)summary.TalkgroupCount,
                LastControlFrequencyHz = summary.LastControlFrequencyHz,
            };
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }

    public TrunkingGrantEventViewModel[] GetLatestTrunkingGrants(int maxGrants = 128)
    {
        if (_handle == 0) return Array.Empty<TrunkingGrantEventViewModel>();
        try
        {
            var grants = new NativeSessionBridge.TrunkingGrantEventNative[maxGrants];
            if (NativeSessionBridge.sdr_session_get_latest_trunking_grants(_handle, grants, (UIntPtr)grants.Length, out var grantCount) != 0)
            {
                return Array.Empty<TrunkingGrantEventViewModel>();
            }

            var rows = new TrunkingGrantEventViewModel[Math.Min((int)grantCount, grants.Length)];
            for (var i = 0; i < rows.Length; ++i)
            {
                rows[i] = new TrunkingGrantEventViewModel
                {
                    ProtocolKind = grants[i].ProtocolKind,
                    SystemId = grants[i].SystemId,
                    SiteId = grants[i].SiteId,
                    TalkgroupId = grants[i].TalkgroupId,
                    SourceId = grants[i].SourceId,
                    ChannelFrequencyHz = grants[i].ChannelFrequencyHz,
                    IsVoiceGrant = grants[i].IsVoiceGrant != 0,
                    Sequence = grants[i].Sequence,
                };
            }
            return rows;
        }
        catch (DllNotFoundException)
        {
            return Array.Empty<TrunkingGrantEventViewModel>();
        }
    }

    public TrunkingFollowStatusViewModel? GetTrunkingFollowStatus()
    {
        if (_handle == 0) return null;
        try
        {
            if (NativeSessionBridge.sdr_session_get_trunking_follow_status(_handle, out var status) != 0)
            {
                return null;
            }

            return new TrunkingFollowStatusViewModel
            {
                IsFollowing = status.IsFollowing != 0,
                TalkgroupId = status.TalkgroupId,
                ChannelFrequencyHz = status.ChannelFrequencyHz,
                Mode = status.Mode,
            };
        }
        catch (DllNotFoundException)
        {
            return null;
        }
    }

    public TalkgroupActivityViewModel[] GetTalkgroupActivity(int maxGrants = 128)
    {
        var grants = GetLatestTrunkingGrants(maxGrants);
        var byTg = new Dictionary<uint, TalkgroupActivityViewModel>();
        foreach (var grant in grants)
        {
            if (!byTg.TryGetValue(grant.TalkgroupId, out var row))
            {
                row = new TalkgroupActivityViewModel { TalkgroupId = grant.TalkgroupId };
                byTg.Add(grant.TalkgroupId, row);
            }
            row.GrantCount += 1;
            row.LastChannelFrequencyHz = grant.ChannelFrequencyHz;
            row.ActiveVoice = row.ActiveVoice || grant.IsVoiceGrant;
        }
        return byTg.Values.OrderByDescending(v => v.GrantCount).ToArray();
    }

    public void Destroy()
    {
        if (_handle == 0) return;
        try
        {
            NativeSessionBridge.sdr_session_destroy(_handle);
        }
        catch (DllNotFoundException)
        {
        }
        finally
        {
            _handle = 0;
        }
    }

    public void Dispose() => Destroy();


    private bool TryCreateSession(Func<int> creator)
    {
        if (_handle != 0)
        {
            Destroy();
        }

        try
        {
            var rc = creator();
            return rc == 0 && _handle != 0;
        }
        catch (DllNotFoundException)
        {
            _handle = 0;
            return false;
        }
    }

    private bool Probe(Func<int> invoker)
    {
        try
        {
            return invoker() == 0;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
        catch (BadImageFormatException)
        {
            return false;
        }
        catch (EntryPointNotFoundException)
        {
            return false;
        }
    }

    private bool Call(Func<int> invoker)
    {
        if (_handle == 0) return false;
        try
        {
            return invoker() == 0;
        }
        catch (DllNotFoundException)
        {
            return false;
        }
        catch (BadImageFormatException)
        {
            return false;
        }
        catch (EntryPointNotFoundException)
        {
            return false;
        }
    }
}
