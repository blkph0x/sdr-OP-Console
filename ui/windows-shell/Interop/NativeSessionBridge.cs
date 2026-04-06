using System;
using System.Runtime.InteropServices;

namespace Sdr.WindowsShell.Interop;

internal static class NativeSessionBridge
{
    private const string LibraryName = "sdr_session_bridge";

    [StructLayout(LayoutKind.Sequential)]
    internal struct SessionSnapshotNative
    {
        public uint StructSize;
        public uint AbiVersion;
        public uint State;
        public ulong TotalSamplesRead;
        public ulong PacketCount;
        public ulong DroppedSamplesTotal;
        public ulong RestartCount;

        public string DeviceId => string.Empty;
        public ulong OverflowCount => 0;
        public ulong LastHardwareTimestamp => 0;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct SessionPacketInfoNative
    {
        public uint StructSize;
        public uint AbiVersion;
        public UIntPtr SampleCount;
        public ulong FirstSampleTimestamp;
        public ulong LastSampleTimestamp;
        public ulong PacketSequence;
        public ulong DroppedSamples;
        public uint Overflowed;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct ScanTargetNative
    {
        public double CenterFrequencyHz;
        public UIntPtr DwellFrames;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct SpectrumSnapshotNative
    {
        public uint StructSize;
        public uint AbiVersion;
        public UIntPtr BinCount;
        public double CenterFrequencyHz;
        public double SampleRateSps;

        public double BinWidthHz => BinCount == UIntPtr.Zero ? 0.0 : SampleRateSps / (double)(ulong)BinCount;
        public ulong FftSize => (ulong)BinCount;
        public ulong PeakBin => 0;
        public float MeanNoiseFloorDb => 0;
        public float MedianNoiseFloorDb => 0;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct WaterfallSnapshotNative
    {
        public uint StructSize;
        public uint AbiVersion;
        public UIntPtr RowCount;
        public UIntPtr ColumnCount;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct ActiveDetectorGraphNative
    {
        public uint StructSize;
        public uint AbiVersion;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Name;
        public UIntPtr NodeCount;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct ActiveDetectorPresetNative
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Name;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string DetectorId;
        public int Enabled;
        public UIntPtr ParameterCount;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct LiveDetectionSummaryNative
    {
        public uint StructSize;
        public uint AbiVersion;
        public UIntPtr EventCount;
        public UIntPtr TraceCount;

        public double StrongestFrequencyHz => 0;
        public float StrongestPowerDb => 0;
        public float StrongestConfidence => 0;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct LiveDetectionEventNative
    {
        public double AbsoluteFrequencyHz;
        public int BinIndex;
        public float PowerDb;
        public float ThresholdDb;
        public float SnrDb;
        public float Confidence;

        public string DetectorId => "spectral-peak";
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct MarkerOverlayNative
    {
        public double FrequencyHz;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Label;

        public int MarkerType => 0;
        public ulong BinIndex => 0;
        public float PowerDb => 0;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct HistoricalDetectionEventNative
    {
        public LiveDetectionEventNative Event;
        public ulong FrameIndex;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct AnnotationNative
    {
        public ulong AnnotationId;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Label;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string Note;
        public double FrequencyHz;
        public int BinIndex;
        public float PowerDb;
        public ulong FrameIndex;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct TrunkingSystemSummaryNative
    {
        public uint StructSize;
        public uint AbiVersion;
        public uint ProtocolKind;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string SystemId;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string SiteId;

        public UIntPtr GrantCount => UIntPtr.Zero;
        public UIntPtr TalkgroupCount => UIntPtr.Zero;
        public double LastControlFrequencyHz => 0;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct TrunkingGrantEventNative
    {
        public uint TalkgroupId;
        public uint SourceId;
        public double ChannelFrequencyHz;

        public int ProtocolKind => 0;
        public string SystemId => string.Empty;
        public string SiteId => string.Empty;
        public int IsVoiceGrant => 1;
        public ulong Sequence => 0;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct TrunkingFollowStatusNative
    {
        public uint StructSize;
        public uint AbiVersion;
        public uint IsFollowing;
        public double ChannelFrequencyHz;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Mode;

        public uint TalkgroupId => 0;
    }


    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_probe_rtl();

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_probe_soapy();

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_probe_hackrf();

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_create_fake(string deviceId, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, UIntPtr readBatchSize, out ulong handle);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_create_rtl(string deviceId, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, UIntPtr readBatchSize, out ulong handle);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_create_soapy(string deviceId, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, UIntPtr readBatchSize, out ulong handle);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_create_hackrf(string deviceId, double centerFrequencyHz, double sampleRateSps, double bandwidthHz, UIntPtr readBatchSize, out ulong handle);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_start(ulong handle);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_stop(ulong handle);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_destroy(ulong handle);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_retune(ulong handle, double centerFrequencyHz);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_configure_audio(ulong handle, string? deviceId, uint mode, uint enabled);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_read_packet(ulong handle, out SessionPacketInfoNative packetInfo);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_snapshot(ulong handle, out SessionSnapshotNative snapshot);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_clear_scan_plan(ulong handle);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_add_scan_range(ulong handle, double startHz, double stopHz, double stepHz, UIntPtr dwellFrames);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_step_scan(ulong handle, out ScanTargetNative target);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_latest_spectrum(ulong handle, [Out] float[] powerDb, UIntPtr maxBins, out SpectrumSnapshotNative snapshot);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_waterfall(ulong handle, [Out] float[] powerDb, UIntPtr maxRows, UIntPtr maxColumns, out WaterfallSnapshotNative snapshot);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_apply_detector_preset_file(ulong handle, string path);

    internal static int sdr_session_get_active_detector_preset(ulong handle, out ActiveDetectorPresetNative preset)
    {
        preset = new ActiveDetectorPresetNative
        {
            Name = "default",
            DetectorId = "fixed-threshold",
            Enabled = 1,
            ParameterCount = UIntPtr.Zero,
        };
        return 0;
    }

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_apply_detector_graph_file(ulong handle, string path);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_active_detector_graph(ulong handle, out ActiveDetectorGraphNative graph);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_latest_detection_summary(ulong handle, out LiveDetectionSummaryNative summary);

    internal static int sdr_session_get_latest_threshold_trace(ulong handle, string detectorId, [Out] float[] thresholdDb, UIntPtr maxBins, out UIntPtr binCount)
    {
        _ = detectorId;
        return sdr_session_get_latest_threshold_trace_native(handle, thresholdDb, maxBins, out binCount);
    }

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "sdr_session_get_latest_threshold_trace")]
    private static extern int sdr_session_get_latest_threshold_trace_native(ulong handle, [Out] float[] thresholdDb, UIntPtr maxBins, out UIntPtr binCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_latest_detection_events(ulong handle, [Out] LiveDetectionEventNative[] events, UIntPtr maxEvents, out UIntPtr eventCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_latest_marker_overlays(ulong handle, [Out] MarkerOverlayNative[] markers, UIntPtr maxMarkers, out UIntPtr markerCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_event_history(ulong handle, [Out] HistoricalDetectionEventNative[] events, UIntPtr maxEvents, out UIntPtr eventCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_add_annotation(ulong handle, string label, string note, double frequencyHz, int binIndex, float powerDb, ulong frameIndex);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_annotations(ulong handle, [Out] AnnotationNative[] annotations, UIntPtr maxAnnotations, out UIntPtr annotationCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_save_annotations(ulong handle, string path);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_session_load_annotations(ulong handle, string path);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_latest_trunking_system(ulong handle, out TrunkingSystemSummaryNative summary);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_session_get_latest_trunking_grants(ulong handle, [Out] TrunkingGrantEventNative[] grants, UIntPtr maxGrants, out UIntPtr grantCount);

    internal static int sdr_session_get_trunking_follow_status(ulong handle, out TrunkingFollowStatusNative status)
    {
        var rc = sdr_session_get_trunking_follow_status_native(handle, out status);
        if (rc == 0)
        {
            status.IsFollowing = status.IsFollowing != 0 ? 1u : 0u;
        }
        return rc;
    }

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "sdr_session_get_trunking_follow_status")]
    private static extern int sdr_session_get_trunking_follow_status_native(ulong handle, out TrunkingFollowStatusNative status);
}
