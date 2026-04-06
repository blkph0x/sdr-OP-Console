using System.Runtime.InteropServices;

namespace Sdr.WindowsShell.Interop;

internal static partial class NativeAnalyticsBridge
{
    [DllImport("sdr_analytics_bridge", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int sdr_export_session_bundle(string sqlitePath, string sessionId, string outputDir, string? annotationsPath);
}
