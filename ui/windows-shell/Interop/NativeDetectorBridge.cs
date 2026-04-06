using System;
using System.Runtime.InteropServices;

namespace Sdr.WindowsShell.Interop;

internal static class NativeDetectorBridge
{
    private const string LibraryName = "sdr_detector_bridge";

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct DetectorGraphNative
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Name;
        public UIntPtr NodeCount;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct DetectorPresetNative
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Name;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string DetectorId;
        public int Enabled;
        public UIntPtr ParameterCount;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal struct DetectorParameterNative
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Key;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)] public string Value;
    }

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_detector_preset_save(string path, in DetectorPresetNative preset, [In] DetectorParameterNative[] parameters, UIntPtr parameterCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_detector_preset_load(string path, out DetectorPresetNative preset, [Out] DetectorParameterNative[] parameters, UIntPtr maxParameters, out UIntPtr parameterCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_detector_graph_save(string path, in DetectorGraphNative graph, [In] DetectorPresetNative[] nodes, [In] DetectorParameterNative[] parameters, [In] UIntPtr[] nodeParameterCounts, UIntPtr nodeCount, UIntPtr parameterCount);

    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_detector_graph_load(string path, out DetectorGraphNative graph, [Out] DetectorPresetNative[] nodes, UIntPtr maxNodes, [Out] DetectorParameterNative[] parameters, UIntPtr maxParameters, out UIntPtr nodeCount, out UIntPtr parameterCount, [Out] UIntPtr[] nodeParameterCounts);
}
