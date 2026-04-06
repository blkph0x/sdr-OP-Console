using Sdr.WindowsShell.Interop;

namespace Sdr.WindowsShell.Services;

public sealed class ReportBundleExportService
{
    public bool TryExportBundle(string sqlitePath, string sessionId, string outputDir, string? annotationsPath = null)
    {
        try
        {
            return NativeAnalyticsBridge.sdr_export_session_bundle(sqlitePath, sessionId, outputDir, annotationsPath) == 0;
        }
        catch
        {
            return false;
        }
    }
}
