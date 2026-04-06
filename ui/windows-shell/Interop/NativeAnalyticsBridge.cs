using System;
using System.Runtime.InteropServices;

namespace Sdr.WindowsShell.Interop;

internal static partial class NativeAnalyticsBridge
{
    private const string LibraryName = "sdr_analytics_bridge";

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct SessionSummaryNative
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)]
        public string SessionId;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)]
        public string DeviceId;
        public nuint EventCount;
        public nuint OccupancyBins;
        public double MinFrequencyHz;
        public double MaxFrequencyHz;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct DetectorTrendNative
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)]
        public string DetectorId;
        public nuint EventCount;
        public double MeanFrequencyHz;
        public double MeanSnrDb;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct OccupancyRowNative
    {
        public double BinFrequencyHz;
        public nuint HitCount;
        public double MeanPowerDb;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct ReplayDetectionNative
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)]
        public string DetectorId;
        public ulong FrameIndex;
        public double FrequencyHz;
        public double PowerDb;
        public double ThresholdDb;
        public double SnrDb;
        public double Confidence;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct SessionTimelineNative
    {
        public ulong FrameIndex;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)]
        public string DetectorId;
        public double FrequencyHz;
        public double PowerDb;
        public double ThresholdDb;
        public double SnrDb;
        public double Confidence;
    }

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi, EntryPoint = "sdr_query_session_summaries")]
    internal static extern int QuerySessionSummaries(string sqlitePath, [Out] SessionSummaryNative[] rows, nuint maxRows, out nuint outCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi, EntryPoint = "sdr_query_detector_trends")]
    internal static extern int QueryDetectorTrends(string sqlitePath, [Out] DetectorTrendNative[] rows, nuint maxRows, out nuint outCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi, EntryPoint = "sdr_query_top_occupancy")]
    internal static extern int QueryTopOccupancy(string sqlitePath, [Out] OccupancyRowNative[] rows, nuint maxRows, out nuint outCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi, EntryPoint = "sdr_load_replay_workspace")]
    internal static extern int LoadReplayWorkspace(
        string sqlitePath,
        string sessionId,
        out SessionSummaryNative session,
        [Out] ReplayDetectionNative[] detections,
        nuint maxDetections,
        out nuint outDetectionCount,
        [Out] OccupancyRowNative[] occupancy,
        nuint maxOccupancy,
        out nuint outOccupancyCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi, EntryPoint = "sdr_query_session_timeline")]
    internal static extern int QuerySessionTimeline(string sqlitePath, string sessionId, [Out] SessionTimelineNative[] rows, nuint maxRows, out nuint outCount);
}
