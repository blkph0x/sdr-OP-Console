using System;
using System.Runtime.InteropServices;

namespace Sdr.WindowsShell.Interop;

internal static class NativeTrunkingBridge
{
    private const string LibraryName = "sdr_decoders_interop";

    [StructLayout(LayoutKind.Sequential)]
    internal struct StructHeaderNative
    {
        public uint StructSize;
        public uint AbiVersion;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct TrunkingSystemSummaryNative
    {
        public StructHeaderNative Header;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Protocol;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string SystemLabel;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string SiteLabel;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)] public string Detail;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct TrunkingActivityRowNative
    {
        public StructHeaderNative Header;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Protocol;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Talkgroup;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string SourceUnit;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Channel;
        public uint EventCount;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string LastEventKind;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct RadioActivityRowNative
    {
        public StructHeaderNative Header;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Protocol;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string RadioId;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string LastTalkgroup;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string LastChannel;
        public uint EventCount;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string LastEventKind;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct TrunkingFollowTransitionNative
    {
        public StructHeaderNative Header;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string Protocol;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string FromTarget;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string ToTarget;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string FrequencyMhz;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Reason;
    }

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_trunking_build_demo_snapshot();

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_trunking_copy_system_summary([Out] TrunkingSystemSummaryNative[] summaries, UIntPtr summaryCapacity, out UIntPtr outCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_trunking_copy_activity_rows([Out] TrunkingActivityRowNative[] rows, UIntPtr rowCapacity, out UIntPtr outCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_trunking_copy_radio_activity_rows([Out] RadioActivityRowNative[] rows, UIntPtr rowCapacity, out UIntPtr outCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int sdr_trunking_copy_follow_transitions([Out] TrunkingFollowTransitionNative[] rows, UIntPtr rowCapacity, out UIntPtr outCount);
}
